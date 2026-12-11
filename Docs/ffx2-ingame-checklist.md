# FFX-2 main-story in-game checklist

Gameplay testing is pending. Run this later, when the current FFX test has
finished and the owner has installed the intended test build. This work did not
launch, attach to, control or deploy either game. Use the normal main story,
English game text and the existing save's normal progression. Last Mission,
minigames, warps and save edits are outside this checklist.

Expected speech below is the exact queued text. A screen reader may pronounce
punctuation differently. Baseline: Speech On, Speak punctuation names Off,
Menu indexing Off. Preserve existing preferences: if punctuation was already On,
reverse the two toggle expectations and restore On afterward. If saved Menu
indexing is On, the F8 rows additionally end with `, N of T`: main-page rows
1–3 of 3; Speech-options rows 1–2 of 2. Game top-menu speech has no such suffix.

Record each item's result, action, actual words and approximate delay to the
first usable word. Report missed/repeated/stale words and native input delays.
Do not infer a pass from a log or a normal game sound.

## Title and Load evidence gate

Use a build with `FFX2_EXPERIMENTAL_TITLE=1` after authorized deployment.
No debugger is needed for the speech acceptance check.
See [current bindings](ffx2-addresses.md#title-menu-reader).

1. Start FFX-2 main story normally. When the title becomes interactive, expect
   exactly one `New Game` or `Load Game`, matching restored focus. Remain idle
   for several seconds: no repetition. Stop if the title stays silent.
2. Press Down, let speech finish, then Up. Each key must announce the new row.
   In the usual two-row layout, these wrap between `New Game` and `Load Game`.
   Never press Enter on New Game. An already available third selectable row
   stays silent because its sprite label is unresolved; do not confirm it.
   Do not create clear data to expose it.
3. Move to spoken `Load Game`, then press Enter. Expect the existing Load list
   reader. Press Backspace without loading any save. The title must retain
   Load focus and stay silent. Press Down: expect `New Game`. Press Up:
   expect `Load Game`. Report changed or repeated return focus.
4. Repeat Down/Up rapidly. The latest focused row must win without native
   input stalls or delayed stale speech. Let the title time out to the opening
   movie (roughly 40 to 60 seconds): no title announcements during the movie.
   On normal title re-entry, expect the focused row once even if unchanged.
   Subsequent Down/Up must announce each new focus.
5. Record input-to-first-usable-word delay and data age for cold entry, warm
   Load return and rapid actions. Use a large/busy Load list only if already
   available. No save creation, loading, edits or story progression is needed.
   Offline fixtures verify bounded capture and worker ownership, not audible
   latency. No numerical audio budget is claimed before these measurements.

For any silent Load output, retain the selected PRISM backend/capabilities,
speech mode, exact submitted row, acceptance and cancellation/replacement times,
and corresponding NVDA receipt. A queued packet or accepted backend call is
not proof of sound. Stop on an unspoken selection. Preserve saves and settings.

## Existing gameplay checks

1. Phase 2a, startup. Start the intended FFX-2 test build normally. Expected
   speech once: `FFX-2 screen reader loaded. Only the main menu is read so far. F8 opens speech settings.`

2. Press F11 before any other mod speech. Expected speech: exactly the same
   startup line from item 1. A held F11 must not create uncontrolled repeats.

3. Press and release F8. Expected speech:
   `Accessibility mod menu. Speech: On`. Native game selection must not move
   while the mod menu owns its arrow/confirm/cancel keys.

4. Press Down once. Expected speech: `Speech options, submenu`.
   Press Enter. Expected speech:
   `Speech options. Speak punctuation names: Off`.

5. Press Right once on that option. Expected speech:
   `Speak punctuation names: On`. Press Left once to restore the baseline.
   Expected speech: `Speak punctuation names: Off`.

6. Press Down once. Expected speech: `Back`. Press Enter. Expected speech:
   `Accessibility mod menu. Speech options, submenu`.
   Press Down once. Expected speech: `Close mod menu`.
   Press Enter. Expected speech: `Mod menu closed`.

7. Press F8 again, then F8 again. Expected speech, in order:
   `Accessibility mod menu. Speech: On`, then `Mod menu closed`.
   Release all keys. The game must regain normal input immediately.

8. Use the game's configured menu, movement, Confirm and Cancel keys with F8
   closed. Expected mod speech: none in unsupported field screens; top-menu
   movement follows items 9–16. The original game actions must still occur.
   Repeat one hold/release and one quick press/release; no stuck key is acceptable.

9. Phase 2b, top-menu entry. Open the normal field menu, then move onto Items.
   Expected speech: `Items. Use items.` Opening the list without moving is not
   itself an announcement trigger in this build.

10. If White Magic is normally available, move onto it. Expected speech:
    `White Magic. Access recovery magic using the White Mage dressphere.`
    Its availability depends on the native party/equipment state. Do not change
    story progress solely to expose it.

11. If Equip is present, move onto it. Expected speech: `Equip. Change equipment.`

12. Move onto Garment Grids when normally available. Expected speech:
    `Garment Grids. Customize Garment Grids.`

13. Move onto Abilities when normally available. Expected speech:
    `Abilities. View current abilities and select new abilities to learn.`

14. If Accessories is present, move onto it. Expected speech:
    `Accessories. View accessories.`

15. Move onto Dresspheres when normally available. Expected speech:
    `Dresspheres. View dresspheres.`

16. Move onto Config. Expected speech:
    `Config. Configure gameplay settings.`
    These help lines come from the English archive records, not guessed wording.

17. Charset/reload check. Return to Items, then Config, then Items again.
    Expected speech in order: `Items. Use items.`,
    `Config. Configure gameplay settings.`, `Items. Use items.`
    The second Items line must not be suppressed as a duplicate. Leave the
    menu normally, change maps through normal play when convenient, reopen the
    menu and repeat. Expected speech is the same three lines. Labels alone
    indicate missing/unreadable charset/help data and do not pass the help check.

18. Idle and repeat. Move onto Config, then stop without further cursor moves.
    Expected speech once: `Config. Configure gameplay settings.` After that,
    expected new speech while idle: none.
    Press F11. Expected speech: `Config. Configure gameplay settings.`
    Move away and back. The same line must be spoken again for that new move.

19. Rapid actions. Move between available top rows quickly, then stop on Items.
    Expected final usable speech: `Items. Use items.` There must be no stuck
    native input or later speech from an old map/menu generation. Check once
    after a cold startup and again after repeated warm menu use. Also check a
    normally busy area when normal story progression reaches one. Record the
    observed first-word delay; multi-second assembly is a failure. Hardware
    latency budgets still need measured gameplay/backend evidence.

20. Items parser coverage boundary. Enter Items and move between two native
    rows, then cancel normally. Expected new mod speech inside the submenu:
    none. This build has only offline item cursor/list/help parser coverage.
    Do not mark submenu reading as working because the top-level Items row spoke.
    The experimental list build reads this list instead; see items 30 to 32.

21. Abilities parser coverage boundary. Select a party member if the native
    menu requires one, enter Abilities, move a row and cancel normally.
    Expected new mod speech inside the submenu: none. Its addresses remain
    UNVERIFIED and have no live hook in the ordinary build. The experimental
    list build reads both Abilities panes; see items 33 and 34.

22. Garment Grid/Dressphere boundary. Enter each normally available submenu,
    move once and cancel without changing equipment. Expected new mod speech
    inside either submenu: none. Node and parent-list bindings have static
    evidence and offline tests; native thread/reveal gates remain UNVERIFIED.
    Do not test unavailable or story-locked entries by forcing them open.

23. Config boundary. Enter native Config, move between options and cancel
    without changing settings. Expected new mod speech inside native Config:
    none. Its nine main-story label/value records have offline selection tests.
    The 16-byte per-row arrays are animation state. Static evidence says the
    help window shows the selected value's help (for Subtitles ON,
    `Display subtitles.`); a sighted helper confirms that text once.

