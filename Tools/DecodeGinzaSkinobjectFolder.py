"""Remove the verified Ginza outer cipher from an extracted Skinobject tree.

Keep version-dependent inner BYTECRYPT exactly as stored for native loaders.
Never modify inputs, extract RCC archives, or overwrite an existing output.
Header/round-trip verification is not a complete effect/editor compatibility test.
"""
import argparse
import csv
import hashlib
import json
import struct
from collections import Counter
from pathlib import Path

ASSET_EXTENSIONS = {".cps", ".aps", ".abf", ".abl", ".chf", ".vcf", ".vps", ".genitem"}
DECODE_TABLE = bytes((((value - 228) & 255) ^ 40) for value in range(256))
ENCODE_TABLE = bytes((((value ^ 40) + 228) & 255) for value in range(256))


def sha256(data):
    return hashlib.sha256(data).hexdigest().upper()


def native_header(data):
    return len(data) >= 136 and data[:8] == b"default\0" and not any(data[8:128])


def rijndael_header(data):
    return len(data) >= 20 and (len(data) - 4) % 16 == 0 and 1 <= struct.unpack_from("<I", data)[0] <= 9


def decode_asset(raw, suffix=""):
    if native_header(raw):
        return raw, "already-native"
    decoded = raw.translate(DECODE_TABLE)
    if suffix == ".genitem" and rijndael_header(decoded):
        method = "ginza-xor40-add228-roundtrip-ok-native-Rijndael-header"
    elif suffix == ".txt" and decoded.startswith(b"DxSkinPiece::") and \
         all(value in (0, 9, 10, 13) or 32 <= value <= 126 for value in decoded):
        method = "ginza-xor40-add228-roundtrip-ok-decoded-diagnostic-text"
    elif native_header(decoded):
        method = "ginza-xor40-add228-roundtrip-ok"
    else:
        raise ValueError("Ginza decoded native container header is invalid")
    if decoded.translate(ENCODE_TABLE) != raw:
        raise ValueError("Outer-cipher full-byte round-trip mismatch")
    return decoded, method


def make_row(source, destination, raw, decoded, method):
    is_container = native_header(decoded)
    kind = "native-container" if is_container else "native-Rijndael" if source.suffix.lower() == ".genitem" else "diagnostic-text"
    return {"Source": str(source), "Output": str(destination), "Bytes": len(decoded),
            "Method": method, "FileID": struct.unpack_from("<I", decoded, 128)[0] if is_container else "",
            "Version": "0x%04X" % struct.unpack_from("<I", decoded, 132 if is_container else 0)[0] if kind != "diagnostic-text" else "",
            "SourceSHA256": sha256(raw), "OutputSHA256": sha256(decoded), "OriginalUnchanged": True,
            "InnerPayload": "native-BYTECRYPT-preserved" if is_container else "native-Rijndael-preserved" if kind == "native-Rijndael" else "none",
            "AssetKind": kind}


def save_report(output_root, report):
    rows = report["Files"]
    with (output_root / "decoded-manifest.csv").open("w", encoding="utf-8-sig", newline="") as stream:
        fields = list(dict.fromkeys(key for row in rows for key in row)) if rows else ["Source"]
        writer = csv.DictWriter(stream, fieldnames=fields)
        writer.writeheader()
        writer.writerows(rows)
    (output_root / "report.json").write_text(json.dumps(report, indent=2), encoding="utf-8")


