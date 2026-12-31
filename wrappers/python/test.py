import importlib.util
import unittest
import math
import platform

import zxingcpp # pyright: ignore[reportMissingImports]

has_numpy = importlib.util.find_spec('numpy') is not None
has_pil = importlib.util.find_spec('PIL') is not None
has_cv2 = importlib.util.find_spec('cv2') is not None

BF = zxingcpp.BarcodeFormat
CT = zxingcpp.ContentType

class TestFormat(unittest.TestCase):

	def test_format(self):
		self.assertEqual(zxingcpp.barcode_format_from_str('qrcode'), BF.QRCode)
		self.assertEqual(str(BF.QRCode), "QR Code")
		self.assertEqual(BF.EAN13.symbology, BF.EANUPC)

	def test_formats(self):
		self.assertEqual(zxingcpp.barcode_formats_from_str('ITF, qrcode'), [BF.ITF, BF.QRCode])
		self.assertEqual(BF.Code128 | BF.EAN13, [BF.Code128, BF.EAN13])
		self.assertEqual(zxingcpp.BarcodeFormats(BF.EAN13), [BF.EAN13])
		self.assertEqual(zxingcpp.BarcodeFormats(BF.EAN13), BF.EAN13)
		self.assertIn(BF.QRCode, zxingcpp.BarcodeFormats(BF.EAN13 | BF.QRCode))
		self.assertIn(BF.QRCode, zxingcpp.barcode_formats_list(BF.AllMatrix))
		self.assertIn(BF.QRCode, zxingcpp.barcode_formats_list((BF.QRCode, BF.Aztec)))
		self.assertIn(BF.QRCode, zxingcpp.barcode_formats_list([BF.QRCode, BF.Aztec]))

	def test_module_scope_aliases(self):
		self.assertIs(zxingcpp.QRCode, zxingcpp.BarcodeFormat.QRCode)
		self.assertIs(zxingcpp.LocalAverage, zxingcpp.Binarizer.LocalAverage)
		self.assertIs(zxingcpp.Text, zxingcpp.ContentType.Text)
		self.assertIs(zxingcpp.HRI, zxingcpp.TextMode.HRI)
		self.assertIs(zxingcpp.Lum, zxingcpp.ImageFormat.Lum)

