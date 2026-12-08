# Android ARM64 build status

OpenEngineGame inherits Godot's Android platform port and the editor application
label is already `OpenEngineGame` in
`platform/android/java/app/src/main/AndroidManifest.xml`.

## Current local status (2026-12-07)

No Android APK or export template has been built or verified on this machine.

| Requirement | Local state |
|---|---|
| Host architecture | `aarch64` |
| Java | OpenJDK 21.0.13.1 |
| Gradle | not installed |
| Android SDK | not installed |
| Android NDK | not installed |
| `aapt2`/build-tools | not installed |

The official Godot Android toolchain (SDK platform 36, build-tools 36, NDK
`29.0.14206865`) is distributed as x86_64 Linux binaries. A local ARM64 APK
build is therefore not possible without adding an x86_64 emulation layer. The
supported path is an x86_64 Linux host or an x86_64 GitHub Actions runner.

## Required build recipe on an x86_64 host

Prerequisites:

- JDK 17 (Temurin recommended)
- Android SDK command-line tools with `platforms;android-36` and
  `build-tools;36.0.0`
- Android NDK `29.0.14206865`
- Python 3, SCons, Clang/GCC build tools

Editor APK:

```sh
cd /home/kali/Godot-Next
scons platform=android target=editor arch=arm64 -j4
cd platform/android/java
./gradlew generateGodotEditor
```

Export template:

```sh
cd /home/kali/Godot-Next
scons platform=android target=template_debug arch=arm64 -j4
cd platform/android/java
./gradlew generateGodotTemplates
```

Expected artifact locations:

- Editor APK: `platform/android/java/editor/build/outputs/apk/`
- Export template: `bin/android_debug.apk` and related template files, depending
  on the upstream build variant.

Artifact names for OpenEngineGame CI should be:

```text
OpenEngineGame-Android-Editor-arm64
OpenEngineGame-Android-Template-debug-arm64
```

## Honest boundary

The Android editor manifest label is changed, but the Android engine has **not**
been compiled, the Gradle project has **not** been run, and no APK or export
template has been produced. Do not represent the Android artifact as available
until it is built and verified on an x86_64 runner.

Native C++ scripts cannot be compiled on an Android device at runtime: they use
the host compiler through `OS::execute()`. Android support for C++ scripts needs
a desktop/CI precompilation step or a future cross-compiler bridge.
