"""Read-only source decoding for the verified RAN CUSTOM client profile.

Output is always staged outside the source tree. Never patch/execute the client,
overwrite assets, deploy, or silently treat unknown binary data as decoded.
"""
import argparse
import csv
import hashlib
import io
import json
import re
import struct
import subprocess
import zipfile
from collections import Counter
from pathlib import Path, PurePosixPath

from PIL import Image

from DecodeGinzaMeshes import x_header
from DecodeGinzaSkinobjectFolder import native_header
from DecodeGinzaTextures import check_dds, load_pixels, png_bytes, raster_to_legacy_dds, write_new, contact_sheet

MASK = 0xFFFFFFFF


def sha256(data):
    return hashlib.sha256(data).hexdigest().upper()


class ClientProfile:
    def __init__(self, path):
        self.path = Path(path)
        self.raw = self.path.read_bytes()
        self.hash = sha256(self.raw)
        pe = struct.unpack_from("<I", self.raw, 0x3C)[0]
        if self.raw[:2] != b"MZ" or self.raw[pe:pe + 4] != b"PE\0\0":
            raise ValueError("Not a PE executable")
        count = struct.unpack_from("<H", self.raw, pe + 6)[0]
        optional_size = struct.unpack_from("<H", self.raw, pe + 20)[0]
        if struct.unpack_from("<H", self.raw, pe + 24)[0] != 0x10B:
            raise ValueError("Profile requires PE32")
        self.base = struct.unpack_from("<I", self.raw, pe + 52)[0]
        self.sections = [struct.unpack_from("<IIII", self.raw, pe + 24 + optional_size + i * 40 + 8)
                         for i in range(count)]
        # Fail closed if this is not the bounded-disassembled decoder build.
        if self.read_va(0x6E09DD, 5) != b"\xBB\xC5\x9D\x1C\x81" or \
           self.read_va(0x71517D, 6) != b"\x8A\x92\x68\x91\xDD\x00":
            raise ValueError("Unsupported CUSTOM decoder build")

    def read_va(self, va, length):
        rva = va - self.base
        for virtual_size, start, raw_size, offset in self.sections:
            if start <= rva and rva + length <= start + raw_size:
                return self.raw[offset + rva - start:offset + rva - start + length]
        raise ValueError("VA not within file-backed section")


def avalanche(value):
    value = ((value ^ (value >> 16)) * 0x85EBCA6B) & MASK
    value = ((value ^ (value >> 13)) * 0xC2B2AE35) & MASK
    return value ^ (value >> 16)


def rol(value, shift):
    shift &= 31
    return ((value << shift) | (value >> ((32 - shift) & 31))) & MASK


def next_word(state):
    x, y, z, w = state
    t = x ^ ((x << 11) & MASK)
    v = w ^ t ^ (((w >> 11) ^ t) >> 8)
    state[:] = [y, z, w, v]
    return v


def init_state(key, seed, size):
    k0, k1, k2, k3 = struct.unpack("<4I", key)
    s0 = avalanche(k0 ^ seed)
    s1 = avalanche(k1 ^ s0 ^ size)
    s2 = avalanche(k2 ^ s1 ^ ((seed * 0x9E3779B9) & MASK))
    s3 = avalanche(k3 ^ s2 ^ ((size * 0x85EBCA6B) & MASK))
    state = [s0, s1, s2, s3]
    if not any(state):
        state[3] = 1
    for _ in range(16):
        next_word(state)
    return state


def stream_transform(payload, key, seed, encrypt=False):
    """Client 0x6E09B0: word rotation/addition + xorshift, checked plaintext hash."""
    state = init_state(key, seed, len(payload))
    result = bytearray(len(payload))
    digest = 0x811C9DC5
    full = len(payload) & ~3
    for offset in range(0, full, 4):
        word = struct.unpack_from("<I", payload, offset)[0]
        rand = next_word(state)
        mixed = (rand * 0x9E3779B1) & MASK
        shift = rand >> 27
        if encrypt:
            plain = word
            word = (rol(word ^ mixed, shift) + rand) & MASK
        else:
            word = rol((word - rand) & MASK, 32 - shift) ^ mixed
            plain = word
        struct.pack_into("<I", result, offset, word)
        digest = (rol(digest ^ plain, 5) * 0x9E3779B1) & MASK
    rand = next_word(state)
    for offset in range(full, len(payload)):
        value = payload[offset] ^ (rand & 255)
        result[offset] = value
        plain = payload[offset] if encrypt else value
        digest = (rol(digest ^ plain, 5) * 0x9E3779B1) & MASK
        rand >>= 8
    return bytes(result), avalanche(digest ^ len(payload))