def complete_extras(source_root, output_root):
    """Add only the separately inspected GENITEM/diagnostic text to our stage."""
    source_root = source_root.resolve(strict=True)
    output_root = output_root.resolve(strict=True)
    report = json.loads((output_root / "report.json").read_text(encoding="utf-8"))
    if Path(report["SourceRoot"]).resolve() != source_root or Path(report["OutputRoot"]).resolve() != output_root:
        raise ValueError("Completion stage/source differs from the recorded conversion")
    completed = set()
    sources = sorted(source_root.rglob("*.genitem")) + [source_root / "EngineLoadError.txt"]
    for source in sources:
        if not source.is_file():
            continue
        raw = source.read_bytes()
        decoded, method = decode_asset(raw, source.suffix.lower())
        folder = output_root / ("DecodedLogs" if source.suffix.lower() == ".txt" else "Data/Skinobject")
        destination = folder / source.relative_to(source_root)
        if destination.exists():
            raise ValueError("Additional destination already exists")
        destination.parent.mkdir(parents=True, exist_ok=True)
        with destination.open("xb") as stream:
            stream.write(decoded)
        if destination.read_bytes() != decoded or source.read_bytes() != raw:
            raise ValueError("Additional file/source read-back mismatch")
        report["Files"].append(make_row(source, destination, raw, decoded, method))
        completed.add(str(source))
    report["Errors"] = [row for row in report["Errors"] if row["Source"] not in completed]
    report["SkippedFiles"] = [row for row in report["SkippedFiles"] if row["Source"] not in completed]
    report["Failures"] = len(report["Errors"])
    report["Skipped"] = len(report["SkippedFiles"])
    report["DecodedAssets"] = sum(row.get("AssetKind") != "diagnostic-text" for row in report["Files"])
    report["DecodedLogs"] = sum(row.get("AssetKind") == "diagnostic-text" for row in report["Files"])
    report["WrittenFiles"] = len(report["Files"])
    report["ByExtension"] = dict(Counter(Path(row["Output"]).suffix.lower() for row in report["Files"]))
    report["VersionCounts"] = dict(Counter(row["Version"] for row in report["Files"] if row["Version"]))
    report["Limitations"].append("GENITEM retains its native inner Rijndael encoding; only container header/block size and outer-cipher round-trip verified, not a full drop-table parse.")
    save_report(output_root, report)
    print(json.dumps({key: report[key] for key in ("WrittenFiles", "DecodedAssets", "DecodedLogs", "Failures", "Skipped")}))


def convert_folder(source_root, output_root):
    source_root = source_root.resolve(strict=True)
    output_root = output_root.resolve()
    if not source_root.is_dir() or output_root.exists() or \
       output_root == source_root or source_root in output_root.parents:
        raise ValueError("Output must be a new directory outside the source")
    sources = sorted(path for path in source_root.rglob("*") if path.is_file())
    if not sources:
        raise ValueError("No inputs")
    output_root.mkdir(parents=True, exist_ok=False)
    asset_root = output_root / "Data" / "Skinobject"
    rows, errors, skipped = [], [], []
    for index, source in enumerate(sources):
        raw = source.read_bytes()
        original_hash = sha256(raw)
        if source.suffix.lower() not in ASSET_EXTENSIONS:
            skipped.append({"Source": str(source), "SHA256": original_hash,
                            "Reason": "Not a supported native Skinobject asset; not copied"})
            continue
        try:
            decoded, method = decode_asset(raw, source.suffix.lower())
        except ValueError as error:
            errors.append({"Source": str(source), "SourceSHA256": original_hash, "Error": str(error)})
            continue
        relative = source.relative_to(source_root)
        destination = asset_root / relative
        destination.parent.mkdir(parents=True, exist_ok=True)
        with destination.open("xb") as stream:
            stream.write(decoded)
        if destination.read_bytes() != decoded or sha256(source.read_bytes()) != original_hash:
            raise ValueError("Output/source read-back verification failed: " + str(source))
        rows.append(make_row(source, destination, raw, decoded, method))
        if (index + 1) % 1000 == 0:
            print("Skinobject checked %d/%d; decoded=%d; errors=%d" %
                  (index + 1, len(sources), len(rows), len(errors)), flush=True)
    report = {"SourceRoot": str(source_root), "OutputRoot": str(output_root), "Inputs": len(sources),
              "DecodedAssets": len(rows), "Failures": len(errors), "Skipped": len(skipped),
              "ByExtension": dict(Counter(Path(row["Output"]).suffix.lower() for row in rows)),
              "VersionCounts": dict(Counter(row["Version"] for row in rows)),
              "OriginalsUnchanged": True, "ArchivesExtracted": 0, "GameOrEditorRendered": False,
              "Limitations": ["Native headers and all bytes round-trip/read-back verified; no full layout/effect parse.",
                              "Native inner BYTECRYPT is retained, not decrypted into a non-native format.",
                              "No external mesh/skeleton/texture dependency bundle or game deployment performed."],
              "Files": rows, "Errors": errors, "SkippedFiles": skipped}
    save_report(output_root, report)
    print(json.dumps({key: report[key] for key in ("Inputs", "DecodedAssets", "Failures", "Skipped", "OriginalsUnchanged")}))
    return report


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--complete-extras", action="store_true")
    args = parser.parse_args()
    if args.complete_extras:
        complete_extras(args.source, args.output)
    else:
        convert_folder(args.source, args.output)
