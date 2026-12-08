#!/usr/bin/env sh
# Build-free integration test: the engine compiles player.cpp on load.
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
ENGINE="$ROOT/bin/godot.linuxbsd.template_debug.arm64"
PROJECT="$ROOT/samples/openenginegame_cpp_demo"

if [ ! -x "$ENGINE" ]; then
	echo "Missing $ENGINE. Build the template_debug target first." >&2
	exit 1
fi

# Always start from a clean compile cache so the test also exercises the
# embedded SDK extraction and host compiler invocation.
rm -rf "$PROJECT/.godot" "$PROJECT/.openenginegame"

exec "$ENGINE" --headless --path "$PROJECT"
