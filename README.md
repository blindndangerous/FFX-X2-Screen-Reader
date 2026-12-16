# FFX and FFX-2 Screen Reader

The FFX Screen Reader makes Final Fantasy X HD Remaster on Steam accessible with spoken menus, dialogue, battles, field navigation, puzzle guidance and optional assistance.

The published 1.0.2 release covers FFX. This source branch also has
[partial FFX-2 main-story support](#final-fantasy-x-2). Last Mission is not supported.

The release ZIP contains one Windows installer, including the required x86 PRISM runtime and notices. Upgrades preserve accessibility settings.

See the [player guide](Docs/controls.md) for controls and features, and the [changelog](CHANGELOG.md) for release history.

To build or change the mod, see [CONTRIBUTING.md](CONTRIBUTING.md). Design decisions are recorded in [Docs/adr](Docs/adr/README.md).

## Getting started with FFX

After the opening notices, press the spoken keyboard advance key (B in the tested mapping) or controller Menu/Start to reach the title menu.

- **F8:** open accessibility settings during play.
- **F7:** toggle Autodetail.
- **Ctrl+Shift+F12:** toggle the screen reader mod on or off. The mod starts on
  each launch. When off, speech, cues and assistance stop, and normal keys pass
  to the game. Turning it on announces **Screen reader mod on** and re-reads
  the current supported state without replaying a backlog. Turning it off says
  **Screen reader mod off**.
- **I:** read available native descriptions.

Optional assistance settings default Off unless the guide says otherwise.

Features include:

- Battle review and speech, with HP/MP read as each screen shows them.
- Field destinations and routes, with optional Auto walk.
- Cloister of Trials guides and solvers.
- Sphere Grid guidance.
- Accessible support for selected minigames.

Four independent preparation options assist Calm Lands Chocobo training, the Remiem race, either butterfly course, and Blitzball. They default Off and retain the game's normal result and reward flow.

## Installation

1. Close both games and the launcher. Extract your release ZIP.
2. Run **InstallFFXScreenReader.exe** once. Check the shared HD Remaster folder containing `FFX.exe`, `FFX-2.exe` and `FFX&X-2_LAUNCHER.exe`. Use **Browse** if needed.
3. If setup detects an old launch redirect, choose **Repair launch redirection**, review and confirm its listed changes, and save the backup. Then choose **Install**.
4. Wait for **Installation complete**, close setup, start your screen reader and launch through Steam.

The installer checks supported original game files, backs up and removes known old Frida and Tolk files, and preserves settings, saves, unrelated launcher XML and other DLL/ASI mods.

File backups are stored in `FFX_SR_Install_Backups`.

Normal installation does not edit registry values. Optional launch repair requires confirmation and saves a verified XML backup.

- **Restore launch backup:** undo a launch repair.
- **Check launch redirection:** check without making changes.
- **Uninstall** in the current setup removes the shared reader for both games and restores the original launcher configuration. Files that setup replaced from other mods are restored. It stops without changes if any of those files changed since the newest installation.

If setup reports a missing or modified original file, use Steam **Properties > Installed Files > Verify integrity of game files**.

If Steam reports a missing executable while no redirect is found, clear this game's custom Launch Options.

No manual DLL copying is needed.

If Windows Security blocks the download, stop and report the threat name and affected filename from Protection history when available. Do not add an antivirus exclusion or disable protection. The October 24 installer update adds safer Windows DLL loading and clearer publisher information. Its exact ZIP, installer and embedded DLLs are checked with Defender before packaging; that local scan does not guarantee acceptance on another computer.

The launcher now speaks arrow-selected choices in all eight native launcher languages. Its labels follow the artwork and current native language; native settings controls keep their own accessibility. To change the game language itself, use its settings file under `Documents\SQUARE ENIX` and restart.

## Final Fantasy X-2

Choose **Final Fantasy X-2** in the Steam launcher. Use English game text.
An X-2 build says “FFX-2 screen reader loaded. F8 opens accessibility settings.”
It reads **New Game** and **Load Game** on the title screen. An extra title
choice can be silent. The basic build does not read the save slots inside Load Game.

In the main story, open the field menu with your menu key, usually V.
Move with the arrows to hear the selected command, such as Items or Equip.

- **F11** repeats the last game line with available help. On Items, expect “Items. Use items.”
- **F7** toggles Autodetail. It starts off. Turn it on to hear descriptions as you move.
- **F8** opens settings. Choose **Miscellaneous**, then **Autodetail** to change the same setting. FFX and X-2 share it.
- **Ctrl+Shift+F12** turns the mod off or on for the current session.

The default build and `--ffx2` both include this basic support.
The `--ffx2-experimental` build adds submenus, shopping,
save slots, dialogue, battle speech, navigation and selected mission cues.
These are build options. F8 cannot enable missing readers.

Speech-only completion is unverified. See the [X-2 controls](Docs/controls.md#final-fantasy-x-2),
[build flags](Docs/gameArchitecture.md#ffx-2-build-flags) and
[story minigames](Docs/ffx2-minigames.md). The chapter notes contain spoilers.

- [Chapter 1 gaps](Docs/ffx2-chapter1-gaps.md)
- [Chapter 2 gaps](Docs/ffx2-chapter2-gaps.md)
- [Chapter 3 gaps](Docs/ffx2-chapter3-gaps.md)
- [Chapter 4 gaps](Docs/ffx2-chapter4-gaps.md)
- [Chapter 5 gaps](Docs/ffx2-chapter5-gaps.md)

## Known issues and coverage for FFX

Release 1.0.2 adds the Blitzball setup/possession fixes, equipment-capacity speech, separate shop extra information, L1/LB puzzle guidance in mod mode and faster shared route smoothing. These changes pass offline checks; fresh gameplay, controller and audible-response confirmation remain pending.

Release 1.0.1 verifies each temple’s Baaj prerequisite flag after its destruction-sphere chest completes, and restores spoken launcher choices in all eight native languages. Besaid sphere collection is gameplay-confirmed. Remote confirmation of Baaj Ruins unlock through normal gameplay without warps, and real launcher/audio confirmation, remain pending.

- The airship **Proceed?** prompt remains unresolved or deferred.
- The Free Search Y coordinate remains unresolved or deferred.
- Free Search audio restoration still needs confirmation through both menu paths.
- Stone Gaze and related debuff speech, Cid tracking, the four new minigame assists, October 21 battle prompts and HP/MP repairs are implemented and offline verified. Fresh gameplay confirmation for these changes is pending.
- The intermittent field freeze remains unresolved.
- The reported Windows Application Control block for `magic_0260.dll` remains unresolved.
- Other minigames and side activities are incomplete.
- Full mod UI localization and HRTF coverage remain incomplete.

## Building from source

Requires Visual Studio 2022 with the C++ desktop workload (x86 tools and CMake). Run from the repository root:

```
powershell -ExecutionPolicy Bypass -File tools\fetch_deps.ps1
src\proxy\build_dinput8.bat
src\proxy\build_dinput8.bat --deploy
```

The first command downloads and verifies the build dependencies into `third_party\`. The second builds into `install\native` and does not touch the game folder. The third builds and then copies the result into the game folder, which it finds through `FFX_GAME_DIR` or your Steam libraries. Deploying first backs up the game’s existing `dinput8.dll`. To check which folder that is without deploying, run `src\proxy\deploy.bat --dry-run`. To run the tests, which also need Python 3, run `src\native\tests\run_tests.bat` and `powershell -ExecutionPolicy Bypass -File src\installer\tests\run_tests.ps1`.

## Credits

- PRISM.
- NV Access NVDA Controller Client.
- [MinHook](https://github.com/TsudaKageyu/minhook).
- [SDL](https://libsdl.org).
- [Grayfox96's Sphere Grid viewer](https://github.com/Grayfox96/FFX-Sphere-Grid-viewer), with layouts extracted using Karifean's FFXDataParser.
- Controller and navigation-sound design draw on the user's Bravely Default mod.
- Settings design draws on the user's FF12 mod.
- Paul Lemm (Sephiroth101), for the Blitzball worker-discovery and foreground-context fixes in [PR #1](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/1).

Third-party components keep their own licenses; see [dependency notices](src/native/DEPENDENCIES.md).

Source: [GitHub](https://github.com/bladestorm360/FFX-X2-Screen-Reader).

Download the latest release: [FFX Screen Reader 1.0.2](https://github.com/bladestorm360/FFX-X2-Screen-Reader/releases/latest).

For a problem report, include:

- Release version.
- Location in the game.
- Control used.
- Expected and actual behavior.
- `FFX_SR_Native.log` or `FFX_Launcher_SR.log` from the game folder.