def positional_transform(data, table, encrypt=False):
    if len(table) != 256:
        raise ValueError("Position table must have 256 bytes")
    if encrypt:
        return bytes(((value ^ table[index & 255]) - 1) & 255 for index, value in enumerate(data))
    return bytes(((value + 1) & 255) ^ table[index & 255] for index, value in enumerate(data))


def outer_transform(data, encrypt=False):
    """Verified RCC outer cipher at client 0x762D30; state resets per entry."""
    delta, feedback = 0xC7, 0xD2
    out = bytearray(len(data))
    for index, value in enumerate(data):
        if encrypt:
            tmp = ((value ^ feedback) + delta) & 255
            cipher = ((tmp << 3) | (tmp >> 5)) & 255
            out[index] = cipher
        else:
            cipher = value
            tmp = ((value >> 3) | (value << 5)) & 255
            out[index] = ((tmp - delta) & 255) ^ feedback
        delta = (delta + 0xD5) & 255
        feedback = (feedback + cipher - 0x2B) & 255
    return bytes(out)


def decode_wrapper(raw, kind, profile):
    if len(raw) < 12:
        raise ValueError("Truncated wrapper")
    version, size, filetype = struct.unpack_from("<3I", raw)
    if filetype not in (0, 1, 2) or size <= 0:
        raise ValueError("Invalid wrapper type/size")
    stream_version = 0x202 if kind == "mesh" else 0x203
    if version == stream_version:
        if len(raw) != size + 24:
            raise ValueError("Stream wrapper length mismatch")
        seed, checksum, reserved = struct.unpack_from("<3I", raw, 12)
        key = profile.read_va(0xC88FC0 if kind == "mesh" else 0xC86C98, 16)
        decoded, computed = stream_transform(raw[24:], key, seed)
        if computed != checksum:
            raise ValueError("Client plaintext checksum mismatch")
        encrypted, _ = stream_transform(decoded, key, seed, True)
        if encrypted != raw[24:]:
            raise ValueError("Stream full-byte round-trip mismatch")
        return decoded, "custom-%s-0x%04X-stream-checksum-roundtrip" % (kind, version)
    if len(raw) != size + 12:
        raise ValueError("Position wrapper length mismatch")
    tables = {"mesh": {0x200: 0xDD9068, 0x201: 0xDD9168},
              "texture": {0x200: 0xDD86A0, 0x201: 0xDD87A0, 0x202: 0xDD88A0}}
    if version in tables[kind]:
        table = profile.read_va(tables[kind][version], 256)
        decoded = positional_transform(raw[12:], table)
        encoded = positional_transform(decoded, table, True)
    elif version == 0x100:
        add, xor = (8, 0x85) if kind == "mesh" else (5, 0x84)
        decoded = bytes(((value + add) & 255) ^ xor for value in raw[12:])
        encoded = bytes(((value ^ xor) - add) & 255 for value in decoded)
        if kind == "mesh" and not decoded.startswith(b"xof "):
            # One old X-named 0x0100 wrapper uses this legacy profile. Its
            # compressed payload and full data tree were verified with D3DX.
            decoded = bytes(((value - 124) & 255) ^ 200 for value in raw[12:])
            x_header(decoded)
            encoded = bytes(((value ^ 200) + 124) & 255 for value in decoded)
            if encoded != raw[12:]:
                raise ValueError("Legacy 0x0100 round-trip mismatch")
            return decoded, "legacy-mesh-0x0100-xor200-add124-roundtrip"
    else:
        raise ValueError("Unsupported %s wrapper 0x%04X" % (kind, version))
    if encoded != raw[12:]:
        raise ValueError("Position full-byte round-trip mismatch")
    return decoded, "custom-%s-0x%04X-roundtrip" % (kind, version)


