"""Complete our staged CUSTOM report with verified native DDS/legacy X only.

No original/source modifications; only adds previously omitted validated assets
to the exact output recorded by DecodeRanCustomAssets. Keeps earlier reports.
"""
import argparse
import csv
import io
import json
from collections import Counter
from pathlib import Path

from DecodeRanCustomAssets import ClientProfile, Conversion, decode_wrapper, sha256
from DecodeGinzaMeshes import x_header
from DecodeGinzaTextures import check_dds, write_new


def complete(output, mesh_validator, texture_validator, dll):
    output = output.resolve(strict=True)
    report_path = output / "report.json"
    original_report = report_path.read_bytes()
    report = json.loads(original_report)
    if output != Path(report["OutputRoot"]).resolve() or output / "Ready" != Path(report["ReadyRoot"]):
        raise ValueError("Output does not match recorded conversion")
    if (output / "report-initial.json").exists():
        raise ValueError("Completion was already attempted")
    source_root = Path(report["SourceRoot"]).resolve(strict=True)
    job = Conversion.__new__(Conversion)
    job.dll = dll
    profile = ClientProfile(source_root / "MiniA.exe")
    if profile.hash != report["ClientProfileSHA256"]:
        raise ValueError("Source profile changed")
    candidates = []
    for issue in report["Unconverted"]:
        name = issue["Source"]
        if "::" in name:
            continue
        source = Path(name).resolve(strict=True)
        if source_root not in source.parents:
            raise ValueError("Report contains source outside original root")
        raw = source.read_bytes()
        if sha256(raw) != issue["SourceSHA256"]:
            raise ValueError("Unconverted original changed")
        if source.suffix.lower() == ".dds" and raw.startswith(b"DDS "):
            try:
                width, height = check_dds(raw)
            except ValueError:
                continue
            relative = Path("Textures") / source.relative_to(source_root / "textures")
            candidates.append({"source": source, "raw": raw, "data": raw, "relative": relative,
                               "stage": source, "validator": texture_validator, "issue": issue,
                               "method": "already-native-DDS-preserved-D3DX-verified",
                               "extra": {"NativeFormat": "DDS", "Width": width, "Height": height}})
        elif source.name.lower() == "b_ninja_s06.x":
            decoded, method = decode_wrapper(raw, "mesh", profile)
            relative = Path("Data/Skeleton/b_ninja_s06.x")
            stage = output / "Audit" / "Candidates" / "Legacy" / relative
            write_new(stage, decoded)
            candidates.append({"source": source, "raw": raw, "data": decoded, "relative": relative,
                               "stage": stage, "validator": mesh_validator, "issue": issue,
                               "method": method, "extra": {"XHeader": x_header(decoded)}})
    recovered = []
    for validator in (mesh_validator, texture_validator):
        group = [c for c in candidates if c["validator"] == validator]
        outcomes = job.validate_batches([c["stage"] for c in group], validator)
        for item in group:
            passed, info = outcomes[str(item["stage"]).lower()]
            if not passed:
                continue
            destination = output / "Ready" / item["relative"]
            if destination.exists():
                raise ValueError("Completion destination already exists")
            write_new(destination, item["data"])
            row = {"Source": str(item["source"]), "RelativeOutput": str(item["relative"]), "Output": str(destination),
                   "SourceBytes": len(item["raw"]), "OutputBytes": len(item["data"]), "Method": item["method"],
                   "SourceSHA256": sha256(item["raw"]), "OutputSHA256": sha256(item["data"]), "Status": "created",
                   "NativeValidation": info, **item["extra"]}
            report["Files"].append(row)
            recovered.append(item["issue"])
    report["Unconverted"] = [i for i in report["Unconverted"] if i not in recovered]
    report["Issues"] = len(report["Unconverted"])
    report["Rows"] = len(report["Files"])
    report["UniqueReadyFiles"] = len(set(row["Output"].lower() for row in report["Files"]))
    report["Methods"] = dict(Counter(r["Method"] for r in report["Files"]))
    report["Completion"] = {"RecoveredFiles": len(recovered), "OriginalsUnchanged": True}
    for row in report["Files"]:
        if sha256(Path(row["Output"]).read_bytes()) != row["OutputSHA256"]:
            raise ValueError("Output hash mismatch")
    for name, digest in report["SourceHashes"].items():
        if sha256(Path(name).read_bytes()) != digest:
            raise ValueError("Original hash mismatch")
    write_new(output / "report-initial.json", original_report)
    stream = io.StringIO(newline="")
    writer = csv.DictWriter(stream, fieldnames=list(dict.fromkeys(k for row in report["Files"] for k in row)))
    writer.writeheader()
    writer.writerows(report["Files"])
    # These three generated reports belong to this run; originals remain untouched.
    (output / "manifest.csv").write_bytes(stream.getvalue().encode("utf-8-sig"))
    (output / "unconverted.json").write_text(json.dumps(report["Unconverted"], ensure_ascii=False, indent=2), encoding="utf-8")
    report_path.write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
    print(json.dumps({k: report[k] for k in ("UniqueReadyFiles", "Issues", "Completion")}))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--mesh-validator", type=Path, required=True)
    parser.add_argument("--texture-validator", type=Path, required=True)
    parser.add_argument("--dll", type=Path, required=True)
    args = parser.parse_args()
    complete(args.output, args.mesh_validator, args.texture_validator, args.dll)
