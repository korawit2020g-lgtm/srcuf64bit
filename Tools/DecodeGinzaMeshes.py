"""Decode verified Ginza substitution-cipher MXF files beside their originals.

Recover the full byte permutation from exact known .mxf/.x pairs. Every byte in
every reference pair is checked; all 256 entries must be known and bijective.
Stage decoded files and validate their data trees using DirectX before writing.
Never replace a differing existing .x file or alter .mxf/source-game files.
"""
import argparse
import csv
import hashlib
import io
import json
import subprocess
import tempfile
from pathlib import Path


def sha256(data):
    return hashlib.sha256(data).hexdigest().upper()


def x_header(data):
    if len(data) < 17 or data[:4] != b"xof ":
        raise ValueError("Missing DirectX .x signature")
    if data[4:8] not in (b"0302", b"0303") or data[8:12] not in (b"bin ", b"txt ", b"bzip", b"tzip") or data[12:16] not in (b"0032", b"0064"):
        raise ValueError("Unsupported DirectX .x header")
    return data[:16].decode("ascii")


def recover_cipher(reference_roots):
    encode = [None] * 256
    references = []
    for root in reference_roots:
        for plain_path in sorted(root.glob("*.x")):
            cipher_path = plain_path.with_suffix(".mxf")
            if not cipher_path.is_file():
                continue
            plain, cipher = plain_path.read_bytes(), cipher_path.read_bytes()
            x_header(plain)
            if len(plain) != len(cipher):
                raise ValueError("Known pair has different lengths: " + str(plain_path))
            for original, encrypted in zip(plain, cipher):
                if encode[original] is not None and encode[original] != encrypted:
                    raise ValueError("Conflicting known-pair mapping: " + str(plain_path))
                encode[original] = encrypted
            references.append({"Plain": str(plain_path), "Cipher": str(cipher_path), "Bytes": len(plain),
                               "PlainSHA256": sha256(plain), "CipherSHA256": sha256(cipher)})
    if any(value is None for value in encode) or len(set(encode)) != 256:
        raise ValueError("Full bijective 256-byte table not established")
    encode = bytes(encode)
    decode = bytes(encode.index(value) for value in range(256))
    for pair in references:
        if Path(pair["Plain"]).read_bytes().translate(encode) != Path(pair["Cipher"]).read_bytes():
            raise ValueError("Known pair full-byte verification failed")
    return encode, decode, references


def decode_mesh(source, encode, decode):
    output = source.translate(decode)
    header = x_header(output)
    if output.translate(encode) != source:
        raise ValueError("MXF re-encryption round-trip failed")
    return output, header


def existing_status(path, output):
    if not path.exists():
        return "created"
    if not path.is_file() or path.read_bytes() != output:
        raise ValueError("Existing .x differs; refusing to overwrite: " + str(path))
    return "existing-identical-kept"


