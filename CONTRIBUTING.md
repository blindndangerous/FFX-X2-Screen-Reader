# Contributing

This guide explains how to build and test the FFX Screen Reader, and which rules a change must follow. Players should read the [player guide](Docs/controls.md) instead.

## Repository layout

- `src/proxy`: the x86 `dinput8.dll` proxy, the build entry point and the guarded deployment scripts.
- `src/native`: the screen reader itself, in C++. Its fixtures are in `src/native/tests`.
- `src/launcher`: speech for the original game launcher, through a C++/CLI adapter.
- `src/installer`: the C# Windows installer that players run.
- `src/speech`: PRISM dependency scripts.
- `src/navigation`, `src/minigames`, `src/puzzles`: offline data tools. They do not ship.
- `Docs/Scripts`: reverse-engineering and offline analysis scripts. They do not ship.
- `Docs/adr`: architecture decision records.

## What you need

- Windows with Visual Studio 2022 and the x86 MSVC toolset, including C++/CLI support for the launcher adapter.
- The x86 MinHook 1.3.4 binary package.
- The SDL3 3.4.4 source tree. `src/native/build_sdl3.bat` builds it with CMake.
- Python 3, used by `Docs/Scripts/evidence_root.bat`.

## Set up the build environment

Run `powershell -ExecutionPolicy Bypass -File tools\fetch_deps.ps1` to fetch
the pinned MinHook and SDL3 dependencies. The build and native tests use
`tools\env.bat` to locate Visual Studio and these dependencies.

Optional environment overrides include the following.

- `VCVARSALL`: the full path of `vcvarsall.bat` from Visual Studio 2022.
- `CMAKE_EXE`: the full path of `cmake.exe`.
- `MINHOOK_ROOT`: the MinHook folder that contains `include` and `bin\MinHook.x86.lib`.
- `SDL3_SOURCE`: the SDL3 3.4.4 source folder.
- `FFX_EVIDENCE_ROOT`: a folder outside every Git repository. Tests write their build output there.
- `PRISM_ROOT` points to the PRISM tree containing `packages\<package_id>\runtime`
  for the package pinned in `prism.lock.json`. Set this for packaging and
  full installer tests. The dependency fetcher does not download PRISM.

## Build

Run this command from the repository root:

```bat
src\proxy\build_dinput8.bat --no-deploy
```

The build writes `dinput8.dll`, the launcher DLLs and their dependencies to `install\native`.

Deployment requires an explicit `--deploy`. The script accepts `--no-deploy`
for compatibility. Both games load the same proxy from the HD Remaster
folder. Each build replaces the staged DLL, so rebuild the intended variant
before packaging. See the [release procedure](Docs/release.md).

Other flags:

- `--release`: build without the developer utilities. Use it for player builds.
- `--test-build`: also builds without the developer utilities.
- The default build includes the basic X-2 reader. `--ffx2` remains an alias.
- `--ffx2-experimental` also enables the [experimental groups](Docs/gameArchitecture.md#ffx-2-build-flags).
  Keep this switch out of player builds.

## Test

Run the native fixtures from the repository root:

```bat
src\native\tests\run_tests.bat
```

With no argument, the script runs the main chain of suites in order and stops at the first failure. Some suites run only when you name them. To run one suite, pass its name, for example `--readers`, `--abi` or `--threading`. The `if /I` lines at the top of `run_tests.bat` list every suite name.

The fixtures use a fake PRISM library and copied data. They do not start the game or a screen reader. A passing fixture is not proof that a change works in the game.

Run `powershell -ExecutionPolicy Bypass -File src\installer\tests\run_tests.ps1`
for setup. Check for skipped PRISM cases. Its synthetic installations cover
both games sharing one folder, the stock file list, reinstall, rollback and
uninstall. The [live installation checks](Docs/ffx2-ingame-checklist.md#shared-installation)
remain separate.

## Rules for changes

- Follow the [non-blocking hook contract](Docs/adr/0002-non-blocking-hook-contract.md). Code that runs on a game thread must not wait for locks, queues, file I/O, sleeps or other threads.
- Add production behavior to the native reader only. See [native-only runtime](Docs/adr/0001-native-only-runtime.md).
- Send speech and braille through the PRISM adapter. See [PRISM speech backend](Docs/adr/0003-prism-speech-backend.md).
- Do not commit game files, decompiled game code, tester logs, or PRISM or SDL binaries.

## Documentation

- `README.md`: player overview, installation and known issues.
- `Docs/controls.md`: the player guide.
- `CHANGELOG.md`: release history.
- `Docs/features/index.md`: the current feature map, with links to each subsystem.
- `Docs/gameArchitecture.md`: reverse-engineering reference for the game.
- `Docs/debug.md`: debugging reference.
- `Docs/release.md`: the release procedure.
- `Docs/adr`: why the main design choices were made.

To record a new design decision, copy the format of an existing ADR in `Docs/adr`. Give it the next number.

## Report a problem

The [README](README.md) lists what a problem report needs.
