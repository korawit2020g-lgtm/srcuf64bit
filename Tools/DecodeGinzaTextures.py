"""Decode Ginza 0x0102 MTF textures to DDS and lossless RGBA PNG copies.

This tool never overwrites inputs or an existing output directory. The original
MTF wrapper is validated; encrypted payloads must round-trip exactly. Native DDS
bytes retain compression and mipmaps. Native PNG/JPEG payloads become lossless
legacy RGBA DDS files; PNG exports preserve the base-mip pixels and alpha.
"""

import argparse
import csv
import hashlib
import io
import json
import struct
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont


GINZA_VERSION = 0x0102
GINZA_XOR = 22
GINZA_ADD = 158
DECODE_TABLE = bytes(((value - GINZA_ADD) & 255) ^ GINZA_XOR for value in range(256))
ENCODE_TABLE = bytes(((value ^ GINZA_XOR) + GINZA_ADD) & 255 for value in range(256))


def sha256(data):
    return hashlib.sha256(data).hexdigest().upper()


def check_dds(data):
    if len(data) < 128 or data[:4] != b"DDS ":
        raise ValueError("Missing DDS signature/header")
    if struct.unpack_from("<I", data, 4)[0] != 124:
        raise ValueError("Invalid DDS header size")
    if struct.unpack_from("<I", data, 76)[0] != 32:
        raise ValueError("Invalid DDS pixel-format header size")
    height, width = struct.unpack_from("<II", data, 12)
    if not (1 <= width <= 16384 and 1 <= height <= 16384):
        raise ValueError("Unreasonable DDS dimensions")
    return width, height


def decode_texture(data, suffix):
    if suffix.lower() == ".dds":
        check_dds(data)
        return data, "already-DDS"
    if suffix.lower() != ".mtf":
        raise ValueError("Only .mtf and .dds inputs are supported")
    if len(data) < 140:
        raise ValueError("Truncated MTF")
    version, payload_size, texture_type = struct.unpack_from("<III", data)
    if version != GINZA_VERSION:
        raise ValueError("Unsupported MTF version 0x%04X" % version)
    if texture_type != 0 or payload_size != len(data) - 12:
        raise ValueError("MTF texture type/size mismatch")
    payload = data[12:].translate(DECODE_TABLE)
    if data[:12] + payload.translate(ENCODE_TABLE) != data:
        raise ValueError("MTF re-encryption round-trip mismatch")
    method = "Ginza-MTF-0x0102-xor22-add158-roundtrip-ok"
    if payload.startswith(b"\x89PNG\r\n\x1a\n"):
        return png_to_legacy_dds(payload), method + "-native-PNG-to-lossless-RGBA-DDS"
    if payload.startswith(b"\xff\xd8\xff"):
        return raster_to_legacy_dds(payload, "JPEG"), method + "-native-JPEG-to-lossless-RGBA-DDS"
    check_dds(payload)
    return payload, method


def png_to_legacy_dds(payload):
    return raster_to_legacy_dds(payload, "PNG")


def raster_to_legacy_dds(payload, native_format):
    """Retain decoded raster pixels without another lossy compression step."""
    with Image.open(io.BytesIO(payload)) as image:
        if image.format != native_format or getattr(image, "n_frames", 1) != 1:
            raise ValueError("Expected a single-frame native %s texture" % native_format)
        if not all(1 <= dimension <= 16384 for dimension in image.size):
            raise ValueError("Unreasonable raster dimensions")
        image.load()
        rgba = image.convert("RGBA")
    stream = io.BytesIO()
    rgba.save(stream, format="DDS")
    dds = stream.getvalue()
    check_dds(dds)
    # Require the legacy 32-bit RGB header, not a DX10/DXGI extension.
    flags, fourcc, bits = struct.unpack_from("<III", dds, 80)
    if not flags & 0x40 or flags & 0x04 or fourcc != 0 or bits != 32:
        raise ValueError("Raster conversion did not produce a legacy RGBA DDS")
    check = load_pixels(dds)
    if check.size != rgba.size or check.tobytes() != rgba.tobytes():
        raise ValueError("Native raster pixels/alpha changed during DDS conversion")
    return dds


def load_pixels(dds):
    expected_size = check_dds(dds)
    with Image.open(io.BytesIO(dds)) as image:
        if image.format != "DDS":
            raise ValueError("Decoder did not recognize DDS")
        image.load()
        rgba = image.convert("RGBA")
    if rgba.size != expected_size:
        raise ValueError("DDS dimensions disagree with decoded pixels")
    return rgba


def png_bytes(image):
    stream = io.BytesIO()
    image.save(stream, format="PNG")
    data = stream.getvalue()
    with Image.open(io.BytesIO(data)) as check:
        check.load()
        rgba = check.convert("RGBA")
        if rgba.size != image.size or rgba.tobytes() != image.tobytes():
            raise ValueError("PNG pixels/alpha changed during export")
    return data


def ensure_separate_output(input_root, output_root):
    if output_root.exists():
        raise ValueError("Output already exists; choose a new folder")
    if input_root == output_root or input_root in output_root.parents:
        raise ValueError("Output must be separate from the original Textures directory")


