"""Focused independent invariants for CUSTOM asset decoding and ZIP safety."""
import io
import struct
import sys
import unittest
import zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Tools"))
from DecodeRanCustomAssets import (outer_transform, stream_transform, positional_transform,
                                   safe_member, check_archive, typed_header, decode_wrapper, classify_texture)


class FakeProfile:
    def read_va(self, address, count):
        return bytes(range(count))


class CustomTests(unittest.TestCase):
    def test_outer_known_header(self):
        plain = b"default\0" + bytes(124)
        cipher = outer_transform(plain, True)
        self.assertEqual(cipher[:16].hex(), "eb9cb6a9a4ce09057a9bc53950207677")
        self.assertEqual(outer_transform(cipher), plain)

    def test_outer_all_bytes(self):
        for size in (0, 1, 2, 255, 256, 259, 4096):
            plain = bytes((i * 17 + 39) & 255 for i in range(size))
            self.assertEqual(outer_transform(outer_transform(plain, True)), plain)

    def test_stream_all_tail_lengths(self):
        key = bytes(range(16))
        for size in range(1, 80):
            plain = bytes((i * 137 + 7) & 255 for i in range(size))
            cipher, digest = stream_transform(plain, key, 0xDEADBEEF, True)
            result, computed = stream_transform(cipher, key, 0xDEADBEEF)
            self.assertEqual(result, plain)
            self.assertEqual(digest, computed)

    def test_position_roundtrip(self):
        plain = bytes(range(256)) * 3
        table = bytes(reversed(range(256)))
        self.assertEqual(positional_transform(positional_transform(plain, table, True), table), plain)

    def test_bad_checksum(self):
        payload = b"xof 0303bin 0032" * 5
        cipher, digest = stream_transform(payload, bytes(range(16)), 123, True)
        wrapper = struct.pack("<6I", 0x202, len(payload), 0, 123, digest, 0) + cipher
        self.assertEqual(decode_wrapper(wrapper, "mesh", FakeProfile())[0], payload)
        damaged = wrapper[:16] + struct.pack("<I", digest ^ 1) + wrapper[20:]
        with self.assertRaisesRegex(ValueError, "checksum"):
            decode_wrapper(damaged, "mesh", FakeProfile())

    def test_wrapper_size_and_version(self):
        for raw in (b"", struct.pack("<3I", 0x999, 1, 0) + b"X", struct.pack("<3I", 0x201, 8, 0) + b"X"):
            with self.assertRaises(ValueError):
                decode_wrapper(raw, "mesh", FakeProfile())

    def test_safe_zip_paths(self):
        self.assertEqual(str(safe_member("sub/file.cps")), str(Path("sub/file.cps")))
        for name in ("../a", "a/../b", "C:/file", "/file", "\\server\\file", "CON.cps", "a./b", "file\0.cps", "a?.cps"):
            with self.assertRaises(ValueError, msg=name):
                safe_member(name)

    def test_case_collision_archive(self):
        buf = io.BytesIO()
        with zipfile.ZipFile(buf, "w") as z:
            z.writestr("File.cps", b"a")
            z.writestr("file.cps", b"b")
        with zipfile.ZipFile(io.BytesIO(buf.getvalue())) as z:
            with self.assertRaises(ValueError):
                check_archive(z)

    def test_native_tags(self):
        for tag in (b"default\0", b"AnimContainer\0", b"SANIMCONINFO\0", b"EFF_PROPGROUP\0"):
            self.assertTrue(typed_header(tag + bytes(136 - len(tag))))
        self.assertFalse(typed_header(b"default\0"))

    def test_dds_dxt2_supported_metadata(self):
        data = bytearray(144)
        data[:4] = b"DDS "
        struct.pack_into("<I", data, 4, 124)
        struct.pack_into("<II", data, 12, 4, 4)
        struct.pack_into("<I", data, 76, 32)
        data[84:88] = b"DXT2"
        self.assertEqual(classify_texture(bytes(data)), ("DDS", (4, 4)))


if __name__ == "__main__":
    unittest.main()