def typed_header(data):
    if len(data) < 136:
        return False
    for tag in (b"default\0", b"AnimContainer\0", b"SANIMCONINFO\0", b"EFF_PROPGROUP\0"):
        if data.startswith(tag) and not any(data[len(tag):128]):
            return True
    return False


def decode_container(raw):
    if not raw:
        raise ValueError("Original asset is empty")
    if typed_header(raw):
        return raw, "already-native-container"
    decoded = outer_transform(raw)
    if outer_transform(decoded, True) != raw:
        raise ValueError("RCC outer full-byte round-trip mismatch")
    if typed_header(decoded):
        return decoded, "custom-RCC-outer-roundtrip-native-inner-preserved"
    # This secondary legacy transform was fully matched to four independent
    # native Ginza CPS references. Its entire 256-byte mapping is reversible.
    if decoded.startswith(bytes.fromhex("e7e6f9e2f6fff783")):
        plain = bytes(((value ^ 137) - 10) & 255 for value in decoded)
        if native_header(plain) and bytes(((value + 10) & 255) ^ 137 for value in plain) == decoded:
            return plain, "custom-RCC-outer-plus-verified-legacy-CPS-roundtrip"
    raise ValueError("Container not recognized after outer decode; do not guess another cipher")


def safe_member(name):
    if not name or "\0" in name or ":" in name or name.startswith(("/", "\\")):
        raise ValueError("Unsafe archive member")
    path = PurePosixPath(name.replace("\\", "/"))
    if not path.parts or any(p in ("", ".", "..") or p.rstrip(" .") != p for p in path.parts):
        raise ValueError("Unsafe archive traversal/name")
    for part in path.parts:
        if re.match(r"^(CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])(\.|$)", part, re.I):
            raise ValueError("Reserved Windows archive name")
        if any(ord(c) < 32 or c in '<>"|?*' for c in part):
            raise ValueError("Invalid Windows archive name")
    return Path(*path.parts)


def check_archive(z):
    destinations = set()
    for entry in z.infolist():
        relative = safe_member(entry.filename)
        key = relative.as_posix().lower()
        if key in destinations:
            raise ValueError("Case-insensitive duplicate archive entry: " + entry.filename)
        destinations.add(key)
        if entry.flag_bits & 1 or (entry.external_attr >> 16) & 0xF000 == 0xA000:
            raise ValueError("Encrypted/symlink archive member")
        if entry.file_size > 512 * 1024 * 1024:
            raise ValueError("Oversized archive member")


def classify_texture(raw):
    if raw.startswith(b"DDS "):
        # DXT2/DXT4 are supported by D3DX9 but not Pillow. Existing DDS bytes
        # are copied unchanged, and native validation decides runtime support.
        return "DDS", check_dds(raw)
    with Image.open(io.BytesIO(raw)) as image:
        if image.format not in ("DDS", "PNG", "JPEG", "TGA", "BMP", "TIFF"):
            raise ValueError("Unsupported runtime image format: " + str(image.format))
        if not all(1 <= d <= 16384 for d in image.size):
            raise ValueError("Invalid image dimensions")
        # Fully load DDS and decoded MTF separately; existing images require
        # native D3DX image-info validation below before entering Ready.
        return image.format, image.size