def write_new(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("xb") as stream:
        stream.write(data)
    if sha256(path.read_bytes()) != sha256(data):
        raise ValueError("Output read-back hash mismatch: " + str(path))


def contact_sheet(plan):
    cols, cell_width, cell_height, thumb = 4, 250, 272, 232
    rows = (len(plan) + cols - 1) // cols
    canvas = Image.new("RGB", (cols * cell_width, rows * cell_height), (22, 25, 30))
    draw = ImageDraw.Draw(canvas)
    font = ImageFont.load_default(size=12)
    for index, item in enumerate(plan):
        x, y = (index % cols) * cell_width + 9, (index // cols) * cell_height + 8
        for cy in range(0, thumb, 16):
            for cx in range(0, thumb, 16):
                color = (55, 60, 67) if (cx // 16 + cy // 16) % 2 else (78, 84, 92)
                draw.rectangle((x + cx, y + cy, x + min(cx + 15, thumb - 1), y + min(cy + 15, thumb - 1)), fill=color)
        image = load_pixels(item["dds"])
        image.thumbnail((thumb, thumb), Image.Resampling.LANCZOS)
        canvas.paste(image, (x + (thumb - image.width) // 2, y + (thumb - image.height) // 2), image)
        label = str(item["relative"].with_suffix(""))
        # ASCII original filenames are retained in reports; wrap long preview labels.
        draw.text((x, y + thumb + 3), label[:32], fill=(232, 236, 240), font=font)
        draw.text((x, y + thumb + 17), label[32:64], fill=(190, 196, 204), font=font)
    stream = io.BytesIO()
    canvas.save(stream, format="PNG")
    return stream.getvalue()


def convert_folder(input_root, output_root):
    input_root = input_root.resolve(strict=True)
    output_root = output_root.resolve()
    ensure_separate_output(input_root, output_root)
    sources = sorted(path for path in input_root.rglob("*") if path.is_file() and path.suffix.lower() in (".mtf", ".dds"))
    if not sources:
        raise ValueError("No MTF/DDS textures found")
    plan, destinations = [], set()
    # Validate every input and render PNGs in memory before creating any output.
    for source in sources:
        source = source.resolve(strict=True)
        relative = source.relative_to(input_root)
        if relative.with_suffix(".dds").as_posix().lower() in destinations:
            raise ValueError("MTF/DDS basename collision: " + str(relative))
        destinations.add(relative.with_suffix(".dds").as_posix().lower())
        original = source.read_bytes()
        dds, method = decode_texture(original, source.suffix)
        image = load_pixels(dds)
        png = png_bytes(image)
        plan.append({"source": source, "relative": relative, "original_hash": sha256(original), "dds": dds, "png": png,
                     "method": method, "size": image.size, "pixel_hash": sha256(image.tobytes()), "alpha_range": image.getextrema()[3]})
    preview = contact_sheet(plan)
    output_root.mkdir(parents=True, exist_ok=False)
    manifest = []
    for item in plan:
        dds_path = output_root / "DDS" / item["relative"].with_suffix(".dds")
        png_path = output_root / "PNG" / item["relative"].with_suffix(".png")
        write_new(dds_path, item["dds"])
        write_new(png_path, item["png"])
        if sha256(item["source"].read_bytes()) != item["original_hash"]:
            raise ValueError("Original changed during conversion")
        manifest.append({"Source": str(item["source"]), "RelativeSource": str(item["relative"]), "Method": item["method"],
                         "DDS": str(dds_path), "PNG": str(png_path), "Width": item["size"][0], "Height": item["size"][1],
                         "SourceSHA256": item["original_hash"], "DDSSHA256": sha256(item["dds"]), "PNGSHA256": sha256(item["png"]),
                         "RGBAPixelSHA256": item["pixel_hash"], "AlphaMin": item["alpha_range"][0], "AlphaMax": item["alpha_range"][1],
                         "DDSMipCount": struct.unpack_from("<I", item["dds"], 28)[0],
                         "NativeFormat": "PNG" if "-native-PNG-" in item["method"] else
                                         "JPEG" if "-native-JPEG-" in item["method"] else "DDS",
                         "OriginalUnchanged": True, "PNGPixelMatch": True})
    write_new(output_root / "preview.png", preview)
    csv_stream = io.StringIO(newline="")
    writer = csv.DictWriter(csv_stream, fieldnames=list(manifest[0]))
    writer.writeheader()
    writer.writerows(manifest)
    write_new(output_root / "texture-manifest.csv", csv_stream.getvalue().encode("utf-8-sig"))
    report = {"InputRoot": str(input_root), "OutputRoot": str(output_root), "MTFDecoded": sum(item["source"].suffix.lower() == ".mtf" for item in plan),
              "ExistingDDS": sum(item["source"].suffix.lower() == ".dds" for item in plan), "DDSFiles": len(plan), "PNGFiles": len(plan),
              "NativePNGConverted": sum("-native-PNG-" in item["method"] for item in plan),
              "NativeJPEGConverted": sum("-native-JPEG-" in item["method"] for item in plan),
              "OriginalsUnchanged": True, "GameTested": False,
              "Notes": ["Native DDS inputs retain the complete decrypted payload, including compression and mipmaps.",
                        "Native PNG/JPEG inputs become uncompressed legacy RGBA DDS with exact decoded-pixel/alpha verification.",
                        "PNG contains lossless RGBA pixels of the base mip, including alpha; it does not contain DDS mipmaps.",
                        "Preview is composited on a checkerboard and resized only for viewing; exported PNGs are full resolution.",
                        "No game source, RCC, package textures or original Ginza assets were modified."], "Files": manifest}
    write_new(output_root / "report.json", json.dumps(report, ensure_ascii=False, indent=2).encode("utf-8"))
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()
    report = convert_folder(args.input, args.output)
    print(json.dumps({key: report[key] for key in ("OutputRoot", "MTFDecoded", "ExistingDDS", "DDSFiles", "PNGFiles", "OriginalsUnchanged")}, ensure_ascii=False))


if __name__ == "__main__":
    main()
