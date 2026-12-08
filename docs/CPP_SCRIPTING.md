# OpenEngineGame native C++ scripting

OpenEngineGame adds a native C++ script resource type to Godot Engine. A `.cpp`
file can be attached to a `Node` in the same way as a `.gd` file. The script is
compiled into a shared library and loaded through a stable C ABI, so user scripts
do not link against engine internals.

## Components

| Component | File |
|---|---|
| ABI and host function table | `modules/openenginegame/sdk/openenginegame_abi.h` |
| User-facing SDK and macros | `modules/openenginegame/sdk/openenginegame_sdk.hpp` |
| Language registration | `modules/openenginegame/cpp_script_language.cpp` |
| Script resource | `modules/openenginegame/cpp_script.cpp` |
| Script instance | `modules/openenginegame/cpp_script_instance.cpp` |
| Host bridge | `modules/openenginegame/cpp_script_host.cpp` |
| Compiler and cache | `modules/openenginegame/cpp_script_compiler.cpp` |
| `.cpp` loader/saver | `modules/openenginegame/cpp_script_resource_format.cpp` |
| Editor integration | `modules/openenginegame/editor/cpp_script_editor_plugin.cpp` |

A script library exports exactly three symbols:

```text
openenginegame_script_info
openenginegame_script_create
openenginegame_script_destroy
```

The engine discovers a toolchain from `OEG_CXX` or `PATH` (`clang++`, `g++`,
then `c++`), writes the embedded SDK headers to `res://.openenginegame/sdk`,
compiles to `res://.openenginegame/cache/<name>_<hash>.so`, and loads the result
with `OS::open_dynamic_library()`.

## Writing a script

```cpp
#include <openenginegame_sdk.hpp>

using oeg::Node3D;
using oeg::Vector3;

class Player : public Node3D {
	GDCLASS(Player, Node3D)

	int bumps = 0;
	double height = 0.0;

public:
	double get_height() const { return height; }
	void set_height(double p_height) { height = p_height; }

	void _ready() override {
		oeg::log_info("Player ready");
		set_position(Vector3{ 0.0, 1.0, 0.0 });
	}

	void _process(double delta) override {
		height += delta;
		const Vector3 pos = get_position();
		set_position(Vector3{ pos.x, height + 1.0, pos.z });
	}

	void bump() {
		bumps++;
		emit_signal("bumped", bumps);
	}
};

OPENENGINEGAME_SCRIPT(Player, OEG_EXPORT_METHOD(Player, bump))
OEG_REGISTER_PROPERTY(Player, height, OEG_VALUE_DOUBLE, get_height, set_height);
OEG_REGISTER_SIGNAL_N(Player, bumped, 1);
```

The script resource remembers the compiled library and metadata. Exported
methods, properties, and signals are visible to GDScript, the inspector, and
other `ScriptInstance` consumers.

## Verified integration test

The demo project is in `samples/openenginegame_cpp_demo`. It attaches
`scripts/player.cpp` to a `Node3D` child and runs a GDScript harness.

Build a template binary with the module enabled:

```sh
cd /home/kali/Godot-Next
PYTHONPATH=modules/openenginegame/tools \
  scons platform=linuxbsd target=template_debug accesskit=no \
  disable_path_overrides=no \
  cpp_compiler_launcher=ccache c_compiler_launcher=ccache -j4
```

Run the test:

```sh
./bin/godot.linuxbsd.template_debug.arm64 --headless \
  --path samples/openenginegame_cpp_demo
```

Verified result on 2026-12-07 (aarch64 Linux, Godot `4.8.rc.custom_build.83b4640d3`):

```text
[OpenEngineGame] Player C++ script ready
OEG_TEST native_to_gdscript=7
OEG_TEST PASS: C++ called a GDScript method on its parent
OEG_TEST PASS: native script resource is attached
OEG_TEST script_path=res://scripts/player.cpp
OEG_TEST script_class=CppScript
OEG_TEST PASS: script path is player.cpp
OEG_TEST PASS: script compiled and can be instantiated
OEG_TEST PASS: exported C++ method is visible to GDScript
OEG_TEST PASS: virtual _process is visible
OEG_TEST PASS: registered C++ property appears in property list
OEG_TEST height=2.5
OEG_TEST PASS: C++ property get/set round-trips through GDScript
OEG_TEST bumped count=1
OEG_TEST PASS: C++ emit_signal reached GDScript connection
OEG_TEST PASS: C++ signal argument is 1
OEG_TEST position_initial=(0.0, 1.0, 0.0)
OEG_TEST position_later=(0.0, 3.657517, 0.0)
OEG_TEST PASS: C++ _process updated node position
OEG_TEST_RESULT: OK
GODOT_EXIT=0
```

This verifies real node attachment, actual host compilation, script
instantiation, GDScript-to-C++ calls, C++-to-GDScript calls, property
round-trips, signal emission, and `_process` execution on a live `Node3D`.

Compilation failures are surfaced with the compiler's stderr and the script
resource stays inspectable. A deliberately broken `player.cpp` produced the
expected clang diagnostics and `OEG_TEST_RESULT: FAILED` with exit code 1.

## Current limitations

- Scripts compile on the host at project load/save time. Windows uses the same
  compiler discovery path only for `clang++`/`g++`; a dedicated MSVC path is not
  implemented.
- Each reload keeps the previous shared library loaded while existing instances
  may still reference its callbacks. This intentionally trades a small amount of
  address space for safety.
- `OEG_EXPORT_METHOD` currently adapts zero-argument `void` methods. Richer
  exported signatures need additional adapters.
- Android cannot compile native scripts on-device. Android editor/export builds
  need a desktop or CI cross-compilation step.
- C# interop was not tested because this build does not include Mono/.NET.
- The `.cpp` language uses a generic editor language stub; syntax highlighting
  and a dedicated compiler dock are not part of the verified baseline.
