import json
import os
import struct
import sys
import unittest
import zlib

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

import bono_image

VECTORS_PATH = os.path.join(os.path.dirname(os.path.abspath(__file__)), "vectors.json")

ACTIVITY_KEYS = ["look_around", "follow_ball", "snooze", "cross_eyes", "wander",
                 "resize_eyes", "read_book", "pet", "cook", "clock"]


class BonoImageTest(unittest.TestCase):
    def test_defaults_match_spec(self):
        d = bono_image.DEFAULTS
        self.assertEqual(d["eye_color"], "#7DF9FF")
        self.assertEqual(d["eye_width_percent"], 100)
        self.assertEqual(d["eye_height_percent"], 100)
        self.assertEqual(d["eye_gap_px"], 18)
        self.assertEqual(d["blink_min_s"], 2.5)
        self.assertEqual(d["blink_max_s"], 5.5)
        self.assertIs(d["idle_enabled"], True)
        self.assertEqual(d["idle_delay_min_s"], 20)
        self.assertEqual(d["idle_delay_max_s"], 40)
        self.assertEqual(d["idle_duration_percent"], 100)
        self.assertEqual(d["activities"], {k: True for k in ACTIVITY_KEYS})
        self.assertEqual(d["listening_scale_percent"], 135)
        self.assertEqual(d["speaking_scale_percent"], 62)
        self.assertEqual(d["assistant_text_color"], "#FFFFFF")
        self.assertEqual(bono_image.IMAGE_SIZE, 4096)
        self.assertEqual(bono_image.PARTITION_OFFSET, 0x10000)

    def test_normalize_clamps_out_of_range(self):
        n = bono_image.normalize({"eye_width_percent": 500, "eye_gap_px": 1,
                                  "listening_scale_percent": 50})
        self.assertEqual(n["eye_width_percent"], 150)
        self.assertEqual(n["eye_gap_px"], 6)
        self.assertEqual(n["listening_scale_percent"], 100)

    def test_normalize_swaps_min_max(self):
        n = bono_image.normalize({"blink_min_s": 9, "blink_max_s": 3,
                                  "idle_delay_min_s": 50, "idle_delay_max_s": 10})
        self.assertEqual((n["blink_min_s"], n["blink_max_s"]), (3, 9))
        self.assertEqual((n["idle_delay_min_s"], n["idle_delay_max_s"]), (10, 50))

    def test_normalize_fills_missing_and_drops_unknown(self):
        n = bono_image.normalize({"eye_gap_px": 20, "bogus": 1,
                                  "activities": {"cook": False, "nope": False}})
        self.assertEqual(n["eye_gap_px"], 20)
        self.assertNotIn("bogus", n)
        self.assertNotIn("nope", n["activities"])
        self.assertIs(n["activities"]["cook"], False)
        self.assertIs(n["activities"]["pet"], True)
        self.assertEqual(n["eye_color"], "#7DF9FF")

    def test_normalize_rejects_bad_color_with_default(self):
        self.assertEqual(bono_image.normalize({"eye_color": "red"})["eye_color"], "#7DF9FF")
        self.assertEqual(bono_image.normalize({"assistant_text_color": 5})["assistant_text_color"], "#FFFFFF")

    def test_normalize_invalid_input_yields_defaults(self):
        self.assertEqual(bono_image.normalize(None), bono_image.DEFAULTS)
        self.assertEqual(bono_image.normalize({"idle_enabled": "yes"})["idle_enabled"], True)

    def test_normalize_huge_int_clamps_instead_of_crashing(self):
        n = bono_image.normalize({"eye_width_percent": 10**400, "eye_height_percent": -10**400,
                                  "blink_max_s": 10**400})
        self.assertEqual(n["eye_width_percent"], 150)
        self.assertEqual(n["eye_height_percent"], 50)
        self.assertEqual(n["blink_max_s"], 15.0)

    def test_normalize_bool_is_not_a_number(self):
        n = bono_image.normalize({"eye_gap_px": True, "blink_min_s": False})
        self.assertEqual(n["eye_gap_px"], 18)
        self.assertEqual(n["blink_min_s"], 2.5)

    def test_normalize_nan_and_inf_fall_back_to_default(self):
        n = bono_image.normalize({"eye_gap_px": float("nan"), "eye_width_percent": float("inf"),
                                  "blink_min_s": float("-inf")})
        self.assertEqual(n["eye_gap_px"], 18)
        self.assertEqual(n["eye_width_percent"], 100)
        self.assertEqual(n["blink_min_s"], 2.5)

    def test_normalize_blink_rounds_to_one_decimal(self):
        n = bono_image.normalize({"blink_min_s": 2.34, "blink_max_s": 7.66})
        self.assertEqual((n["blink_min_s"], n["blink_max_s"]), (2.3, 7.7))

    def test_normalize_float_in_integer_field_rounds_half_to_even(self):
        n = bono_image.normalize({"eye_width_percent": 100.5, "eye_height_percent": 101.5,
                                  "idle_delay_min_s": 20.4})
        self.assertEqual(n["eye_width_percent"], 100)
        self.assertEqual(n["eye_height_percent"], 102)
        self.assertEqual(n["idle_delay_min_s"], 20)
        self.assertIsInstance(n["eye_width_percent"], int)

    def test_image_is_4096_bytes_with_header(self):
        image = bono_image.build_image({})
        self.assertEqual(len(image), 4096)
        magic, version, length, crc, reserved = struct.unpack("<4sHHI4s", image[:16])
        self.assertEqual(magic, b"BONO")
        self.assertEqual(version, 1)
        self.assertEqual(reserved, b"\x00" * 4)
        body = image[16:16 + length]
        self.assertEqual(crc, zlib.crc32(body))
        self.assertEqual(json.loads(body), bono_image.normalize({}))
        self.assertEqual(image[16 + length:], b"\xff" * (4096 - 16 - length))

    def test_image_too_large_raises(self):
        original = bono_image.normalize
        bono_image.normalize = lambda c: {"pad": "x" * 5000}
        try:
            with self.assertRaises(ValueError):
                bono_image.build_image({})
        finally:
            bono_image.normalize = original

    def test_vectors_match(self):
        with open(VECTORS_PATH) as f:
            vectors = json.load(f)
        self.assertGreaterEqual(len(vectors), 3)
        for v in vectors:
            with self.subTest(v["name"]):
                self.assertEqual(bono_image.normalize(v["input"]), v["normalized"])
                self.assertEqual(bono_image.build_image(v["input"])[:64].hex(), v["image_hex_prefix"])

    def test_color_with_trailing_newline_falls_back_to_default(self):
        result = bono_image.normalize({"eye_color": "#ff0000\n"})
        self.assertEqual(result["eye_color"], "#7DF9FF")


if __name__ == "__main__":
    unittest.main()
