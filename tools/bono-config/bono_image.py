import copy
import json
import math
import re
import struct
import zlib

IMAGE_SIZE = 4096
PARTITION_OFFSET = 0x10000
FORMAT_VERSION = 1
MAGIC = b"BONO"
HEADER_SIZE = 16
MAX_JSON_BYTES = IMAGE_SIZE - HEADER_SIZE

ACTIVITY_KEYS = ("look_around", "follow_ball", "snooze", "cross_eyes", "wander",
                 "resize_eyes", "read_book", "pet", "cook")

DEFAULTS = {
    "eye_color": "#7DF9FF",
    "eye_width_percent": 100,
    "eye_height_percent": 100,
    "eye_gap_px": 18,
    "blink_min_s": 2.5,
    "blink_max_s": 5.5,
    "idle_enabled": True,
    "idle_delay_min_s": 20,
    "idle_delay_max_s": 40,
    "idle_duration_percent": 100,
    "activities": {key: True for key in ACTIVITY_KEYS},
    "listening_scale_percent": 135,
    "speaking_scale_percent": 62,
    "assistant_text_color": "#FFFFFF",
}

# key -> (min, max, decimals); decimals 0 means the value is stored as int
NUMERIC_RANGES = {
    "eye_width_percent": (50, 150, 0),
    "eye_height_percent": (50, 150, 0),
    "eye_gap_px": (6, 30, 0),
    "blink_min_s": (1, 15, 1),
    "blink_max_s": (1, 15, 1),
    "idle_delay_min_s": (5, 600, 0),
    "idle_delay_max_s": (5, 600, 0),
    "idle_duration_percent": (25, 400, 0),
    "listening_scale_percent": (100, 180, 0),
    "speaking_scale_percent": (40, 100, 0),
}

COLOR_KEYS = ("eye_color", "assistant_text_color")
MIN_MAX_PAIRS = (("blink_min_s", "blink_max_s"), ("idle_delay_min_s", "idle_delay_max_s"))

_COLOR_PATTERN = re.compile(r"^#[0-9A-Fa-f]{6}$")


def _normalize_color(value, default):
    if isinstance(value, str) and _COLOR_PATTERN.match(value):
        return value.upper()
    return default


def _normalize_number(value, default, low, high, decimals):
    if isinstance(value, bool) or not isinstance(value, (int, float)) or not math.isfinite(value):
        return default
    clamped = min(max(value, low), high)
    if decimals == 0:
        return int(round(clamped))
    return round(float(clamped), decimals)


def _normalize_activities(value):
    source = value if isinstance(value, dict) else {}
    return {key: source[key] if isinstance(source.get(key), bool) else True
            for key in ACTIVITY_KEYS}


def normalize(config):
    source = config if isinstance(config, dict) else {}
    result = copy.deepcopy(DEFAULTS)
    for key in COLOR_KEYS:
        result[key] = _normalize_color(source.get(key), DEFAULTS[key])
    for key, (low, high, decimals) in NUMERIC_RANGES.items():
        result[key] = _normalize_number(source.get(key), DEFAULTS[key], low, high, decimals)
    if isinstance(source.get("idle_enabled"), bool):
        result["idle_enabled"] = source["idle_enabled"]
    result["activities"] = _normalize_activities(source.get("activities"))
    for min_key, max_key in MIN_MAX_PAIRS:
        if result[min_key] > result[max_key]:
            result[min_key], result[max_key] = result[max_key], result[min_key]
    return result


def build_image(config):
    payload = json.dumps(normalize(config), separators=(",", ":"),
                        sort_keys=True, ensure_ascii=True).encode("ascii")
    if len(payload) > MAX_JSON_BYTES:
        raise ValueError(f"config JSON is {len(payload)} bytes, max {MAX_JSON_BYTES}")
    header = struct.pack("<4sHHI4s", MAGIC, FORMAT_VERSION, len(payload),
                         zlib.crc32(payload), b"\x00" * 4)
    return (header + payload).ljust(IMAGE_SIZE, b"\xff")
