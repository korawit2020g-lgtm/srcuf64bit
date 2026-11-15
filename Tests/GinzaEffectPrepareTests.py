import importlib.util
import struct
import tempfile
import unittest
from pathlib import Path

spec = importlib.util.spec_from_file_location("ginza_effects", Path(__file__).resolve().parents[1] / "Tools" / "PrepareDeployGinzaEffects.py")
decoder = importlib.util.module_from_spec(spec)
spec.loader.exec_module(decoder)


def plain_group():
    header = b"EFF_PROPGROUP" + bytes(128 - len(b"EFF_PROPGROUP")) + struct.pack("<II", 2, 0x106)
    body = struct.pack("<I9fI", 0x11011000, 0, 0, 0, -1, -2, -3, 1, 2, 3, 1)
    body += struct.pack("<III", 4, 0x105, 256) + bytes(range(256))
    return header + body


class GinzaEffectPrepareTests(unittest.TestCase):
    def test_plain_effect_group_header_and_root(self):
        self.assertEqual(decoder.validate_group(plain_group()), 0x106)

    def test_unsupported_version_not_guessed(self):
        data = plain_group()
        data = data[:132] + struct.pack("<I", 0x107) + data[136:]
        with self.assertRaisesRegex(ValueError, "Unsupported"):
            decoder.validate_group(data)

    def test_event_full_pair_roundtrip(self):
        native, inverse = decoder.table_from_header(Path(__file__).resolve().parents[1] / "Lib_Engine" / "Common" / "ByteCryptDefVer1.h")
        plain = plain_group()
        current = plain[:132] + struct.pack("<I", 0x200) + plain[136:].translate(native)
        source_table = bytes((value * 7 + 13) & 255 for value in range(256))
        encoded = plain[:132] + struct.pack("<I", 0x200) + plain[136:].translate(source_table)
        result, mappings = decoder.decode_event(encoded, current, inverse)
        self.assertEqual(result, plain)
        self.assertEqual(mappings, 256)

    def test_inconsistent_reference_rejected(self):
        native, inverse = decoder.table_from_header(Path(__file__).resolve().parents[1] / "Lib_Engine" / "Common" / "ByteCryptDefVer1.h")
        plain = plain_group()
        current = plain[:132] + struct.pack("<I", 0x200) + plain[136:].translate(native)
        corrupt = current[:150] + bytes([current[150] ^ 1]) + current[151:]
        with self.assertRaisesRegex(ValueError, "conflicts"):
            decoder.decode_event(corrupt, current, inverse)

    def test_differing_destination_requires_backup(self):
        with tempfile.TemporaryDirectory(prefix="ginza-effect-test-") as directory:
            path = Path(directory) / "sample.egp"
            self.assertEqual(decoder.existing_action(path, b"new"), ("create", ""))
            path.write_bytes(b"old")
            self.assertEqual(decoder.existing_action(path, b"new")[0], "replace-with-backup")
            self.assertEqual(path.read_bytes(), b"old")


if __name__ == "__main__":
    unittest.main()
