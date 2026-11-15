"""Independent read-back verification of this task's three decoded datasets."""
import argparse
import io
import json
from pathlib import Path

from PIL import Image
import DecodeGinzaMeshes as mesh
import DecodeGinzaTextures as texture
import DecodeGinzaSkinobjectFolder as skinobject


def verify(root):
    root = root.resolve(strict=True)
    meshes = json.loads((root / "Meshes/report.json").read_text(encoding="utf-8"))
    gui = json.loads((root / "GuiImages/report.json").read_text(encoding="utf-8"))
    pieces = json.loads((root / "SkinobjectDecoded/report.json").read_text(encoding="utf-8"))
    references = sorted({str(Path(pair["Plain"]).parent) for pair in meshes["KnownPairs"]})
    encode, decode, pairs = mesh.recover_cipher([Path(path) for path in references])
    for index, row in enumerate(meshes["Files"]):
        raw = Path(row["Source"]).read_bytes()
        output = Path(row["Output"]).read_bytes()
        assert mesh.sha256(raw) == row["SourceSHA256"]
        assert mesh.sha256(output) == row["OutputSHA256"]
        assert mesh.x_header(output) == row["Header"]
        assert output.translate(encode) == raw
        if (index + 1) % 500 == 0:
            print("Verified mesh hashes/round-trips %d/%d" % (index + 1, len(meshes["Files"])), flush=True)
    for row in gui["Files"]:
        raw = Path(row["Source"]).read_bytes()
        dds = Path(row["DDS"]).read_bytes()
        png = Path(row["PNG"]).read_bytes()
        assert texture.sha256(raw) == row["SourceSHA256"]
        assert texture.sha256(dds) == row["DDSSHA256"]
        assert texture.sha256(png) == row["PNGSHA256"]
        pixels = texture.load_pixels(dds)
        assert texture.sha256(pixels.tobytes()) == row["RGBAPixelSHA256"]
        with Image.open(io.BytesIO(png)) as image:
            image.load()
            assert image.size == pixels.size and image.convert("RGBA").tobytes() == pixels.tobytes()
        native = raw[12:].translate(texture.DECODE_TABLE)
        assert native.translate(texture.ENCODE_TABLE) == raw[12:]
        if row["NativeFormat"] == "DDS":
            assert native == dds
        else:
            with Image.open(io.BytesIO(native)) as image:
                image.load()
                assert image.size == pixels.size and image.convert("RGBA").tobytes() == pixels.tobytes()
    print("Verified GUI DDS/PNG/pixels/alpha %d" % len(gui["Files"]), flush=True)
    for index, row in enumerate(pieces["Files"]):
        raw = Path(row["Source"]).read_bytes()
        output = Path(row["Output"]).read_bytes()
        assert skinobject.sha256(raw) == row["SourceSHA256"]
        assert skinobject.sha256(output) == row["OutputSHA256"]
        expected, method = skinobject.decode_asset(raw, Path(row["Source"]).suffix.lower())
        assert expected == output and method == row["Method"]
        if (index + 1) % 3000 == 0:
            print("Verified Skinobject hashes/round-trips %d/%d" % (index + 1, len(pieces["Files"])), flush=True)
    for row in pieces["Errors"]:
        assert skinobject.sha256(Path(row["Source"]).read_bytes()) == row["SourceSHA256"]
        assert Path(row["Source"]).stat().st_size == 0
    result = {"MeshesVerified": len(meshes["Files"]), "GUITexturesVerified": len(gui["Files"]),
              "SkinobjectFilesVerified": len(pieces["Files"]), "EmptySourceFiles": len(pieces["Errors"]),
              "SourceHashesUnchanged": True, "AllOutputHashesMatch": True,
              "AllCipherRoundTripsMatch": True, "GUIRGBAAndAlphaMatch": True,
              "GameOrEditorRendered": False, "DeployedToGame": False}
    (root / "verification.json").write_text(json.dumps(result, indent=2), encoding="utf-8")
    print(json.dumps(result))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", required=True, type=Path)
    args = parser.parse_args()
    verify(args.root)