24. Battle-ready boundary. Reach an ordinary story battle through normal play.
    Expected character-ready mod speech in this build: none. No ready hook or
    sound is installed. After future address verification and integration, the
    acceptance strings are exactly `Yuna`, `Rikku` or `Paine` for the displayed
    ready character, once per ready edge, with no sound or suffix. A held ready
    state and a mere party-slot reorder must remain silent. This future behavior
    is tested only by the worker fixture today; do not mark it gameplay-confirmed.

25. Final handback. After the menu and battle checks, open and close F8 once.
    Expected speech: `Accessibility mod menu. Speech: On`, then
    `Mod menu closed`. Native game keys must continue working after release.

## Experimental Config build (`FFX2_EXPERIMENTAL_CONFIG=1`)

Run these only with a test build compiled with that flag; the ordinary build
must keep item 23 (no Config speech). Build it with
`src\proxy\build_dinput8.bat --ffx2-experimental`. Use the main story, English text, and
restore every setting you change before leaving Config. Speech interrupts the
previous menu line. Entering Config speaks the focused row once the opening
animation ends (hook 0x388c40, phase 1 to 3 at 0x38925c, UNVERIFIED in game).

26. Config row moves. Open Config from the top menu (top-menu speech
    `Config. Configure gameplay settings.`, as item 16). When the Config
    window finishes opening, expect the first row once, for example
    `Spherechanges: Normal. Display full spherechange sequences.` (the value
    is whatever the screen shows). Silence here is a failure of the entry
    signal; report it. Press Down one row
    at a time from Spherechanges to Guide Map, then Up back to the top. Each
    move speaks exactly `Label: Value. Help` for the value shown on screen.
    Rows in order, with every value and its exact help:
    - Spherechanges: `Normal. Display full spherechange sequences.`,
      `Short. Display shortened spherechange sequences.`, `OFF. Skip spherechange sequences.`
    - ATB Mode: `Active. Set Active Time Battle mode to Active.`,
      `Wait. Set Active Time Battle mode to Wait.`
    - ATB Speed: `Slow. Set Active Time Battle gauge to charge slowly.`,
      `Normal. Set Active Time Battle gauge to charge normally.`,
      `Fast. Set Active Time Battle gauge to charge quickly.`
    - Cursor: `Memory. Remember previous cursor position in battle menus.`,
      `Default. Keep default cursor position in battle menus.`
    - Battle Help: `ON. Display help window during battle.`, `OFF. Hide help window during battle.`
    - Vibration: `ON. Turn vibration function on.`, `OFF. Turn vibration function off.`
    - Subtitles: `ON. Display subtitles.`, `OFF. Hide subtitles.`
    - Subtitle Names: `ON. Display speaker’s name in subtitles.`,
      `OFF. Hide speaker’s name in subtitles.`
    - Guide Map: `ON. Display on-screen map.`, `OFF. Hide on-screen map.`
    Example with Subtitles ON: `Subtitles: ON. Display subtitles.` Record the
    first row's value. The value word must match the one on screen.

