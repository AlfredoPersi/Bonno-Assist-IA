#!/bin/sh
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
REPO_ROOT="$(cd "$HERE/../../../.." && pwd)"
CJSON_C="${CJSON_SOURCE:-$REPO_ROOT/managed_components/espressif__cjson/cJSON/cJSON.c}"
if [ ! -f "$CJSON_C" ]; then
    CJSON_C="${IDF_PATH:-}/components/json/cJSON/cJSON.c"
fi
if [ ! -f "$CJSON_C" ]; then
    echo "cJSON.c not found; set CJSON_SOURCE" >&2
    exit 2
fi
CJSON_DIR="$(dirname "$CJSON_C")"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
cc -std=c99 -c "$CJSON_C" -o "$BUILD/cJSON.o" -w
c++ -std=c++17 -Wall -Wextra -I"$CJSON_DIR" -I"$HERE/.." \
    "$HERE/../bono_config_parser.cc" "$HERE/test_bono_config_parser.cc" "$BUILD/cJSON.o" \
    -lm -o "$BUILD/test_bono_config_parser"
"$BUILD/test_bono_config_parser"

c++ -std=c++17 -Wall -Wextra -I"$CJSON_DIR" -I"$HERE/.." \
    "$HERE/../bono_clock.cc" "$HERE/../bono_reminders.cc" "$HERE/../bono_habits.cc" \
    "$HERE/../bono_weather.cc" "$HERE/../bono_wiz_light.cc" "$HERE/test_bono_features.cc" "$BUILD/cJSON.o" \
    -lm -o "$BUILD/test_bono_features"
"$BUILD/test_bono_features"
