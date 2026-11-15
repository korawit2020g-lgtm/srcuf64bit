"""Decode only requested MXF files to a new, separate Data tree.

Reuse the verified Ginza permutation. Validate staged .x files in bounded
DirectX batches, preserving every successfully decoded file and reporting any
unreadable input separately. Originals and unrelated .enm files are untouched.
"""
import argparse
import csv
import json
import subprocess
import tempfile
from pathlib import Path

from DecodeGinzaMeshes import recover_cipher, decode_mesh, sha256


def decode_folders(game_root, output_root, references, validator, dll):
    game_root = game_root.resolve(strict=True)
    output_root = output_root.resolve()
    if output_root.exists() or output_root == game_root or game_root in output_root.parents:
        raise ValueError("Output must be new and separate from the source game")
    encode, decode, pairs = recover_cipher(references)
    sources = []
    for name in ("Skeleton", "Skin"):
        folder = game_root / "Data" / name
        sources.extend(sorted(folder.rglob("*.mxf")))
    if not sources:
        raise ValueError("No MXF inputs")
    output_root.mkdir(parents=True, exist_ok=False)
    rows, errors = [], []
    for start in range(0, len(sources), 25):
        batch = []
        with tempfile.TemporaryDirectory(prefix="ginza-full-mesh-") as temporary:
            for index, source in enumerate(sources[start:start + 25]):
                raw = source.read_bytes()
                try:
                    data, header = decode_mesh(raw, encode, decode)
                except ValueError as error:
                    errors.append({"Source": str(source), "Error": str(error), "SHA256": sha256(raw)})
                    continue
                stage = Path(temporary) / ("%02d-" % index + source.with_suffix(".x").name)
                stage.write_bytes(data)
                batch.append({"source": source, "raw_hash": sha256(raw), "data": data,
                              "header": header, "stage": stage})
            if batch:
                check = subprocess.run([str(validator), str(dll), *[str(row["stage"]) for row in batch]],
                                       capture_output=True, text=True)
                passed = {}
                for line in check.stdout.splitlines():
                    fields = line.split("\t")
                    if len(fields) >= 3 and fields[0] == "PASS":
                        passed[fields[1]] = "\t".join(fields[2:])
                diagnostics = check.stdout + check.stderr
                for item in batch:
                    source = item["source"]
                    if str(item["stage"]) not in passed:
                        errors.append({"Source": str(source), "Error": "DirectX validation failed",
                                       "Details": diagnostics, "SHA256": item["raw_hash"]})
                        continue
                    if sha256(source.read_bytes()) != item["raw_hash"]:
                        raise ValueError("Source changed during validation: " + str(source))
                    relative = source.relative_to(game_root).with_suffix(".x")
                    destination = output_root / relative
                    destination.parent.mkdir(parents=True, exist_ok=True)
                    with destination.open("xb") as stream:
                        stream.write(item["data"])
                    written = destination.read_bytes()
                    if written != item["data"] or written.translate(encode) != source.read_bytes():
                        raise ValueError("Output read-back/round-trip failed")
                    rows.append({"Source": str(source), "Output": str(destination), "Bytes": len(written),
                                 "Header": item["header"], "SourceSHA256": item["raw_hash"],
                                 "OutputSHA256": sha256(written), "DirectXValidation": passed[str(item["stage"])],
                                 "OriginalUnchanged": True, "RoundTrip": True})
        print("Meshes checked %d/%d; decoded=%d; errors=%d" %
              (min(start + 25, len(sources)), len(sources), len(rows), len(errors)), flush=True)
    for pair in pairs:
        if sha256(Path(pair["Plain"]).read_bytes()) != pair["PlainSHA256"] or \
           sha256(Path(pair["Cipher"]).read_bytes()) != pair["CipherSHA256"]:
            raise ValueError("Reference pair changed")
    report = {"GameRoot": str(game_root), "OutputRoot": str(output_root), "InputMXF": len(sources),
              "Decoded": len(rows), "Failures": len(errors), "OriginalsUnchanged": True,
              "CipherTableSHA256": sha256(encode), "KnownByteMappings": 256, "KnownPairs": pairs,
              "DirectXDLL": str(dll), "GameOrEditorRendered": False,
              "Notes": ["Only MXF-derived X files; original X/ENM/EHS/NOR/LST files are not copied or changed.",
                        "Binary/text/MSZIP X bytes are preserved, not converted or recompressed.",
                        "DirectX data-tree validation does not verify all external textures or visual rendering."],
              "Files": rows, "Errors": errors}
    with (output_root / "mesh-manifest.csv").open("w", encoding="utf-8-sig", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=list(rows[0]) if rows else ["Source"])
        writer.writeheader()
        writer.writerows(rows)
    (output_root / "report.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(json.dumps({key: report[key] for key in ("InputMXF", "Decoded", "Failures", "OriginalsUnchanged")}))
    return report


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game-root", required=True, type=Path)
    parser.add_argument("--output-root", required=True, type=Path)
    parser.add_argument("--reference-root", required=True, action="append", type=Path)
    parser.add_argument("--validator", required=True, type=Path)
    parser.add_argument("--dll", required=True, type=Path)
    args = parser.parse_args()
    decode_folders(args.game_root, args.output_root, args.reference_root, args.validator, args.dll)