27. Config value changes. On Subtitles, press Right once. Expected:
    `OFF. Hide subtitles.` Press Left once. Expected: `ON. Display subtitles.`
    On Spherechanges press Right twice: `Short. Display shortened spherechange sequences.`,
    then `OFF. Skip spherechange sequences.`; press Left twice back to Normal.
    Pressing Left at the first value or Right at the last value must stay
    silent (the game does not change the value).

28. Config idle and edges. Hold no key for five seconds: no speech. Press Up
    on Spherechanges and Down on Guide Map: silent (cursor does not move).
    Cancel out of Config without changing settings and return to the top
    menu. Cancel and confirm themselves are silent in this reader. Top-menu
    speech resumes on the next top-menu move, with no Config line repeated.

29. Config help mirrors the screen. For three rows, a sighted helper compares
    the spoken help with the help window. Any mismatch (for example the help
    still showing the previous row) is a failure to report with the row name.
    Report whether the game shows help for the label row itself.

## Experimental list build (`FFX2_EXPERIMENTAL_LISTS=1`)

Run these only with a test build compiled with that flag
(`src\proxy\build_dinput8.bat --ffx2-experimental` turns it on together with
the Config and field text readers). The ordinary build must keep items 20 to
22 (no speech inside Items, Abilities, Garment Grids or Dresspheres). Every
hook here is UNVERIFIED in game: Items input 0x37e100 (phase 4), Abilities
dressphere pane 0x377190 (phase 5), ability pane 0x376ea0 (phase 5), the
Garment Grids dressphere list callback 0x1f30d0, the Dresspheres menu
callback 0x75e6b0 and the shared panel update 0x1f0870 (for the Garment
Grids node panel only). Speech interrupts the previous
menu line. Names, quantities and help must match what the screen shows; a
sighted helper or the help window is the reference.

30. Items list entry. Open Items from the top menu (top-menu speech as item 9).
    When the item list is ready, expect the focused item once, in the form
    `Name, quantity. Help`, for example `Potion, 12. Restores HP.` with the
    real name, count and help line on screen. Silence here is a failure of
    the entry signal; report it.
31. Items row and column moves. Press Down, then Up, then Right and Left if
    the list has two columns. Each move speaks the newly focused item in the
    same form. An item the game greys out speaks only `Name, quantity` with
    no help line. Holding still speaks nothing more.
32. Items sub-panes. Press Confirm on a usable item, then cancel back to the
    list without using it. Expected: the target or confirm pane is silent
    (not read yet), and returning to the list repeats the focused item once.
    Also open the sort or key-item views if the screen offers them: expected
    silence there (other list modes are not claimed). Report any speech that
    names an item not on screen.
33. Abilities dressphere pane. Open Abilities (top-menu speech as item 13)
    and pick a character if the game asks. When the dressphere list is ready,
    expect the focused dressphere once as `Name. Help`, for example
    `Gunner. ` followed by the help line on screen. Move Up and Down: each
    move speaks the new dressphere. Switch characters with the game's
    character keys if it allows that here: the new character's focused
    dressphere is spoken.
34. Abilities ability pane. Press Confirm on a dressphere to open its ability
    list. Expect the focused ability once as `Name. Help`, for example
    `Trigger Happy. ` followed by the help on screen. Move Up and Down: each
    move speaks the new ability; a greyed ability speaks only its name.
    Cancel back to the dressphere pane: the focused dressphere is spoken
    again. Do not learn or set any ability during this check.
