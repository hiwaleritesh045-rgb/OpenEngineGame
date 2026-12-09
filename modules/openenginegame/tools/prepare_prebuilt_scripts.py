#!/usr/bin/env python3
"""Cross-compile OpenEngineGame C++ scripts for platforms without a runtime compiler.

The engine looks for prebuilt libraries under ``res://openenginegame_prebuilt/``
using a name derived from the script contents and the embedded SDK headers.
This tool reproduces that name and compiles every ``.cpp`` file in a project
with the given (cross-)compiler.
"""

import argparse
import hashlib
import os
import re
import shutil
import subprocess
import sys

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
DEFAULT_SDK_DIR = os.path.normpath(os.path.join(SCRIPT_DIR, "..", "sdk"))
SKIP_DIRS = {".godot", ".openenginegame", "openenginegame_prebuilt", ".git"}


def sanitize_name(name: str) -> str:
    sanitized = re.sub(r"[^A-Za-z0-9_-]", "_", name)
    return sanitized or "script"


def read_bytes(path: str) -> bytes:
    with open(path, "rb") as handle:
        return handle.read()


def sdk_fingerprint(sdk_dir: str) -> str:
    abi = read_bytes(os.path.join(sdk_dir, "openenginegame_abi.h"))
    sdk = read_bytes(os.path.join(sdk_dir, "openenginegame_sdk.hpp"))
    return hashlib.md5(abi).hexdigest() + hashlib.md5(sdk).hexdigest()


def script_hash(source_code: bytes, sdk_fp: str) -> str:
    # Mirrors String::md5_text() over (source + sdk fingerprint), which is
    # always ASCII hex, appended to the UTF-8 source bytes.
    return hashlib.md5(source_code + sdk_fp.encode("ascii")).hexdigest()


def find_scripts(project_dir: str, output_dir: str) -> list[str]:
    scripts = []
    for root, dirs, files in os.walk(project_dir):
        dirs[:] = sorted(d for d in dirs if d not in SKIP_DIRS and not d.startswith("."))
        if os.path.abspath(root) == os.path.abspath(output_dir):
            continue
        for name in sorted(files):
            if name.endswith(".cpp"):
                scripts.append(os.path.join(root, name))
    return scripts


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--project", required=True, help="Godot project directory.")
    parser.add_argument("--compiler", required=True, help="C++ compiler to invoke.")
    parser.add_argument("--sdk", default=DEFAULT_SDK_DIR, help="OpenEngineGame SDK header directory.")
    parser.add_argument("--output", help="Output directory (default: <project>/openenginegame_prebuilt).")
    parser.add_argument("--compiler-arg", action="append", default=[], help="Extra compiler argument (repeatable).")
    parser.add_argument("--verbose", action="store_true")
    args = parser.parse_args()

    compiler = shutil.which(args.compiler) or args.compiler
    if not os.path.isfile(compiler):
        print(f"Compiler not found: {args.compiler}", file=sys.stderr)
        return 1

    if not os.path.isfile(os.path.join(args.sdk, "openenginegame_abi.h")):
        print(f"SDK headers not found in {args.sdk}", file=sys.stderr)
        return 1

    project_dir = os.path.abspath(args.project)
    output_dir = os.path.abspath(args.output or os.path.join(project_dir, "openenginegame_prebuilt"))
    os.makedirs(output_dir, exist_ok=True)

    fingerprint = sdk_fingerprint(args.sdk)
    scripts = find_scripts(project_dir, output_dir)
    if not scripts:
        print("No .cpp scripts found in the project.", file=sys.stderr)
        return 1

    manifest = []
    for source_path in scripts:
        source_bytes = read_bytes(source_path)
        base_name = sanitize_name(os.path.splitext(os.path.basename(source_path))[0])
        library_name = f"{base_name}_{script_hash(source_bytes, fingerprint)[:16]}.so"
        library_path = os.path.join(output_dir, library_name)

        command = [
            compiler,
            "-std=c++17",
            "-shared",
            "-fPIC",
            "-fvisibility=hidden",
            "-O2",
            "-Wno-unused-parameter",
            # Android 15+ devices may use 16 KB memory pages; align the ELF
            # segments accordingly so the library can be dlopen()ed there.
            "-Wl,-z,max-page-size=16384",
            "-I",
            args.sdk,
            *args.compiler_arg,
            "-o",
            library_path,
            source_path,
        ]
        if args.verbose:
            print("+", " ".join(command))
        result = subprocess.run(command, text=True, capture_output=True)
        if result.returncode != 0:
            sys.stderr.write(result.stdout)
            sys.stderr.write(result.stderr)
            print(f"C++ cross-compilation failed for {source_path}", file=sys.stderr)
            return result.returncode
        with open(library_path, "rb") as handle:
            if handle.read(4) != b"\x7fELF":
                print(f"Compiler produced a non-ELF output for {source_path}", file=sys.stderr)
                return 1

        relative_source = os.path.relpath(source_path, project_dir)
        digest = hashlib.sha256(read_bytes(library_path)).hexdigest()
        manifest.append(f"{library_name}\t{relative_source}\t{digest}")
        print(f"{library_name} <- {relative_source}")

    manifest_path = os.path.join(output_dir, "manifest.txt")
    with open(manifest_path, "w", encoding="utf-8") as handle:
        handle.write("\n".join(manifest) + "\n")
    print(f"Wrote {len(manifest)} prebuilt script libraries to {output_dir}")
    return 0


if __name__ == "__main__":
    sys.exit(main())