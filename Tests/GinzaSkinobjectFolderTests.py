import importlib.util
import tempfile
import unittest
from pathlib import Path

spec = importlib.util.spec_from_file_location("skinobject_folder", Path(__file__).resolve().parents[1] /
                                             "Tools" / "DecodeGinzaSkinobjectFolder.py")
decoder = importlib.util.module_from_spec(spec)
spec.loader.exec_module(decoder)


class SkinobjectFolderTests(unittest.TestCase):
    def test_all_cipher_bytes_roundtrip(self):
        data = bytes(range(256))
        self.assertEqual(data.translate(decoder.ENCODE_TABLE).translate(decoder.DECODE_TABLE), data)

    def test_only_outer_cipher_removed_inner_payload_unchanged(self):
        native = b"default\0" + bytes(120) + bytes(8) + bytes(range(256))
        encrypted = native.translate(decoder.ENCODE_TABLE)
        decoded, method = decoder.decode_asset(encrypted)
        self.assertEqual(decoded, native)
        self.assertIn("roundtrip-ok", method)

    def test_already_native_kept(self):
        native = b"default\0" + bytes(120) + bytes(8)
        self.assertEqual(decoder.decode_asset(native), (native, "already-native"))

    def test_bad_header_rejected(self):
        with self.assertRaises(ValueError):
            decoder.decode_asset(bytes(200))

    def test_genitem_preserves_native_rijndael_container(self):
        native = bytes((4, 0, 0, 0)) + bytes(range(80))
        decoded, method = decoder.decode_asset(native.translate(decoder.ENCODE_TABLE), ".genitem")
        self.assertEqual(decoded, native)
        self.assertIn("Rijndael", method)

    def test_diagnostic_text_decoded_separately(self):
        native = b"DxSkinPiece::LoadPiece error\r\n"
        decoded, method = decoder.decode_asset(native.translate(decoder.ENCODE_TABLE), ".txt")
        self.assertEqual(decoded, native)
        self.assertIn("diagnostic-text", method)

    def test_existing_output_refused(self):
        with tempfile.TemporaryDirectory(prefix="ginza-skinobject-folder-") as folder:
            root = Path(folder)
            with self.assertRaises(ValueError):
                decoder.convert_folder(root, root)


if __name__ == "__main__":
    unittest.main()