35. List boundaries. With the list build, open Config: it behaves as items 26
    to 29 only if the Config flag is also on. In Garment Grids, only the list
    (items 36 and 37) and the grid nodes (item 43) speak. Cancel out of
    every menu and confirm no list speech continues in the field.
36. Garment Grids dressphere list. Open Garment Grids (top-menu speech as
    item 12) and move to the list of dresspheres beside the grid. Expect the
    focused dressphere once as `Name. Help`, for example `Gunner. ` followed
    by the help on screen. Move Up and Down: each move speaks the new
    dressphere. A dressphere that only one character can wear must name that
    character's version, as the screen does.
37. Garment Grids action rows. In the same list, move past the last
    dressphere onto the three action rows. Each row speaks only its label, as
    on screen. Report the exact labels. Do not confirm an action.
38. Dresspheres menu. Open Dresspheres (top-menu speech as item 15). Expect
    the focused dressphere once as `Name. Help`; each Up and Down move speaks
    the new one. Switch the character if the game allows it: special
    dresspheres must name the shown character's version. Report any name or
    help that differs from the screen, and any move that stays silent.
43. Garment Grids nodes. In Garment Grids, enter the grid itself (the node
    view that edits the selected grid). Expect the focused node once: the
    dressphere name on that node, or `Empty`. Move between nodes with the
    direction keys: each move speaks the new node. Place a dressphere on a
    node from the list if the game offers it, then return to the node: the
    new name is spoken. Report any node that names a dressphere not shown,
    and any silent move. The log shows `FFX-2 list pane=6` for each line.

## Experimental field text build (`FFX2_EXPERIMENTAL_FIELD_TEXT=1`)

`src\proxy\build_dinput8.bat --ffx2-experimental` turns this flag on. Field
dialogue pages, ordinary choices, the name, value and button tokens below and
numeric entry are UNVERIFIED in game. A page that holds a token the reader
cannot resolve stays silent on purpose.

39. Names in field text. Find a field page that shows a character name, an
    item name or a place name (for example a received item). Expect the page
    spoken with the same name as on screen. Report the page and any name that
    differs, is missing, or makes the whole page silent.
40. Numeric entry opens. Reach a field prompt that asks for a number with
    digit boxes, if one is normally available. Expect the prompt, then the
    shown digits with leading zeros, for example `0125`.
41. Numeric entry edits. Press Right and Left: each move speaks the focused
    digit only. Press Up and Down: the whole number is spoken again. Holding
    still is silent. Confirm or cancel: no further number speech. Report
    any move that stays silent or speaks a value the screen does not show.
44. Values and buttons in field text. Find a field page that shows a number
    (for example a gil amount or a count) and one that names a button (for
    example a tutorial prompt). Expect the page spoken with the number as
    plain digits, without separators, and the button text as on screen.
    Report any number that differs from the screen, any button name that is
    wrong, and any such page that stays silent. A button shown only as an
    icon may stay silent; report the page.

## Field destination names

These checks need the experimental navigation build and ordinary main-story
field control. Start with Auto walk off. A keyboard with a US layout uses
the grave accent key to list, brackets to browse, and Shift plus a bracket
to change category. Record the room, category, actual words and any delay.

45. At the first controllable dock, list destinations. Browse forward and
    backward, move a few steps, and list again. Expect short names such as
    “Person 3” for unnamed people. Two unnamed people should have different
    numbers. Report any model key, duplicated fallback number or silent row.
46. On Dock 2, browse NPCs. The talkable Moogle costume should say “Moogle.”
    After reaching Dock 3, browse Events for “Boss approach.” Press backslash
    for directions. Reaching the line can start the encounter.
47. Later, when a regular shop, save sphere or unopened chest becomes
    reachable, compare its row and category with the interaction it opens.
    Check NPCs in the same room against names in their spoken dialogue.
    A plain “Object” or “Person” with a number records a coverage gap.
    Report a wrong proper name separately. Buying, saving and opening a chest
    are unnecessary to check the spoken list.
48. Return from a battle or enter another room, then repeat the list.
    Expect current targets and names. A removed chest, a former shop or an NPC
    from the previous room should never lend a name to the next destination.

## Last Mission detection (any build)

42. Mode log line. Start the main game, load a save, then quit. Start Last
    Mission from the launcher, load or start a file, then quit. Expect one
    line per run in the mod log: `FFX-2 mode: main game`, then `FFX-2 mode: Last
    Mission`. Speech must not change. Report any other mode line or none.

Offline limits and static instruction evidence:
[addresses](ffx2-addresses.md). Battle design and missing integration evidence:
[ready cue](ffx2-battle-ready.md). The code owner resolves pointers, callbacks,
thread ownership and remaining bindings; gameplay feedback requires no code review.