def convert(folders, reference_roots, validator, dll, report_root):
    folders = [folder.resolve(strict=True) for folder in folders]
    report_root = report_root.resolve()
    if report_root.exists():
        raise ValueError("Report directory already exists")
    encode, decode, references = recover_cipher(reference_roots)
    plan, original_x = [], {}
    for folder in folders:
        for path in folder.glob("*.x"):
            original_x[str(path)] = sha256(path.read_bytes())
        for source in sorted(folder.glob("*.mxf")):
            raw = source.read_bytes()
            output, header = decode_mesh(raw, encode, decode)
            destination = source.with_suffix(".x")
            status = existing_status(destination, output)
            plan.append({"source": source, "output": destination, "raw_hash": sha256(raw), "data": output, "header": header, "status": status})
    if not plan:
        raise ValueError("No MXF files found")
    # Native DirectX validation reads temporary staging copies, not game assets.
    with tempfile.TemporaryDirectory(prefix="ginza-mxf-validate-") as temporary:
        staged = []
        for index, item in enumerate(plan):
            stage = Path(temporary) / ("%02d-" % index + item["output"].name)
            stage.write_bytes(item["data"])
            staged.append(str(stage))
        check = subprocess.run([str(validator), str(dll), *staged], capture_output=True, text=True)
        if check.returncode != 0:
            raise ValueError("DirectX validation failed:\n" + check.stdout + check.stderr)
        lines = check.stdout.splitlines()
        if len(lines) != len(plan) or any(not line.startswith("PASS\t") for line in lines):
            raise ValueError("DirectX validator did not confirm all outputs")
        for item, line in zip(plan, lines):
            item["validation"] = "\t".join(line.split("\t")[2:])
    # Recheck everything after staging; writes use exclusive-create mode.
    for item in plan:
        if sha256(item["source"].read_bytes()) != item["raw_hash"]:
            raise ValueError("Original MXF changed during validation")
        if existing_status(item["output"], item["data"]) != item["status"]:
            raise ValueError("Destination changed during validation")
    report_root.mkdir(parents=True, exist_ok=False)
    manifest = []
    for item in plan:
        if item["status"] == "created":
            with item["output"].open("xb") as stream:
                stream.write(item["data"])
        written = item["output"].read_bytes()
        if written != item["data"] or written.translate(encode) != item["source"].read_bytes():
            raise ValueError("Output read-back/round-trip mismatch")
        manifest.append({"Source": str(item["source"]), "Output": str(item["output"]), "Bytes": len(written),
                         "Header": item["header"], "Status": item["status"], "SourceSHA256": item["raw_hash"],
                         "OutputSHA256": sha256(written), "DirectXValidation": item["validation"], "RoundTrip": True, "OriginalUnchanged": True})
    for path, digest in original_x.items():
        if sha256(Path(path).read_bytes()) != digest:
            raise ValueError("Existing .x changed")
    for pair in references:
        if sha256(Path(pair["Plain"]).read_bytes()) != pair["PlainSHA256"] or sha256(Path(pair["Cipher"]).read_bytes()) != pair["CipherSHA256"]:
            raise ValueError("Known-pair game source changed")
    report = {"Folders": [str(folder) for folder in folders], "FilesDecoded": len(plan),
              "Created": sum(item["status"] == "created" for item in plan), "ExistingIdenticalKept": sum(item["status"] != "created" for item in plan),
              "CipherTableSHA256": sha256(encode), "KnownByteMappings": 256, "KnownPairs": references,
              "DirectXDLL": str(dll), "DirectXValidation": "all-data-trees-readable", "OriginalsUnchanged": True,
              "ExistingXUnchanged": original_x, "GameOrEditorRendered": False,
              "Notes": ["Original binary/text/MSZIP-compressed .x formats preserved exactly; no mesh conversion or recompression.",
                        "Existing matching .x files kept, differing .x files cause refusal.",
                        "DirectX syntax/data-tree validation does not verify textures, animation matching or visual rendering.",
                        "No game source, RCC, original MXF or original Ginza files changed.",
                        "The previously created ZIP is unchanged; new .x files are placed only in the requested folders."], "Files": manifest}
    stream = io.StringIO(newline="")
    writer = csv.DictWriter(stream, fieldnames=list(manifest[0]))
    writer.writeheader()
    writer.writerows(manifest)
    (report_root / "mesh-manifest.csv").write_bytes(stream.getvalue().encode("utf-8-sig"))
    (report_root / "report.json").write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
    print(json.dumps({key: report[key] for key in ("FilesDecoded", "Created", "ExistingIdenticalKept", "DirectXValidation", "OriginalsUnchanged")}))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--folder", action="append", type=Path, required=True)
    parser.add_argument("--reference-root", action="append", type=Path, required=True)
    parser.add_argument("--validator", type=Path, required=True)
    parser.add_argument("--dll", type=Path, required=True)
    parser.add_argument("--report", type=Path, required=True)
    args = parser.parse_args()
    convert(args.folder, args.reference_root, args.validator, args.dll, args.report)
