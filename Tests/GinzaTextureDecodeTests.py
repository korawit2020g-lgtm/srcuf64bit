import importlib.util
import io
import struct
import tempfile
import unittest
from pathlib import Path
from PIL import Image

spec = importlib.util.spec_from_file_location("decode_ginza", Path(__file__).resolve().parents[1] / "Tools" / "DecodeGinzaTextures.py")
decoder = importlib.util.module_from_spec(spec)
spec.loader.exec_module(decoder)


class GinzaTextureDecodeTests(unittest.TestCase):
    def test_known_cipher_bytes(self):
        self.assertEqual(bytes.fromhex("F0F0E3D408B4B4B4").translate(decoder.DECODE_TABLE), b"DDS \x7c\x00\x00\x00")

    def test_roundtrip_all_byte_values(self):
        raw = bytes(range(256))
        self.assertEqual(raw.translate(decoder.ENCODE_TABLE).translate(decoder.DECODE_TABLE), raw)
        self.assertEqual(len(set(decoder.ENCODE_TABLE)), 256)

    def test_native_png_mtf_becomes_lossless_legacy_rgba_dds(self):
        image = Image.new("RGBA", (8, 8))
        image.putdata([(index * 3, index * 2, index, index * 4) for index in range(64)])
        stream = io.BytesIO()
        image.save(stream, format="PNG", compress_level=0)
        payload = stream.getvalue()
        mtf = struct.pack("<III", 0x102, len(payload), 0) + payload.translate(decoder.ENCODE_TABLE)
        dds, method = decoder.decode_texture(mtf, ".mtf")
        self.assertIn("native-PNG-to-lossless-RGBA-DDS", method)
        self.assertEqual(decoder.load_pixels(dds).tobytes(), image.tobytes())
        self.assertEqual(struct.unpack_from("<I", dds, 84)[0], 0)
        self.assertEqual(struct.unpack_from("<I", dds, 88)[0], 32)

    def test_decoded_dds_payload_is_unchanged(self):
        image = Image.new("RGBA", (2, 2), (12, 34, 56, 78))
        stream = io.BytesIO()
        image.save(stream, format="DDS")
        payload = stream.getvalue()
        mtf = struct.pack("<III", 0x102, len(payload), 0) + payload.translate(decoder.ENCODE_TABLE)
        dds, method = decoder.decode_texture(mtf, ".mtf")
        self.assertEqual(dds, payload)
        self.assertNotIn("native-PNG", method)

    def test_native_jpeg_mtf_preserves_decoded_pixels(self):
        image = Image.new("RGB", (16, 16), (123, 45, 67))
        stream = io.BytesIO()
        image.save(stream, format="JPEG")
        payload = stream.getvalue()
        with Image.open(io.BytesIO(payload)) as jpeg:
            expected = jpeg.convert("RGBA").tobytes()
        mtf = struct.pack("<III", 0x102, len(payload), 0) + payload.translate(decoder.ENCODE_TABLE)
        dds, method = decoder.decode_texture(mtf, ".mtf")
        self.assertIn("native-JPEG", method)
        self.assertEqual(decoder.load_pixels(dds).tobytes(), expected)

    def test_reject_invalid_payload_length(self):
        wrapper = struct.pack("<III", 0x102, 500, 0) + b"\x00" * 128
        with self.assertRaisesRegex(ValueError, "size mismatch"):
            decoder.decode_texture(wrapper, ".mtf")

    def test_reject_unknown_version(self):
        wrapper = struct.pack("<III", 0x103, 128, 0) + b"\x00" * 128
        with self.assertRaisesRegex(ValueError, "Unsupported MTF version"):
            decoder.decode_texture(wrapper, ".mtf")

    def test_reject_invalid_dds(self):
        with self.assertRaisesRegex(ValueError, "DDS signature"):
            decoder.decode_texture(b"\x00" * 128, ".dds")

    def test_do_not_overwrite_input_or_existing_directory(self):
        with tempfile.TemporaryDirectory(prefix="ginza-texture-test-") as folder:
            root = Path(folder).resolve()
            with self.assertRaisesRegex(ValueError, "already exists"):
                decoder.ensure_separate_output(root, root)
            with self.assertRaisesRegex(ValueError, "separate"):
                decoder.ensure_separate_output(root, root / "output")


if __name__ == "__main__":
    unittest.main()