class Conversion:
    def __init__(self, source, output, validator, texture_validator, dll):
        self.source = Path(source).resolve(strict=True)
        self.output = Path(output).resolve()
        if self.output.exists() or self.output == self.source or self.source in self.output.parents:
            raise ValueError("Output must be a fresh directory outside the input")
        self.profile = ClientProfile(self.source / "MiniA.exe")
        self.validator, self.texture_validator, self.dll = map(Path, (validator, texture_validator, dll))
        if not all(p.is_file() for p in (self.validator, self.texture_validator, self.dll)):
            raise ValueError("Native validation tool/DLL missing")
        for name in ("data/skinobject/skinobject.rcc", "data/animation/animation.rcc", "data/effect/char/effectchar.rcc"):
            with zipfile.ZipFile(self.source / name) as archive:
                check_archive(archive)
        self.output.mkdir(parents=True, exist_ok=False)
        self.ready = self.output / "Ready"
        self.rows, self.errors, self.archives, self.originals = [], [], [], {}
        self.destinations = {}
        self.native_checks, self.preview = {}, []

    def source_bytes(self, path):
        data = path.read_bytes()
        digest = sha256(data)
        if str(path) in self.originals and self.originals[str(path)] != digest:
            raise ValueError("Original changed during conversion: " + str(path))
        self.originals[str(path)] = digest
        return data

    def record_error(self, source, raw, message, relative=None):
        row = {"Source": str(source), "Bytes": len(raw), "SourceSHA256": sha256(raw), "Reason": message}
        if relative is not None and raw:
            path = self.output / "Audit" / "Unconverted" / relative
            if not path.exists():
                write_new(path, raw)
            row["PreservedOriginal"] = str(path)
        self.errors.append(row)

    def save(self, source, relative, raw, data, method, extra=None):
        destination = self.ready / relative
        key = str(relative).lower()
        if key in self.destinations:
            if destination.read_bytes() != data:
                self.record_error(source, raw, "Differing destination collision; kept first verified output", relative)
                return None
            status = "identical-output-shared"
        else:
            write_new(destination, data)
            self.destinations[key] = sha256(data)
            status = "created"
        row = {"Source": str(source), "RelativeOutput": str(relative), "Output": str(destination),
               "SourceBytes": len(raw), "OutputBytes": len(data), "Method": method,
               "SourceSHA256": sha256(raw), "OutputSHA256": sha256(data), "Status": status}
        if extra:
            row.update(extra)
        self.rows.append(row)
        return row

    def validate_batches(self, paths, exe):
        outcomes = {}
        for offset in range(0, len(paths), 25):
            batch = paths[offset:offset + 25]
            result = subprocess.run([str(exe), str(self.dll), *map(str, batch)], capture_output=True, text=True, timeout=90)
            lines = (result.stdout + result.stderr).splitlines()
            for line in lines:
                fields = line.split("\t")
                if len(fields) >= 2 and fields[0] in ("PASS", "FAIL"):
                    outcomes[fields[1].lower()] = (fields[0] == "PASS", "\t".join(fields[2:]))
            for path in batch:
                if str(path).lower() not in outcomes:
                    raise ValueError("Native validator omitted an input: " + str(path) + "\n" + result.stdout + result.stderr)
            if (offset + len(batch)) % 500 == 0 or offset + len(batch) == len(paths):
                print("Native validation %s %d/%d" % (exe.name, offset + len(batch), len(paths)), flush=True)
        return outcomes

    def promote_candidates(self, candidates, exe):
        results = self.validate_batches([item["stage"] for item in candidates], exe)
        for item in candidates:
            good, details = results[str(item["stage"]).lower()]
            raw = self.source_bytes(item["source"])
            if good:
                row = self.save(item["source"], item["relative"], raw, item["stage"].read_bytes(),
                                item["method"], dict(item.get("extra", {}), NativeValidation=details))
                if row:
                    self.native_checks[str(item["relative"])] = details
            else:
                self.record_error(item["source"], raw, "Native validation failed: " + details, item["relative"])

    def meshes(self):
        candidates = []
        for folder in ("data/skeleton", "data/skin"):
            for source in sorted((self.source / folder).rglob("*")):
                if not source.is_file() or source.suffix.lower() not in (".x", ".mxf", ".lst"):
                    continue
                raw = self.source_bytes(source)
                relative = Path("Data") / Path(folder).name.capitalize() / source.relative_to(self.source / folder)
                if source.suffix.lower() == ".lst" or source.name.lower() == "preload_skin.x":
                    if not raw or b"\0" in raw:
                        self.record_error(source, raw, "Preload list is not recognized as text", relative)
                    else:
                        self.save(source, relative, raw, raw, "native-preload-list-preserved")
                    continue
                try:
                    if raw.startswith(b"xof "):
                        data, method = raw, "already-native-X"
                    else:
                        data, method = decode_wrapper(raw, "mesh", self.profile)
                    header = x_header(data)
                    relative = relative.with_suffix(".x")
                    stage = self.output / "Audit" / "Candidates" / relative
                    # MXF/X pairs may share names. Separate candidates retain both.
                    if stage.exists():
                        stage = stage.with_name(source.name + ".candidate.x")
                    write_new(stage, data)
                    candidates.append({"source": source, "relative": relative, "stage": stage,
                                       "method": method, "extra": {"XHeader": header}})
                except (ValueError, OSError) as error:
                    self.record_error(source, raw, str(error), relative)
        self.promote_candidates(candidates, self.validator)

    def textures(self):
        root = self.source / "textures"
        candidates = []
        extensions = {".mtf", ".dds", ".png", ".jpg", ".jpeg", ".tga", ".bmp", ".tif", ".tiff"}
        for index, source in enumerate(sorted(p for p in root.rglob("*") if p.is_file() and p.suffix.lower() in extensions)):
            raw = self.source_bytes(source)
            relative = Path("Textures") / source.relative_to(root)
            try:
                extra = {}
                if source.suffix.lower() == ".mtf":
                    data, method = decode_wrapper(raw, "texture", self.profile)
                    native_format, dimensions = classify_texture(data)
                    dds = data if native_format == "DDS" else raster_to_legacy_dds(data, native_format)
                    rgba = load_pixels(dds)
                    png = png_bytes(rgba)
                    preview_path = self.output / "ImagesPNG" / source.relative_to(root).with_suffix(".png")
                    write_new(preview_path, png)
                    extra.update({"NativeFormat": native_format, "PNG": str(preview_path), "PNGSHA256": sha256(png),
                                  "PixelSHA256": sha256(rgba.tobytes()), "AlphaRange": rgba.getextrema()[3],
                                  "PixelsAndAlphaVerified": True})
                    # Previews limited to the converted images, never resave native DDS.
                    self.preview.append({"relative": source.relative_to(root), "dds": dds})
                    data = dds
                    relative = relative.with_suffix(".dds")
                else:
                    data, method = raw, "already-native-image-preserved"
                    native_format, dimensions = classify_texture(data)
                    extra["NativeFormat"] = native_format
                extra.update({"Width": dimensions[0], "Height": dimensions[1]})
                stage = self.output / "Audit" / "Candidates" / relative
                if stage.exists():
                    stage = stage.with_name(source.name + ".candidate.dds")
                write_new(stage, data)
                candidates.append({"source": source, "relative": relative, "stage": stage,
                                   "method": method, "extra": extra})
            except (ValueError, OSError, NotImplementedError) as error:
                self.record_error(source, raw, str(error), relative)
            if (index + 1) % 1000 == 0:
                print("Textures staged %d; issues=%d" % (index + 1, len(self.errors)), flush=True)
        self.promote_candidates(candidates, self.texture_validator)
        if self.preview:
            write_new(self.output / "preview-converted-textures.png", contact_sheet(self.preview))

    def archive(self, path, destination_folder):
        raw_archive = self.source_bytes(path)
        with zipfile.ZipFile(path) as z:
            check_archive(z)
            for index, entry in enumerate(z.infolist()):
                if entry.is_dir():
                    continue
                relative = safe_member(entry.filename)
                raw = z.read(entry)  # Python's reader checks the member CRC.
                if len(raw) != entry.file_size:
                    raise ValueError("Archive member length mismatch")
                extracted = self.output / "Audit" / "Extracted" / destination_folder / relative
                write_new(extracted, raw)
                source = str(path) + "::" + entry.filename
                try:
                    data, method = decode_container(raw)
                    row = self.save(source, destination_folder / relative, raw, data, method,
                                    {"Archive": str(path), "Member": entry.filename, "CRC32": "%08X" % entry.CRC,
                                     "ContainerVersion": "0x%04X" % struct.unpack_from("<I", data, 132)[0]})
                except ValueError as error:
                    self.record_error(source, raw, str(error))
                if (index + 1) % 1000 == 0:
                    print("RCC %s %d/%d" % (path.name, index + 1, len(z.infolist())), flush=True)
            self.archives.append({"Source": str(path), "SHA256": sha256(raw_archive), "Entries": len(z.infolist()),
                                  "ExpandedBytes": sum(e.file_size for e in z.infolist()), "CRCChecked": True})

    def containers(self):
        for folder, suffixes in [("animation", {".bin", ".lst"}), ("effect", {".egp"})]:
            root = self.source / "data" / folder
            for source in sorted(p for p in root.rglob("*") if p.is_file() and p.suffix.lower() in suffixes):
                raw = self.source_bytes(source)
                relative = Path("Data") / folder.capitalize() / source.relative_to(root)
                try:
                    if source.suffix.lower() == ".lst":
                        if not raw or b"\0" in raw:
                            raise ValueError("Preload list not text")
                        data, method = raw, "native-preload-list-preserved"
                    else:
                        data, method = decode_container(raw)
                    self.save(source, relative, raw, data, method)
                except ValueError as error:
                    self.record_error(source, raw, str(error), relative)
        for name, folder in [("data/skinobject/skinobject.rcc", "Data/Skinobject"),
                             ("data/animation/animation.rcc", "Data/Animation"),
                             ("data/effect/char/effectchar.rcc", "Data/Effect/Char")]:
            self.archive(self.source / name, Path(folder))

    def verify_and_report(self):
        for source, digest in self.originals.items():
            if sha256(Path(source).read_bytes()) != digest:
                raise ValueError("Original changed during conversion: " + source)
        if sha256(self.profile.path.read_bytes()) != self.profile.hash:
            raise ValueError("Client profile changed")
        for relative, digest in self.destinations.items():
            if sha256((self.ready / relative).read_bytes()) != digest:
                raise ValueError("Ready output read-back mismatch: " + relative)
        methods = Counter(r["Method"] for r in self.rows)
        report = {"SourceRoot": str(self.source), "OutputRoot": str(self.output), "ReadyRoot": str(self.ready),
                  "ClientProfileSHA256": self.profile.hash, "Archives": self.archives, "UniqueReadyFiles": len(self.destinations),
                  "Rows": len(self.rows), "Methods": dict(methods), "Issues": len(self.errors),
                  "OriginalsUnchanged": True, "SourceHashes": self.originals,
                  "GameOrEditorRendered": False, "Deployed": False,
                  "Scope": ["Skin, Skeleton, Textures, Skinobject, Animation, character effects and EGP"],
                  "Limitations": ["Native inner BYTECRYPT is preserved; header/roundtrip is not a full effect/layout parse.",
                                  "X data trees and D3DX image metadata were checked without a rendering device.",
                                  "Maps, gameplay logic, quests, item data, EXE and configuration are not exported or changed.",
                                  "Unknown, empty and invalid inputs are not presented as ready assets.",
                                  "PNG exports contain the decoded base-mip pixels/alpha, not DDS mipmaps."],
                  "Files": self.rows, "Unconverted": self.errors}
        write_new(self.output / "report.json", json.dumps(report, ensure_ascii=False, indent=2).encode("utf-8"))
        stream = io.StringIO(newline="")
        fields = list(dict.fromkeys(k for row in self.rows for k in row))
        writer = csv.DictWriter(stream, fieldnames=fields)
        writer.writeheader()
        writer.writerows(self.rows)
        write_new(self.output / "manifest.csv", stream.getvalue().encode("utf-8-sig"))
        write_new(self.output / "unconverted.json", json.dumps(self.errors, ensure_ascii=False, indent=2).encode("utf-8"))
        print(json.dumps({k: report[k] for k in ("ReadyRoot", "UniqueReadyFiles", "Methods", "Issues", "OriginalsUnchanged", "Deployed")}), flush=True)
        return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--mesh-validator", type=Path, required=True)
    parser.add_argument("--texture-validator", type=Path, required=True)
    parser.add_argument("--dll", type=Path, required=True)
    args = parser.parse_args()
    job = Conversion(args.source, args.output, args.mesh_validator, args.texture_validator, args.dll)
    job.meshes()
    job.textures()
    job.containers()
    job.verify_and_report()


if __name__ == "__main__":
    main()
