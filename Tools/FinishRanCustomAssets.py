"""Recover verified legacy EGP wrappers and preserve the conflicting MTF variant.

Operate only on our recorded output stage. Never replace a Ready asset or a
source file. Header-derived EGP transforms are checked for exact round-trip and
native top-level bounds/root-block layout; not a complete effect-graph render.
"""
import argparse
import csv
import io
import json
import struct
from collections import Counter
from pathlib import Path

from DecodeRanCustomAssets import ClientProfile, sha256, decode_wrapper, typed_header
from DecodeGinzaTextures import write_new, raster_to_legacy_dds, load_pixels
from PrepareDeployGinzaEffects import validate_group


def finish(output):
    output = output.resolve(strict=True)
    report_path = output / "report.json"
    initial = report_path.read_bytes()
    report = json.loads(initial)
    if Path(report["OutputRoot"]).resolve() != output or (output / "report-before-extras.json").exists():
        raise ValueError("Wrong stage or completion already attempted")
    source_root = Path(report["SourceRoot"]).resolve(strict=True)
    profile = ClientProfile(source_root / "MiniA.exe")
    if profile.hash != report["ClientProfileSHA256"]:
        raise ValueError("Original client profile changed")
    recovered = []
    for issue in report["Unconverted"]:
        if "::" in issue["Source"]:
            continue
        source = Path(issue["Source"]).resolve(strict=True)
        if source_root not in source.parents:
            raise ValueError("Source outside recorded root")
        raw = source.read_bytes()
        if sha256(raw) != issue["SourceSHA256"]:
            raise ValueError("Original changed")
        extra = {}
        if source.suffix.lower() == ".egp" and issue["Reason"].startswith("Container not recognized"):
            key = raw[0] ^ (ord("E") + 1)
            data = bytes(((value ^ key) - 1) & 255 for value in raw)
            if not typed_header(data):
                continue
            try:
                version = validate_group(data)
            except (ValueError, struct.error):
                continue
            if bytes(((value + 1) & 255) ^ key for value in data) != raw:
                raise ValueError("EGP full-byte round-trip mismatch")
            relative = Path("Data/Effect") / source.relative_to(source_root / "data/effect")
            method = "legacy-EGP-header-derived-xor-add1-native-layout-roundtrip"
            extra.update({"ContainerVersion": "0x%04X" % version, "EGPTopLevelLayout": "verified",
                          "FullEffectGraphOrRender": False})
        elif source.suffix.lower() == ".mtf" and "destination collision" in issue["Reason"]:
            native, method = decode_wrapper(raw, "texture", profile)
            if native.startswith(b"DDS "):
                data, native_format = native, "DDS"
            elif native.startswith(b"\x89PNG\r\n\x1a\n"):
                data, native_format = raster_to_legacy_dds(native, "PNG"), "PNG"
            else:
                raise ValueError("Conflicting variant is not a verified native DDS/PNG")
            rgba = load_pixels(data)
            relative = Path("Textures/_Variants") / source.relative_to(source_root / "textures").with_suffix(".dds")
            original_relative = Path("Textures") / source.relative_to(source_root / "textures").with_suffix(".dds")
            extra.update({"VariantOf": str(original_relative), "VariantRequiresManualSelection": True,
                          "NativeFormat": native_format, "Width": rgba.width, "Height": rgba.height,
                          "PixelSHA256": sha256(rgba.tobytes()), "PixelsAndAlphaVerified": True,
                          "PNG": str(output / "ImagesPNG" / source.relative_to(source_root / "textures").with_suffix(".png"))})
        else:
            continue
        destination = output / "Ready" / relative
        if destination.exists():
            raise ValueError("Extra destination already exists; refuse replacement")
        write_new(destination, data)
        report["Files"].append({"Source": str(source), "RelativeOutput": str(relative), "Output": str(destination),
                                "SourceBytes": len(raw), "OutputBytes": len(data), "Method": method,
                                "SourceSHA256": sha256(raw), "OutputSHA256": sha256(data), "Status": "created", **extra})
        recovered.append(issue)
    report["Unconverted"] = [i for i in report["Unconverted"] if i not in recovered]
    report["Issues"] = len(report["Unconverted"])
    report["Rows"] = len(report["Files"])
    report["UniqueReadyFiles"] = len(set(r["Output"].lower() for r in report["Files"]))
    report["Methods"] = dict(Counter(r["Method"] for r in report["Files"]))
    report["ExtraCompletion"] = {"RecoveredFiles": len(recovered), "OriginalsUnchanged": True}
    report["Limitations"].append("Textures/_Variants/gui/gui/combox25.dds differs from the original DDS of that name; both are preserved, no automatic replacement.")
    report["Limitations"].append("Legacy EGP plaintext recovery uses its known native header and exact full-byte round-trip plus top-level/root block layout, not a full graph parse.")
    for source, digest in report["SourceHashes"].items():
        if sha256(Path(source).read_bytes()) != digest:
            raise ValueError("Original hash changed")
    for row in report["Files"]:
        if sha256(Path(row["Output"]).read_bytes()) != row["OutputSHA256"]:
            raise ValueError("Output read-back hash mismatch")
    write_new(output / "report-before-extras.json", initial)
    report_path.write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
    stream = io.StringIO(newline="")
    writer = csv.DictWriter(stream, fieldnames=list(dict.fromkeys(k for row in report["Files"] for k in row)))
    writer.writeheader()
    writer.writerows(report["Files"])
    (output / "manifest.csv").write_bytes(stream.getvalue().encode("utf-8-sig"))
    (output / "unconverted.json").write_text(json.dumps(report["Unconverted"], ensure_ascii=False, indent=2), encoding="utf-8")
    print(json.dumps({k: report[k] for k in ("UniqueReadyFiles", "Issues", "ExtraCompletion")}))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", required=True, type=Path)
    finish(parser.parse_args().output)
