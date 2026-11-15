import importlib.util
import tempfile
import unittest
from pathlib import Path

spec = importlib.util.spec_from_file_location("ginza_mesh", Path(__file__).resolve().parents[1] / "Tools" / "DecodeGinzaMeshes.py")
decoder = importlib.util.module_from_spec(spec)
spec.loader.exec_module(decoder)


class GinzaMeshDecodeTests(unittest.TestCase):
    def test_known_x_headers(self):
        for mode in (b"bin ", b"txt ", b"bzip", b"tzip"):
            self.assertEqual(decoder.x_header(b"xof 0303" + mode + b"0032X"), (b"xof 0303" + mode + b"0032").decode())

    def test_reject_bad_header(self):
        with self.assertRaises(ValueError):
            decoder.x_header(b"not an x file at all")

    def test_incomplete_reference_table(self):
        with tempfile.TemporaryDirectory(prefix="ginza-mesh-test-") as directory:
            root = Path(directory)
            (root / "sample.x").write_bytes(b"xof 0303bin 0032X")
            (root / "sample.mxf").write_bytes(b"xof 0303bin 0032X")
            with self.assertRaisesRegex(ValueError, "256-byte"):
                decoder.recover_cipher([root])

    def test_complete_table_and_full_roundtrip(self):
        with tempfile.TemporaryDirectory(prefix="ginza-mesh-test-") as directory:
            root = Path(directory)
            plain = b"xof 0303bin 0032" + bytes(range(256))
            table = bytes((value + 17) & 255 for value in range(256))
            (root / "sample.x").write_bytes(plain)
            (root / "sample.mxf").write_bytes(plain.translate(table))
            encode, decode, pairs = decoder.recover_cipher([root])
            self.assertEqual(encode, table)
            self.assertEqual(decoder.decode_mesh(plain.translate(table), encode, decode)[0], plain)
            self.assertEqual(len(pairs), 1)

    def test_existing_file_never_overwritten(self):
        with tempfile.TemporaryDirectory(prefix="ginza-mesh-test-") as directory:
            path = Path(directory) / "existing.x"
            path.write_bytes(b"original")
            self.assertEqual(decoder.existing_status(path, b"original"), "existing-identical-kept")
            with self.assertRaisesRegex(ValueError, "refusing to overwrite"):
                decoder.existing_status(path, b"different")
            self.assertEqual(path.read_bytes(), b"original")


if __name__ == "__main__":
    unittest.main()
