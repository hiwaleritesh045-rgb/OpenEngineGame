# OpenEngineGame

OpenEngineGame is a source fork of [Godot Engine](https://godotengine.org) that
adds first-class native C++ scripting, native compiler tooling, AI-assisted
editing, and Android editor/export support.

- **Project name:** OpenEngineGame
- **Engine base:** Godot Engine `4.8.0-rc` (`83b4640d39f92f31af215bef3cf850d5cbf4a364`)
- **Source directory:** `/home/kali/Godot-Next` (temporary; the directory name is
  not part of the product identity)
- **License:** MIT, inherited from Godot Engine. See [LICENSE.txt](LICENSE.txt)
  and [COPYRIGHT.txt](COPYRIGHT.txt). All official Godot copyright notices are
  preserved.
- **Status:** experimental development fork. Not affiliated with or endorsed by
  the Godot Foundation.

## Branding policy

OpenEngineGame is the name of this project, its documentation, its native
scripting module, its editor APK label, and its build artifacts.

Godot Engine remains the identity of the upstream engine. The engine version,
internal module names, configuration directories, and upstream copyright
notices are intentionally not renamed. The official `README.md` is preserved
unchanged; this file is the OpenEngineGame project README.

## Current verified status

| Component | Status |
|---|---|
| Standalone C++ SDK ABI library | Verified; ABI harness passes |
| Native engine module (`CppScriptLanguage`, `CppScript`, `CppScriptInstance`) | Built and verified in a template binary |
| Baseline Godot engine binary | Verified: `bin/godot.linuxbsd.template_debug.arm64` |
| Attaching `.cpp` to a Godot `Node` | Verified on a live `Node3D` |
| GDScript interoperability | Verified in both directions, plus properties and signals |
| Editor plugin registration | Implemented; editor build in progress |
| Android editor APK | Not yet built; see [docs/ANDROID.md](docs/ANDROID.md) |

See [docs/CPP_SCRIPTING.md](docs/CPP_SCRIPTING.md) for the verified test output
and exact commands. The standalone SDK test alone would not prove engine
integration; the runtime test above attaches and executes a real C++ script on
a scene node.

## Building the baseline engine

```sh
cd /home/kali/Godot-Next
scons platform=linuxbsd target=template_debug accesskit=no \
  cpp_compiler_launcher=ccache c_compiler_launcher=ccache -j4
```

The verified binary is expected at
`bin/godot.linuxbsd.template_debug.arm64`. Do not treat the build as successful
until that file exists and runs.

## Native script SDK

The SDK lives in `modules/openenginegame/sdk`:

- `openenginegame_abi.h` — stable C ABI (`OEG_*` types and `openenginegame_script_*`
  entry points).
- `openenginegame_sdk.hpp` — C++ helper classes and the
  `OPENENGINEGAME_SCRIPT` macro.

Standalone verification:

```sh
clang++ -std=c++17 -shared -fPIC -fvisibility=hidden \
  -I modules/openenginegame/sdk \
  -o /tmp/oeg-sdk-test/libplayer.so \
  samples/openenginegame_cpp_demo/scripts/player.cpp

clang++ -std=c++17 -O2 -I modules/openenginegame/sdk \
  -o /tmp/oeg-sdk-test/sdk_abi_test \
  modules/openenginegame/tests/sdk_abi_test.cpp -ldl

/tmp/oeg-sdk-test/sdk_abi_test /tmp/oeg-sdk-test/libplayer.so
```

A passing run prints `SDK ABI test passed`. This does not test Godot engine
integration.

## Repository policy

- Do not change the official Godot Git remote.
- Do not push unfinished work without the project owner's approval.
- Do not remove upstream copyright notices.
- Do not rename official Godot internal modules.
