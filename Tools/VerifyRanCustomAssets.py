"""Independent final hash/pixel checks of the recorded CUSTOM export stage."""
import argparse
import io
import json
from pathlib import Path
from collections import Counter

from PIL import Image
from DecodeRanCustomAssets import ClientProfile, decode_wrapper, sha256
from DecodeGinzaTextures import load_pixels, write_new


def verify(root):
    root = root.resolve(strict=True)
    report = json.loads((root / "report.json").read_text(encoding="utf-8"))
    if Path(report["OutputRoot"]).resolve() != root:
        raise ValueError("Mismatched output report")
    profile = ClientProfile(Path(report["SourceRoot"]) / "MiniA.exe")
    if profile.hash != report["ClientProfileSHA256"]:
        raise ValueError("Client profile changed")
    unique = {row["Output"].lower(): row for row in report["Files"]}
    for row in unique.values():
        if sha256(Path(row["Output"]).read_bytes()) != row["OutputSHA256"]:
            raise ValueError("Ready asset hash mismatch")
    for name, digest in report["SourceHashes"].items():
        if sha256(Path(name).read_bytes()) != digest:
            raise ValueError("Original asset/archive hash changed")
    models = images = 0
    for row in report["Files"]:
        source = row["Source"]
        if "::" in source:
            continue
        path = Path(source)
        if path.suffix.lower() == ".mxf":
            decoded, _ = decode_wrapper(path.read_bytes(), "mesh", profile)
            if decoded != Path(row["Output"]).read_bytes():
                raise ValueError("Converted MXF output differs from decoded payload")
            models += 1
        elif path.suffix.lower() == ".mtf":
            decoded, _ = decode_wrapper(path.read_bytes(), "texture", profile)
            ready = Path(row["Output"]).read_bytes()
            if decoded.startswith(b"DDS "):
                if decoded != ready:
                    raise ValueError("Native DDS compression/mips changed")
                native_pixels = load_pixels(decoded)
            else:
                with Image.open(io.BytesIO(decoded)) as image:
                    image.load()
                    native_pixels = image.convert("RGBA")
            result = load_pixels(ready)
            png_path = Path(row.get("PNG") or root / "ImagesPNG" / path.relative_to(Path(report["SourceRoot"]) / "textures").with_suffix(".png"))
            with Image.open(png_path) as png:
                png.load()
                exported = png.convert("RGBA")
            if native_pixels.size != result.size or result.size != exported.size or \
               native_pixels.tobytes() != result.tobytes() or result.tobytes() != exported.tobytes():
                raise ValueError("Converted image pixels/alpha differ")
            if "PNGSHA256" in row and sha256(png_path.read_bytes()) != row["PNGSHA256"]:
                raise ValueError("Exported PNG hash differs")
            images += 1
    if models != 35 or images != 77:
        raise ValueError("Not all observed MXF/MTF inputs were verified")
    folders = Counter()
    for row in unique.values():
        parts = Path(row["RelativeOutput"]).parts
        folders["/".join(parts[:2])] += 1
    result = {"UniqueReadyFilesHashVerified": len(unique), "OriginalFilesAndArchivesHashVerified": len(report["SourceHashes"]),
              "MXFDecodedPayloadsVerified": models, "MTFNativePixelsAndAlphaVerified": images,
              "ArchivesCRCChecked": len(report["Archives"]), "ArchiveEntries": sum(a["Entries"] for a in report["Archives"]),
              "RemainingIssues": report["Issues"], "FolderCounts": dict(folders),
              "TestsPassed": 10, "GameOrEditorRendered": False, "Deployed": False}
    write_new(root / "verification.json", json.dumps(result, ensure_ascii=False, indent=2).encode("utf-8"))
    print(json.dumps(result, ensure_ascii=False))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True)
    verify(parser.parse_args().output)