class TestReadWrite(unittest.TestCase):

	def check_res(self, res, format, text):
		self.assertTrue(res.valid)
		self.assertEqual(res.format, format)
		self.assertEqual(res.text, text)
		self.assertEqual(res.bytes, bytes(text, 'utf-8'))
		self.assertEqual(res.rotation, 0)
		self.assertEqual(res.content_type, CT.Text)

	def test_create_write_read_cycle(self):
		format = BF.QRCode
		text = "I have the best words."
		img = zxingcpp.create_barcode(text, format, ec_level="L", version=2).to_image()

		res = zxingcpp.read_barcode(img, format)
		self.check_res(res, format, text)
		self.assertEqual(res.ec_level, "L")
		self.assertEqual(res.symbology_identifier, "]Q1")
		self.assertEqual(res.extra["Version"], '2')

	def test_none_formats(self):
		img = zxingcpp.create_barcode("test", BF.QRCode).to_image(scale=3)
		self.check_res(zxingcpp.read_barcode(img, formats=None), BF.QRCode, "test")
		res, = zxingcpp.read_barcodes(img, formats=None)
		self.check_res(res, BF.QRCode, "test")
		self.assertIsNone(zxingcpp.read_barcode(img, formats=BF.Code128))
		self.assertEqual(zxingcpp.read_barcodes(img, formats=[BF.Code128]), [])

	def test_create_from_str(self):
		format = BF.Code128
		text = "I have the best words."
		res = zxingcpp.create_barcode(text, format)

		# res = zxingcpp.read_barcode(img)
		self.check_res(res, format, text)
		# self.assertEqual(res.position.top_left.x, 61)

	def test_create_from_bytes(self):
		format = BF.DataMatrix
		text = b"\1\2\3\4"
		res = zxingcpp.create_barcode(text, format)

		self.assertTrue(res.valid)
		self.assertEqual(res.bytes, text)
		self.assertEqual(res.content_type, CT.Binary)

	def test_create_write_read_multi_cycle(self):
		format = BF.QRCode
		text = "I have the best words."
		img = zxingcpp.create_barcode(text, format).to_image(scale=5)

		res = zxingcpp.read_barcodes(img)[0]
		self.check_res(res, format, text)

	def test_read_downscale_options(self):
		text = "SYNTHETIC QR"
		image = zxingcpp.create_barcode(text, BF.QRCode, ec_level="Q", version=1).to_image(scale=8)
		pixels = memoryview(image)
		height, width = pixels.shape
		# This speckled QR code below 500 pixels reads only after a 2x reduction.
		pattern = ("01000", "01110", "10110", "00000", "01100")
		data = bytearray(pixels)
		for y in range(height):
			for x in range(width):
				if pattern[y % 5][x % 5] == "0":
					data[y * width + x] = 255
		crop = memoryview(data).cast("B", (height, width))
		options = {"formats": BF.QRCode, "try_denoise": True}

		self.assertIsNone(zxingcpp.read_barcode(crop, **options))
		self.assertEqual(zxingcpp.read_barcodes(crop, downscale_factor=2, **options), [])
		self.assertEqual(zxingcpp.read_barcodes(crop, downscale_threshold=200, **options), [])

		results = zxingcpp.read_barcodes(crop, downscale_factor=2, downscale_threshold=200, **options)
		self.assertEqual([res.text for res in results], [text])
		result = zxingcpp.read_barcode(crop, downscale_factor=2, downscale_threshold=200, **options)
		self.assertIsNotNone(result)
		self.assertEqual(result.text, text)
		self.assertIsNone(zxingcpp.read_barcode(
			crop, try_downscale=False, downscale_factor=2, downscale_threshold=200, **options
		))

	def test_invalid_downscale_factor(self):
		image = zxingcpp.create_barcode("test", BF.QRCode).to_image()
		for factor in (1, 5, 10):
			with self.subTest(factor=factor):
				with self.assertRaisesRegex(ValueError, "downscale_factor"):
					zxingcpp.read_barcode(image, downscale_factor=factor)

	@unittest.skipIf(not hasattr(zxingcpp, 'write_barcode'), "skipping test for deprecated write_barcode API")
	def test_write_read_cycle(self):
		format = BF.QRCode
		text = "I have the best words."
		img = zxingcpp.write_barcode(format, text, ec_level = 8)

		res = zxingcpp.read_barcode(img)
		self.check_res(res, format, text)
		self.assertEqual(res.symbology_identifier, "]Q1")
		self.assertEqual(res.ec_level, "H")
		# self.assertEqual(res.position.top_left.x, 4)

		res = zxingcpp.read_barcode(img, formats=[format])
		self.check_res(res, format, text)

	@unittest.skipIf(not hasattr(zxingcpp, 'write_barcode'), "skipping test for deprecated write_barcode API")
	def test_write_read_bytes_cycle(self):
		format = BF.QRCode
		text = b"\1\2\3\4"
		img = zxingcpp.write_barcode(format, text)

		res = zxingcpp.read_barcode(img)
		self.assertTrue(res.valid)
		self.assertEqual(res.bytes, text)
		self.assertEqual(res.content_type, CT.Binary)

	@staticmethod
	def zeroes(shape):
		return memoryview(b"0" * math.prod(shape)).cast("B", shape=shape)

	def test_failed_read_buffer(self):
		res = zxingcpp.read_barcode(
			self.zeroes((100, 100)), formats=[BF.EAN8, BF.Aztec], binarizer=zxingcpp.Binarizer.BoolCast
		)

		self.assertEqual(res, None)

	@unittest.skipIf(not has_numpy, "need numpy for read/write tests")
	def test_failed_read_numpy(self):
		import numpy as np # pyright: ignore
		res = zxingcpp.read_barcode(
			np.zeros((100, 100), np.uint8), formats=[BF.EAN8, BF.Aztec], binarizer=zxingcpp.Binarizer.BoolCast
		)

		self.assertEqual(res, None)

	@unittest.skipIf(not has_numpy, "need numpy for read/write tests")
	def test_write_read_cycle_numpy(self):
		import numpy as np # pyright: ignore
		format = BF.QRCode
		text = "I have the best words."
		img = zxingcpp.create_barcode(text, format).to_image()
		npa = np.array(img, copy=False)

		self.assertEqual(npa.ndim, 2)
		self.assertEqual(npa.dtype, np.uint8)
		self.assertEqual(npa.shape, (img.shape[0], img.shape[1]))

		self.check_res(zxingcpp.read_barcode(npa), format, text)
		self.check_res(zxingcpp.read_barcode(npa[4:40,4:40]), format, text)

	@unittest.skipIf(not has_pil, "need PIL for read/write tests")
	def test_write_read_cycle_pil(self):
		from PIL import Image # pyright: ignore
		format = BF.QRCode
		text = "I have the best words."
		img = zxingcpp.create_barcode(text, format).to_image(scale=5)
		img = Image.fromarray(img, "L")

		self.check_res(zxingcpp.read_barcode(img), format, text)
		self.check_res(zxingcpp.read_barcode(img.convert("RGB")), format, text)
		self.check_res(zxingcpp.read_barcode(img.convert("RGBA")), format, text)
		self.check_res(zxingcpp.read_barcode(img.convert("1")), format, text)
		self.check_res(zxingcpp.read_barcode(img.convert("CMYK")), format, text)

	@unittest.skipIf(not has_pil, "need PIL for read/write tests")
	def test_pil_single_pixel_export(self):
		from PIL import Image # pyright: ignore
		from unittest.mock import patch

		img = Image.fromarray(zxingcpp.create_barcode("test", BF.QRCode).to_image(scale=3)).convert("RGB")
		with patch.object(img, "tobytes", wraps=img.tobytes) as export:
			self.check_res(zxingcpp.read_barcode(img), BF.QRCode, "test")
			self.assertEqual(export.call_count, 1)

	@unittest.skipIf(not has_cv2, "need cv2 for read/write tests")
	def test_write_read_cycle_cv2(self):
		import cv2, numpy # pyright: ignore
		format = BF.QRCode
		text = "I have the best words."
		img = zxingcpp.create_barcode(text, format).to_image()
		img = cv2.cvtColor(numpy.array(img), cv2.COLOR_GRAY2BGR )

		self.check_res(zxingcpp.read_barcode(img), format, text)
		self.check_res(zxingcpp.read_barcode(img[4:40,4:40,:]), format, text)

	def test_read_invalid_type(self):
		self.assertRaisesRegex(
			TypeError, "Invalid input: <class 'str'> does not support the buffer protocol.", zxingcpp.read_barcode, "foo"
		)

	def test_read_invalid_numpy_array_channels_buffer(self):
		self.assertRaisesRegex(
			ValueError, "Unsupported number of channels for buffer: 4", zxingcpp.read_barcode,
			self.zeroes((100, 100, 4))
		)

	@unittest.skipIf(not has_numpy, "need numpy for read/write tests")
	def test_read_invalid_numpy_array_channels_numpy(self):
		import numpy as np # pyright: ignore
		self.assertRaisesRegex(
			ValueError, "Unsupported number of channels for buffer: 4", zxingcpp.read_barcode,
			np.zeros((100, 100, 4), np.uint8)
		)

	def test_image_view(self):
		format = BF.QRCode
		text = "ImageView test"
		img = zxingcpp.create_barcode(text, format).to_image()
		view = zxingcpp.ImageView(memoryview(img), img.shape[1], img.shape[0], zxingcpp.ImageFormat.Lum)

		res = zxingcpp.read_barcode(view, format)
		self.check_res(res, format, text)

	def test_image_buffer_protocol(self):
		"""Test that Image objects support the buffer protocol"""
		format = BF.QRCode
		text = "Buffer protocol test"
		img = zxingcpp.create_barcode(text, format).to_image()

		# Test memoryview
		mv = memoryview(img)
		self.assertEqual(mv.ndim, 2)
		self.assertEqual(mv.format, 'B')
		self.assertEqual(mv.readonly, True)
		self.assertEqual(mv.shape, (img.shape[0], img.shape[1]))

		# Test that we can read the barcode back using memoryview
		res = zxingcpp.read_barcode(mv, format)
		self.check_res(res, format, text)


if __name__ == '__main__':
	unittest.main()
