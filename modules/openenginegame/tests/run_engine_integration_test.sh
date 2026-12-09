#!/usr/bin/env sh
# Build-free integration test: the engine compiles player.cpp on load, or loads
# a cross-compiled library when OEG_PREBUILT_ONLY=1 is set.
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
PROJECT="$ROOT/samples/openenginegame_cpp_demo"

case "$(uname -m)" in
    aarch64 | arm64) HOST_ARCH=arm64 ;;
    x86_64 | amd64) HOST_ARCH=x86_64 ;;
    *) HOST_ARCH=$(uname -m) ;;
esac

ENGINE="${OEG_ENGINE:-$ROOT/bin/godot.linuxbsd.template_debug.$HOST_ARCH}"

if [ ! -x "$ENGINE" ]; then
    echo "Missing $ENGINE. Build the template_debug target first." >&2
    exit 1
fi

# Always start from a clean compile cache so the test also exercises the
# embedded SDK extraction and host compiler invocation.
rm -rf "$PROJECT/.godot" "$PROJECT/.openenginegame"

if [ "${OEG_PREBUILT_ONLY:-0}" = "1" ]; then
    rm -rf "$PROJECT/openenginegame_prebuilt"
    python3 "$ROOT/modules/openenginegame/tools/prepare_prebuilt_scripts.py" \
        --project "$PROJECT" \
        --compiler "${OEG_CXX:-clang++}" \
        --sdk "$ROOT/modules/openenginegame/sdk" \
        --output "$PROJECT/openenginegame_prebuilt"
fi

export OEG_PREBUILT_ONLY="${OEG_PREBUILT_ONLY:-0}"
exec "$ENGINE" --headless --path "$PROJECT"
