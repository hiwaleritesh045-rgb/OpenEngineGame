# OpenEngineGame branding and release naming

## Identity split

- **Product/project name:** `OpenEngineGame`
- **Native module:** `modules/openenginegame`
- **SDK namespace:** `oeg`
- **ABI prefix:** `OEG_`
- **Script entry points:** `openenginegame_script_info`,
  `openenginegame_script_create`, `openenginegame_script_destroy`
- **Script macro:** `OPENENGINEGAME_SCRIPT`
- **Engine identity:** `Godot Engine` (upstream identity, version, copyright, and
  internal module names are preserved)

This split prevents the fork from breaking Godot's configuration paths, version
checks, GDExtension compatibility, and upstream copyright attribution.

## Android

The Android editor application label is `OpenEngineGame` in
`platform/android/java/app/src/main/AndroidManifest.xml`. Exported games use the
project's own `application/config/name`, so game labels are not forced to
`OpenEngineGame`.

The editor APK artifact name will be:

```text
OpenEngineGame-Android-Editor-arm64
```

Export template artifacts will use:

```text
OpenEngineGame-Android-Template-<target>-<arch>
```

No OpenEngineGame-specific GitHub Actions workflow exists yet. The upstream Godot
workflows are preserved unchanged and must not be presented as OpenEngineGame
artifacts.

## Upstream files preserved

- `README.md` — official Godot README, unchanged.
- `version.py` — official Godot version identity, unchanged.
- `COPYRIGHT.txt`, `LICENSE.txt`, source headers — unchanged.
- Official Godot modules and their names — unchanged.

## Current implementation boundary

The standalone SDK in `modules/openenginegame/sdk` is verified by
`modules/openenginegame/tests/sdk_abi_test.cpp`. The engine module is also
verified in a `template_debug` build: `CppScriptLanguage`, `CppScript`,
`CppScriptInstance`, the `.cpp` resource loader/saver, host compilation, native
signals, native properties, and GDScript interoperability work on a live
`Node3D`. See [CPP_SCRIPTING.md](CPP_SCRIPTING.md) for the exact test output.

The editor plugin (save-triggered recompilation and a "Rebuild C++ Scripts"
tool-menu action) is implemented. A dedicated compiler dock, syntax
highlighting, Android on-device native compilation, and C# interop are not
part of the verified baseline.
