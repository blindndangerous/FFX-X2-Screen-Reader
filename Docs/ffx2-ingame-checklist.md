# FFX-2 in-game checklist

For Chapter 3, follow the [nonvisual test order](ffx2-chapter3-gaps.md#nonvisual-test-order).
Save before the second temple rescue and before Djose. Check Wakka's
rescue, the Kilika gate and blue flames, and each enabled Djose altar.
Check optional visits while still available, especially the gorge rescue,
Gagazet teleporters and the tournament.

For Chapter 2, use the [nonvisual test order](ffx2-chapter2-gaps.md#nonvisual-test-order).
Keep saves before handing over the sphere, entering the Chateau and
descending below Bevelle. Check the musician push, all three uniforms,
Duty Calls, security controls, tower colors and platform transitions.
Do optional visits before committing to the finale.

For Chapter 1 after Gagazet, follow the [nonvisual test order and save
dependencies](ffx2-chapter1-gaps.md#nonvisual-test-order). Prioritize
Besaid's clue climbs and numeric lock, Zanarkand's lift and riddle, then
optional visits before the final Kilika mission. The repeated guard
question remains a possible speech-only blocker.

Gameplay testing is pending. Run this later, when the current FFX test has
finished and the owner has installed the intended test build. This work did not
launch, attach to, control or deploy either game. Use the normal main story,
English game text and the existing save's normal progression. The final section covers Last Mission separately. Minigames, warps and save edits remain outside the procedure.

Expected speech below is the exact queued text. A screen reader may pronounce
punctuation differently. Baseline: Speech On, Speak punctuation names Off,
Menu indexing Off. Preserve existing preferences: if punctuation was already On,
reverse the two toggle expectations and restore On afterward. If saved Menu
indexing is On, the F8 rows additionally end with `, N of T`. The main page has
four rows, or six with navigation. Speech options and Miscellaneous each have
two rows. Game top-menu speech has no such suffix.

Autodetail defaults to Off. The full descriptions in the checks below assume
Autodetail On. [Check both settings](#autodetail-and-f11) before those checks
and restore the original setting when finished.

Record each item's result, action, actual words and approximate delay to the
first usable word. Report missed/repeated/stale words and native input delays.
Do not infer a pass from a log or a normal game sound.

## Title and Load evidence gate

Both X-2 builds include title focus. Use `--ffx2-experimental` for the Load
list and the field menu checks below after authorized deployment.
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
   reader. Press Backspace without loading any save. Expect the restored title
   row once, normally `Load Game`. From Load, Down reads `New Game` and Up
   reads `Load Game`. Report silence, an incorrect row or a repeated announcement.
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
   speech once: `FFX-2 screen reader loaded. F8 opens accessibility settings.`

2. When the title speaks its first row (for example `Load Game`), press F11.
   Expected speech: that row again. A held F11 must not create uncontrolled
   repeats.

3. Press and release F8. Expected speech:
   `Accessibility mod menu. Speech: On`. Native game selection must not move
   while the mod menu owns its arrow/confirm/cancel keys. With Menu indexing
   on, each row also speaks its position. The lines below omit it.

4. Press Down once. Expected speech: `Speech options, submenu`.
   Press Enter. Expected speech:
   `Speech options. Speak punctuation names: Off`.

5. Press Right once on that option. Expected speech:
   `Speak punctuation names: On`. Press Left once to restore the baseline.
   Expected speech: `Speak punctuation names: Off`.

6. Press Down once. Expected speech: `Back`. Press Enter. Expected speech:
   `Accessibility mod menu. Speech options, submenu`.
   Press Down until you hear `Miscellaneous, submenu`. With navigation,
   expect `Navigation audio, submenu` and `Navigation, submenu` first.
   Press End for `Close mod menu`.
   Press Enter. Expected speech: `Mod menu closed`.

7. Press F8 again, then F8 again. Expected speech, in order:
   `Accessibility mod menu. Speech: On`, then `Mod menu closed`.
   Release all keys. The game must regain normal input immediately.

8. Use the game's configured menu, movement, Confirm and Cancel keys with F8
   closed. Expected mod speech: none in unsupported field screens; top-menu
   movement follows items 9–16. The original game actions must still occur.
   Repeat one hold/release and one quick press/release; no stuck key is acceptable.

9. Press V in the field. Expect the focused row once without moving, usually
   `Items. Use items.` Wait a few seconds. There should be no repeat.
   Enter Config, then press Backspace. Expect the restored Config row once.

10. If White Magic is normally available, move onto it. Expected speech:
    `White Magic. Access recovery magic using the White Mage dressphere.`
    Its availability depends on the native party/equipment state. Do not change
    story progress solely to expose it.
    With the list experiment, press Enter. Expect one party name. Press Down
    then Up. Expect the newly focused names in party order, skipping empty
    slots. Backspace restores White Magic and its help.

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

Items 20 to 24 (ordinary-build silence checks) are retired. Only the
experimental build is tested.

25. Final handback. After the menu and battle checks, open and close F8 once.
    Expected speech: `Accessibility mod menu. Speech: On`, then
    `Mod menu closed`. Native game keys must continue working after release.

## Autodetail and F11

1. In the main story, open F8, move to Miscellaneous and press Enter.
   Note the Autodetail value. Press I for its description and listen for F7
   and F11. Set Autodetail to Off, then close F8. Use either X-2 build for
   the top menu. The remaining readers require the experimental build.
2. Press V in the field. Move to Items, then Config. Expect `Items` and
   `Config` once each. Press F11. Expect `Config. Configure gameplay settings.`
   Move quickly back to Items and press F11. Expect `Items. Use items.`
3. Open Items. Expect the item name and quantity. F11 adds its description
   if available. Move to a row without help and press F11. The previous
   description must not return. Cancel without using an item.
4. In Config, move to Subtitles. Expect the label and current value. Change
   the value and listen for just the new value. F11 repeats it with matching
   help, for example `OFF. Hide subtitles.` Restore the original value.
5. Press F7 and expect `Autodetail: On`. Revisit the same rows. Expect each
   full line once on movement and once per F11 press. Confirm F8 reflects On.
   As progression permits, compare both settings on an ability, dressphere,
   equipment picker, shop command and battle command. AP, quantities, prices,
   turn owners, prompts and grid editing controls must remain audible.
6. Restore the original preference after testing. Report the build, row,
   setting, automatic words, F11 words and first-word delay for any silence,
   old help, duplicate or lag. Actual speech and timing still need live checks.

## Main menu status

Use the experimental build in English main story with the screen reader on.
Use the configured menu key (normally V), arrows, Confirm and Cancel.
Start with Autodetail off. Skip unavailable menus until unlocked.

1. Open Equip. Listen for the first name once. Press F11 for the dressphere,
   level, HP and MP. Move down twice quickly, press F11 and check that only
   the last person returns. Pause, then Cancel. No late character should interrupt
   the parent row. Repeat in Abilities and, if available, White Magic.
2. In Equip, confirm a character. Move among the grid, dressphere and accessory
   slots. F11 should read the current slot, help, eight stats and available
   ability names. Preview a different accessory, then cancel without equipping.
   Check that the values return to the prior set. In Abilities, compare two
   dresspheres. AP belongs to the learning list. Leave without confirming a change.
3. When available, enter Party Members. Try each side using Left and Right.
   Up and Down should follow the selected side. On the extra action row, expect
   its label alone. Cancel before completing a swap.
4. With a creature in the roster, open Creature. Expect the three heroines to
   be unavailable. Move to the creature and press F11 for stats and abilities.
   If the ability grid opens, move vertically, then horizontally. Expect a slot
   number, ability or empty slot, and an unavailable cue where applicable.
   Use F11 for help. Cancel without removing an ability.
5. Press F7 to enable Autodetail. Repeat the first two steps and check that
   each move gives the full line once. Restore the prior setting. Report the
   menu, key, missing or stale words, and delay to first speech. A separate
   Status tab, if encountered, needs the [one-shot trace](ffx2-status-screen.md#one-shot-live-probe).

## Battle events and results

Use the experimental X-2 build, English main story and a running screen
reader. Use the game's configured Confirm and Cancel keys. Start from a save
on a route with random encounters, for example Mt. Gagazet beyond the first
chasm. Walk back and forth until the battle music starts. If that save is
unavailable, use New Game and progress through the Luca concert to the
scripted Goon fight. The first fight may lack items, effects or grid access.
Use a later battle for those checks.

1. Listen for a party member entering the command queue, for example
   “Rikku ready”. At command focus expect the owner's name, command and help.
   Idle focus must stay quiet. An enemy must never get a ready cue.
2. Confirm Attack and a Goon. Expect “Rikku: Attack on Goon” and a line
   like “Goon: 123 damage”. Check an enemy action names its actual target.
   Choose Item, Potion and an injured ally. Expect “Yuna: Potion on Rikku”
   and “Rikku: healed for 19”. Substitute the actual names and amounts.
   MP changes use “7 MP damage” or “restored 12 MP”. No enemy HP total.
3. With an appropriate ability or item, apply Haste to an ally. Expect
   “Rikku: haste” once and “Rikku: haste ended” on removal. Check poison
   and Antidote for “poison” and “poison cured”. If an ally falls, listen
   for one “KO”. Use Phoenix Down and listen for “revived”.
4. Once Spherechange is available, press S at a party command. Check grid
   name, current dressphere and node. Move to another occupied, unlocked
   node, then Cancel. No change confirmation should play. Reopen with S,
   select another job and Confirm. Expect one line such as “Yuna:
   Spherechange to Gunner” when the job changes. Check the next command list.
5. Win. Listen for “EXP, gil, and items earned.” and the opening EXP and gil
   totals. Check “Rikku. AP earned: 3” after a positive AP gain. Press I
   on the heading to hear all awards. Review with Down and Up or period
   and comma. Check item counts such as “Potion x2”, then any grid and
   dressphere awards. Confirm must leave the totals intact. Repeat with F7
   Autodetail on for automatic loot and off for totals only. Restore the
   previous setting. Start a second fight and check that old lines stay gone.

Report missing, cut-off, repeated, incorrect or late speech with the action,
target and sequence. A battle without the required event leaves that check
open. The offline fixtures cannot establish encounter coverage, whether
command focus cuts off readiness, or when the screen reader starts speaking.

## Battle party review

Use the experimental build in a main-story battle with a party command menu,
an injured ally and a Potion. Substitute the current names and numbers.

1. At Rikku's command, press T, H and O separately. Expect `Command: Rikku`,
   `Rikku HP 95 MP 17` and, with a full primary gauge, `Rikku ATB 100%`.
   Repeat H. Check that the next command owner's name replaces Rikku.
   Press T between turns. Expect `No active command.` when no ally owns input.
2. Press Shift+H and Shift+O for party rows in HUD order. Expect values like
   `Rikku HP 95 MP 17, Paine HP 200 MP 40` and `Rikku ATB 100%, Paine ATB 33%`.
   Hidden panels must not repeat the previous frame. Shift+T says
   `No turn order displayed`.
3. Choose Item, then Potion. Expect the available count with the name.
   Move to an ally with the arrow keys. Expect
   `Rikku: HP 95/300`. Cancel and choose Attack. Move to a Goon and expect
   its name without HP. Cancel, finish the fight and check that the review
   keys no longer repeat battle values. Report the key, command owner and
   unexpected, missing, late or stale speech.
4. Only on a planned loss, stop input after the final KO. Expect one
   `Game over.` during the loss transition, before title focus. Record
   the last KO, announcement and first title option times. A scripted
   return to the field or an ordinary victory must stay free of this cue.

## Experimental Config build (`FFX2_EXPERIMENTAL_CONFIG=1`)

Run these only with a test build compiled with that flag. Build it with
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
    menu. Expected speech once: `Config. Configure gameplay settings.`
    Top-menu speech then follows each top-menu move.

29. Config help mirrors the screen. For three rows, a sighted helper compares
    the spoken help with the help window. Any mismatch (for example the help
    still showing the previous row) is a failure to report with the row name.
    Report whether the game shows help for the label row itself.

## Experimental list build (`FFX2_EXPERIMENTAL_LISTS=1`)

Run these only with a test build compiled with that flag
(`src\proxy\build_dinput8.bat --ffx2-experimental` turns it on together with
the Config and field text readers). The list readers use Items input
0x37e100 (phase 4), Abilities dressphere pane 0x377190 (phase 5 and the
phase 10 learning message), ability pane 0x376ea0 (phase 5), the Garment
Grids dressphere list callback 0x1f30d0, the Dresspheres menu callback
0x75e6b0 and the shared panel update 0x1f0870. Check each move for one
fresh line. Use F11 to repeat the last line if needed.

30. Items list entry. Open Items from the top menu (top-menu speech as item 9).
    When the item list is ready, expect the focused item once, in the form
    `Name, quantity. Help`, for example `Potion, 12. Restores HP.` with the
    real name, count and help line on screen. Silence here is a failure of
    the entry signal; report it.
31. Items row and column moves. Press Down, then Up, then Right and Left if
    the list has two columns. Each move speaks the newly focused item in the
    same form. An item the game greys out speaks only `Name, quantity` with
    no help line. Holding still speaks nothing more.
32. Items sub-panes. Press Backspace from the inventory to reach the command
    bar. Expect `Use. Use an item.` Right should read `Sort. Sort items.`,
    then the key-item command and its help. Left reverses the sequence.
    Return to Use and press Enter. The item list should speak once. Cancel
    without consuming or sorting anything. Report any parent bar echo.
33. Abilities dressphere pane. Open Abilities (top-menu speech as item 13)
    and listen for a character name. Move Down and Up. The main three
    characters speak by name. If Brother is present, expect
    `Brother, unavailable`. Press Enter on an available character.
    When the dressphere list is ready,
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
    In a separate authorized learning test, open Yuna's Gunner list and
    move Down twice from Attack to Enchanted Ammo. Confirm only if the
    in-memory change and achievement risk are acceptable. Expect
    `Will learn Enchanted Ammo.` once while the message is open. Enter
    dismisses it. Check the Learning marker and AP on the restored row.
35. List boundaries. Config checks 26 to 29 require the Config flag.
    Press Enter on Accessories with an empty inventory. Expect
    `No accessories.` once. Backspace should read
    `Examine. View and rearrange accessories.` once. Right reads Sort.
    Left reads Examine. Enter should repeat only the empty list label.
    With equipment available, verify name, quantity
    and help on each move. Cancel out without changing inventory.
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
43. Garment Grids nodes. Press Enter on an equipped grid. Expect the users,
    question and Yes. Down, then Enter on No should restore the grid name
    and help once without repeating the question or choice. Reopen it,
    accept Yes, move to Rearrange and press Enter. Expect the grid name
    and the focused dressphere or `Empty` once. Listen for the bound Switch,
    Remove and Done controls after the node. Wait three seconds. Right
    should speak only the new node. Press the announced Done key without
    making changes. Expect Rearrange. Press Backspace for the grid name
    and help once, then Backspace for Garment Grids without a grid echo.
    The log shows `FFX-2 list pane=6` for each node line.

### Shop bars in the list experiment

At the first available shop, enter the shopping menu and wait for one Buy
announcement with the game's help. Press Right through Sell and Done, then
Left back to Sell. A shop without Sell should move directly from Buy to Done.
If Sell is available, press Enter. Expect the focused sale category and its
help. Press Right and Left to hear both the item and accessory categories.
Press Backspace to restore Sell once. Enter Buy and listen for the first
product, price and stock. Cancel back to Buy without purchasing anything.
Report silence, parent echoes, missing help or speech after closing the shop.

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

## Celsius elevator

Use the experimental build with a main-story Celsius save. For a three-row check, use the Bridge during the story interval 0x1194 through 0x1306. Reaching other story variants can require a different save.

1. On the Bridge, turn on Menu indexing in F8 settings, open the elevator and pause. Expect "Deck, 1 of 4" once. Move down through Cabin, Engine Room and Cancel. Expect the new name and position on each move.
2. Cancel and reopen. Expect the first row again. Move quickly in both directions, then pause. The last audible row should match the final selection. With Menu indexing off, expect just the name.
3. In a three-row Bridge menu expect Cabin, Engine Room and Cancel. Confirm a destination and listen for its arrival name. Repeat from Cabin and Engine Room when each is available, checking the other floors in order with Deck omitted.
4. On each floor, use Shift plus a bracket to select Exit and press a bracket to browse. Expect one Elevator. Use backslash for directions, reach the line and interact. From Deck expect a direct trip to Bridge.
5. If speech is missing, repeated, late or names the wrong room, record the starting floor, chosen row, arrival words and whether Menu indexing was on.

## Celsius Mission Select

Use the experimental build, English, Menu indexing off and Slot 1
(`ffx2_001`) at Celsius Bridge. Never save. Only step 6 allows travel to a
destination. Stop on silent or ambiguous focus. Do not advance the story to
reach an unavailable check.

1. Press grave accent to list, then use brackets to find Buddy. Use backslash
   for directions, approach and press Enter to talk. Follow spoken dialogue
   to Mission Select. Expect "Mission Select Menu." once. If analysis runs,
   expect "Analyzing hotspot information..." and the name of each revealed
   hotspot, for example "Mt. Gagazet, Hotspot".
2. The first trip can be fixed. Expect "Mt. Gagazet" with ", Hotspot" if
   marked, "Displaying available mission data." and "Go!". If this is the
   only choice, stop here without pressing Enter. Continue the checks below
   only when free selection is available after the Floating Ruins and
   Buddy's tutorial. A later story fork can instead say "Choose the Youth
   League or New Yevon." with "Youth League HQ" or "New Yevon HQ". Stop
   there without choosing a side.
3. On "Select a destination." listen for the first row. Down follows this
   order. "Besaid Island", "Kilika Island", "Luca", "Mi'ihen Highroad",
   "Mushroom Rock Road", "Djose Temple", "Moonflow", "Guadosalam",
   "Thunder Plains", "Macalania Woods", "Bikanel Desert", "Bevelle",
   "Calm Lands", "Mt. Gagazet", "Zanarkand Ruins". Down wraps to Besaid
   Island and Up reverses the order. A marked row adds ", Hotspot".
   A visible star meter adds "Difficulty, N of 5" with the star count.
   Pause, then move quickly. Expect the last row without stale difficulty.
4. With the free list active, press Enter **once** on Besaid Island.
   Expect "Displaying available mission data." and the current mission
   detail. One possible title is "--Besaid Island Sphere Hunt--". Listen
   for "Mission" or "Go!". A two-mission location instead has "Mission 1"
   and "Mission 2". On a cancellable popup, use Down to hear "Cancel".
   Press Backspace once. Expect "Choose another location.", then "Select
   a destination." and the active row. Do not confirm a mission.
5. From the list press Backspace once. Expect "Return to the bridge.",
   "Return to the bridge?" and the current "Yes" or "No". Move to spoken
   "No" and press Enter. Expect "Select a destination." and the same row.
   Repeat, this time confirming only the spoken bridge "Yes". Expect
   "Returning to the bridge." and the usual area announcement.
6. **Only on a separately approved travel run**, reopen the free list.
   Choose "Besaid Island" and deliberately confirm its spoken "Go!" or
   "Mission" with Enter. Expect "Traveling to Besaid Island." when the
   game accepts the request, then the loaded location. Stop without saving.

Report the first unexpected action, words and delay. Include opening,
reopening, rapid moves, the busiest available hotspot list and any speech
cut off by a load. Static evidence and replay limits are in
[Celsius Mission Select](ffx2-addresses.md#celsius-mission-select).

## Round 26

Use the experimental build, English text and NVDA capture. Preserve saves
and starting settings. Do not save. Record key, native and audible times
separately. Use one Enter per spoken choice. Stop on an unknown prompt.

1. Load only slot zero, Floating Ruins Upper Tier, play time 001:56:25.
   Confirm Yes. In F8 keep Auto walk off and Mission cues on. Check
   Autodetail before toggling F7. After **each** load press V, Config,
   Enter. From Spherechanges move Down to ATB Mode, Right from Active
   to Wait. Down to ATB Speed, Left from Normal to Slow. Keep Cursor
   Default. Backspace out and reopen to verify. Wait protects submenus
   and target selection. The top command row still runs in real time.
2. From All press Shift+Right Bracket twice for Event. Grave scans,
   P checks distance and Backslash routes. Follow Jump point, Climb
   point and Drop point. Hold X before Up+Right on the diagonal.
   Follow Paine ledge, Stairs and Foot of stairs. Shift+Left Bracket
   for Exit, Elevator room. Return to Event, Elevator controls, “Start
   the elevator.” Take Base drops 1–5 without X.
3. At Base jump 6 hold X before moving east (Right in round 25).
   Release both on landing and rescan. Follow the last named step
   through climb 13. Do not force a fall. If one occurs, release both,
   press Shift+M, Grave, P and Backslash. Expect “Fall. Return to Base
   climb 8, first climb” on the recorded shelf. Hold X before moving
   as directed. Rescan for second and third climbs, then Base climb 8
   or the current later step. Follow Eastern passage if offered.
4. Use the [Leblanc plan](#leblanc). Target Logos, Leblanc, then Ormi.
   Confirm the spoken target. Attack twice with Rikku or heal. As Yuna
   confirm Trigger Happy's target once, then immediately tap and release
   D repeatedly during the burst. Use the announced binding if different.
   Check Shift+H in a list. Heal before danger and use Phoenix Down on
   a KO. For Hi-Potion compare the ally's HP immediately before and after.
   At 1/241 expect “healed for 240”. Listen for “[target] Miss” on a miss.
5. In Item or Swordplay move to a blank cell and back. Expect “Empty”
   once per visit. Check Power Break and Flametongue at 4 MP. With F7
   Autodetail off keep the cost and use F11 for full help. Restore F7.
   If five 4 MP casts leave Paine at 2 of 22 MP, try the skill once.
   Expect “Not enough MP.” and no target list. Backspace and use Attack.
   Prioritize winning. Record any unavailable checks for a later fight.
6. Dismiss “Outrun the Leblanc Syndicate!” Check T twice while moving.
   Listen for automatic minute marks and 30, 10 and 5 seconds if reached.
   Follow Race jump with X, Race drop without X and Race climb with X.
   Release and scan. Expect “Entrance jump” or “Entrance jump crossed”
   followed by Ruins doorway. Use Exit for Ruins interior. Listen for
   one automatic time if unchanged across the room change. T still works.
   Do not spend the run waiting. At natural expiry expect one “Mission
   timer. Time's up.” Try T while zero remains displayed.
7. In Passage switch back to Event. Follow Hall climb, First switch
   climb and Mysterious switch 1. Check for one current step without
   A/B duplicates. At the approach release movement and press Backslash.
   If told to turn, tap that direction and press Backslash again. On
   “Press Confirm” use Enter once. Listen for “Mysterious Switch” and
   confirm “Touch it.” If blocked, record Shift+M, P, Backslash and the
   exact response to Enter. Stop before guessing or repeating Enter.
8. Rescan for First switch drop. Release X for drops. Repeat with Second
   switch climb, Mysterious switch 2 and Second switch drop. Continue
   [Floating Ruins step 9 onward](#floating-ruins-mission) through Passage
   jump and the summit. Record where control or speech stops. Restore
   starting settings and verify preserved saves.

## Round 26 additions

Use the experimental build, English text and screen reader capture.
Follow [Round 26](#round-26) for the protected Upper Tier autosave
and Wait and Slow setup after each load. Preserve saves. Do not save
or confirm an unknown prompt. Note input, first native output and
first audible word separately. Record missed, repeated, wrong or
late lines with the room, command and preceding action.

1. Before moving, press G twice. Expect the same wallet balance each
   time. Press Grave, then Right Bracket to choose a different target.
   Use P, open the main menu with V, back out and press P again.
   Expect the same target if the visit and actor are unchanged.
   Press U once, wait for the setting and remaining selection, then
   check F8, Navigation, Hide unreachable. Keep manual Event steps,
   chests and Save Spheres. Toggle back and rescan. With an unavailable
   floor expect the full list. Leave Auto walk off for the race.
2. At the next ordinary spoken field page, press T twice before
   advancing. Expect the current prompt without moving the game.
   Advance one page and repeat. Close it. T must never bring back the
   closed line. Try T at a choice or a timing cue when safe. Expect
   the active HUD if available, never an old line or the cue itself.
   Check T during the race for the HUD and during a turn for the
   command owner. F11 still repeats the latest game speech.
3. Win an encounter. Pause on results. Expect EXP, gil and earned AP.
   Use I on the heading, then Down or period to review each award
   and quantity. Listen for a named level up only if earned, then
   Next or Exit. Confirm once per prompt. After Next, wait for Exit
   or a new award page. If that page offers Next, expect it once
   again. After field control returns, check G against the original
   balance plus gil actually awarded. In a later fight, skip the count
   once. Check for missing or duplicate banners, lost totals and a
   stale Exit or level from the previous fight.
4. At a safe stationary point with a controller, check normal movement
   and native menu navigation first. Tap and release View or Select,
   then tap and release one command. Repeat View before each command.
   South scans, D-pad Left and Right browse, Up and Down change
   category, East checks distance, right trigger routes, left stick
   click toggles the beacon, right stick click toggles the filter,
   West reads gil, North reads the map, left shoulder reviews T and
   right stick up repeats F11. Restore settings. A held command must
   fire once without moving or confirming in the game. View then
   right shoulder sends one native Select. View then Menu opens F8.
   In Miscellaneous, Controller bindings, start learning with South,
   cancel with View and verify the old assignment. Back out with East.
   In battle, View then West, left shoulder and North should match
   H, T and O with default bindings. Verify normal input after each.
5. Use a later save with Scan available. Target an enemy and cancel
   before casting. No Scan values should speak. Cast Scan, wait for
   the panel and listen for one name, HP and MP pairs, then any
   classification, elemental effects, statuses, immunities and
   description. Report a partial first line or a second announcement
   that supplies missing elements. Leave the panel open through a
   caption change. It must stay quiet. Close and scan a different
   enemy. Check that the new line belongs only to that target. Record
   unavailable or obscured values. Ordinary targeting must still
   withhold enemy HP.
6. Use a safe, flat field with random encounters. Enable Auto walk
   temporarily, select a fixed reachable target and press Backslash.
   If a battle interrupts movement, finish it and release all controls.
   Expect no assisted movement in battle or results. Once stable in
   the same field, the same target may resume. Press Backslash to
   stop. Repeat with manual movement on return or Auto walk disabled.
   Neither case should restart. A new room or lost target must also
   cancel. Restore all original settings.

A fight without the required reward, ability, level gain or interrupted
route leaves that check open. Do not risk the race or change progression
to force these cases.

## Round 25

Use the experimental build, English text and NVDA capture. Preserve saves
and note starting settings. Do not save. Use one Enter per spoken choice.
Record key, native output and audible times separately.

1. Load the Floating Ruins Upper Tier autosave, slot zero, play time
   001:56:25. Confirm Yes only for that file. Keep F8 Auto walk off and
   Mission cues on. Use F7 to enable Autodetail for the button check.
2. **Before the fight**, press V in the field. Move to Config, Enter.
   From Spherechanges, Down to ATB Mode. From Active press Right for
   Wait. Down to ATB Speed. From Normal press Left for Slow. Down to
   Cursor and keep Default. If settings differ, follow the spoken values
   with Left and Right. Backspace out. Reopen to check Wait and Slow.
   Wait protects time in a submenu or target list. ATB still runs on
   the first command row. An action in progress may finish.
3. From All use Shift+Right Bracket twice for Event. Use Grave, P and
   Backslash. Follow Jump point, Climb point and Drop point. Hold X before
   Up+Right for the diagonal crossings. Follow Paine ledge, Stairs, Foot
   of stairs, Exit then Elevator room, Event then Elevator controls.
   Choose “Start the elevator.” Take Base drops 1–5 without X.
4. Hold X for jumps 6 and 7 and climbs 8–13. Release movement and X after
   each landing and press Grave. On the small landing expect “Base jump 7”.
   If already beyond it, expect “Base jump 7 crossed. Base climb 8”.
   After the climb 9 arrival, expect “Base climb 10” on the new terrace.
   “To Base climb 10. Finish this climb” means the current edge still needs
   X and the spoken direction. If already at 11, listen for “Base climb 10
   crossed” first. Likewise for 11 on a direct move to 12. Follow only the
   last direction. P repeats the current objective. On a slip press Shift+M
   before moving, then Grave and Backslash. Check “Return to Base climb 9”.
   Rescan after any battle. Continue to Eastern passage if necessary.

### Leblanc

The [save and encounter evidence](ffx2-addresses.md#december-16-x-2-round-24)
supports this plan. A win still needs a live check.

1. **Logos first, Leblanc second, Ormi last.** Logos has 100 HP, no
   defense and the fastest double shots. Leblanc has 120 HP and uses
   Sonic Fan on the party. Love Tap can speed up its target. Keep
   attacking the same enemy until KO or removal from the target list.
   Ormi has 130 HP and 72 defense. Never assume the cursor starts on
   the desired enemy. Up and Down cycle targets. Confirm the spoken name.
2. Act on “Rikku. Attack”. A “ready” cue can belong to someone else.
   Enter immediately. If the target is Ormi, move to Logos.
   Confirm once. Open a target or skill list promptly on each turn.
   Use T to check the command owner and Shift+H for party health
   inside the list. Avoid long pauses on Attack. Round 24 spent
   36 seconds on Rikku's first command alone.
3. On “Paine. Attack”, move Down past Sentinel to Swordplay, Enter.
   Choose Flametongue, Enter, target the same enemy and Enter. Against
   Ormi use Swordplay, Power Break first to reduce incoming damage,
   then Flametongue. Both cost 4 MP. With 22 MP budget five skills
   total. Use Attack when short or if the skill is unavailable.
4. On “Yuna. Attack”, Down to Trigger Happy. Expect “Press D repeatedly
   during allotted time for multiple hits.” Use the announced key if
   rebound. Enter, choose the focus enemy and confirm once. Immediately
   tap and release D rapidly during the firing window. Stop at the end
   of the burst or the next command. Do not repeat Enter. Use Attack
   if rapid tapping is impractical. A missing button or stale key fails
   this check. F11 repeats full help with Autodetail off.
5. Rikku attacks twice or heals. Check Shift+H after Sonic Fan. As a
   conservative rule, heal Yuna near 90 HP and either other ally near
   120 HP. Use the next actor if someone is in danger. Backspace out of
   target selection if needed. From Rikku's Attack, Down through Steal
   and Flimflam to Item. From Yuna's Attack, Down through Trigger Happy
   to Item. On Paine's turn move to Item by name. Enter Item, choose
   “Potion, 41” initially, Enter, move to the injured ally and confirm
   their name and HP. A Potion restores 200 HP. The next row starts at
   “Hi-Potion, 1”. For a KO move on to “Phoenix Down, 6”, Enter,
   select the fallen ally at zero HP and confirm. Follow with a Potion
   if needed. Counts may decrease. Do not rely on row numbers.
6. Listen for damage followed by one KO per lethal hit, including a
   fallen enemy. A KO without a displayed number can stand alone. If
   defeated, stop all input on “Game over.” Do not advance the title.
   Record any delay while the target list was open and the last command.

### After victory

Dismiss “Outrun the Leblanc Syndicate!” Listen for “Mission timer” with
the remaining time. Press T twice several seconds apart while moving.
Follow Race jump, Race drop, Race climb, Entrance jump and Ruins doorway.
Continue [Floating Ruins steps 7 onward](#floating-ruins-mission). Record
urgency cues, Jump prompts, timer retirement and any blocked step. Stop on
an unknown prompt. Restore starting settings and verify preserved saves.

## Round 24

Use the experimental build with English speech. Preserve saves and the
starting settings. Record key times, native output and screen-reader
speech separately. Use one Confirm per spoken choice. Do not save.

1. Load the preserved Floating Ruins Upper Tier autosave. Leave Auto walk
   off. In F8, Navigation audio, check Mission cues. Select Event with
   Shift and the bracket keys. Follow P and Backslash to Jump point.
   Dismiss Jumping Tutorial. Hold X before moving Up and Right on the
   round 23 approach. Release movement and X on landing.
2. Press Grave once about two to three seconds after landing. Expect the
   Event count and Climb point, “Field navigation unavailable.” or
   “Field changed. Scan again.” Record silence or an old Jump point.
   After a refusal, try Backslash once. It may ask for a selection.
   Rescan after control returns and check Climb point with P.
3. Follow [Floating Ruins](#floating-ruins-mission) through the elevator
   and Base. On a slip, use Shift+M before moving. Record the position,
   Grave and Backslash. Release movement after each climb and rescan,
   especially after 10. Follow the current landing if it already says 12.
   Repeat after a random battle if one occurs.
4. At Leblanc, listen for the command owner or press T. Round 23 lost
   with Attack alone. Focus one enemy at a time. Use Shift+H to check the
   party and Item, Potion on an injured ally when available. Use Phoenix
   Down for a fallen ally if stocked. Confirm only the intended target.
   On a lethal hit, expect the target's damage then one KO for that
   target. Check both sides when possible. A KO without a number can
   stand alone. Stop input immediately on defeat. Check “Game over.”
   once and leave the title alone.
5. Only after victory, dismiss the race objective. Listen for the timer,
   check T twice while moving and follow the race steps in
   [Floating Ruins](#floating-ruins-mission). Record Mission cues,
   contextual Jump prompts and timer retirement. Stop on an unknown
   prompt. Restore the starting settings after the check.

## Round 23

Use the experimental build and record key times, native output and screen-reader
speech separately. Note the starting Auto walk setting and restore it afterward.
Preserve the autosave before a room transition. Do not save or change system settings.

1. Load `ffx2_001` on Celsius Bridge. Press V then Escape. Expect System
   menu opened or the first focus, Resume. Down should read System settings.
   Up should return to Resume. Press Enter only on confirmed Resume. Expect
   System menu closed once. If focus is silent, use Escape to return and
   record the last line and time. Leave the native menu with Backspace.
2. With Auto walk off, use Grave and brackets for Brother. Check P and
   Backslash while approaching, immediately after a camera cut and while
   close. Expect a route, bearing with facing or turn instruction, or a
   reason. Turn toward Brother, repeat Backslash and press Enter promptly.
   Record any disagreement between speech and the resulting interaction.
3. Finish dialogue. Select Elevator from the pilot pad. Use F8, Navigation,
   to turn Auto walk on. Close F8 and press Backslash once. Keep movement
   neutral. Expect the scripted exit, a fresh route and arrival without a
   second request. Capture any stop before trying again. Check that a
   movement tap cancels a separate walk. Visit Engine Room. Use brackets
   and P for all four unopened chests. Expect near and far pairs, each
   left and right from the elevator. No chest needs opening.
4. Load the preserved `ffx2_000` Floating Ruins Upper Tier autosave.
   Turn Auto walk off. Follow [the mission steps](#floating-ruins-mission)
   through the Base climb 9 area. Check the jump hint, recovery and
   renewed Event scan after any battle. Stop after confirming onward
   guidance. No race result or deliberate defeat is required.

If a check fails, retain the last destination, P reading, key time and next
response. If safe in the field, use Shift+M for position. Live speech onset,
actual key sampling, landings and gameplay progression need this retest.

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

### Celsius and Upper Tier

Use experimental main-story navigation and field text. Start in All with
Clock directions off. Distances vary with position. Examples assume Menu
indexing is on. Omit the final position and count when it is off.

1. On the Bridge, press grave and browse with right bracket. Expect
   “Save Sphere, 7.9 steps south, 1 of 7” near the starting point. P reads
   “Save Sphere: 7.9 steps south”. Select Shinra and talk. Advance the
   greeting. Move from Creature Creator! to Shinra’s Guide to Everything
   before confirming. Expect the current guide row, then one row per move. Choose
   Done to return. Later chapters may add CommSphere Network.
2. Take the elevator to Cabin. Talk to Barkeep and advance to The Gullstore.
   Move down to Rest, then down to Nothing, thanks. Pet Shop may intervene.
   Choose the exit to avoid changing progress. On a separate save where
   resting is intended, confirm Rest and listen for “Shleep tight.” Check
   that the old menu stays silent. If O’aka has joined, browse the NPCs
   and check his name independently of his debt amount.
3. Take the elevator to Engine Room. With four unopened chests, Shift plus
   right bracket four times from All should give “category: Treasure Chest, 4”.
   Use P on each. Expect near left, near right, far left and far right
   from the elevator. Their contents must stay private. Return to All.
4. From an Upper Tier save, advance the arrival dialogue until field
   control returns. Expect six unopened chests in Treasure Chest at the
   start of the mission. The nearby first row in All should say “Treasure
   Chest, 6.8 steps northwest, 1 of 10”. Check that the two Save Sphere
   entries still have their own category. No jump or interaction is needed.

Record wrong or missing names, stale focus, repeated speech, delay and the
current chapter. For an unexpected fallback, retain the exact spoken number
and room so its active script, local, callback and model can be checked.

## Navigation audio and battle return

Use the experimental main story with stereo sound. Note the original settings.

1. On Dock 2, press F8. Use arrows and Enter to open Navigation audio.
   Try Preview beacon and Preview wall tones with Enter. Expect a ping on
   the right, then tones ahead, left, right and behind. Enable Wall tones
   and Arrival sound. Close with F8. Press F6 until “Audio beacon: On.”
2. With Auto walk off, press grave, then brackets to select Moogle.
   P repeats the distance. Follow the ping toward each turn. Expect lower
   pitch behind, faster pings nearby, and a side tone near a boundary.
   Enter range. Expect one arrival line and one chime. Turn F6 off.
   Wall tones should remain. A control loss or room change must silence both.
3. Turn F6 on. Enable Auto walk in F8 under Navigation. Select a talk
   destination and press Backslash. Expect “Auto walk” and one “Arrived.”
   with a chime after settling. Confirm interaction manually. A second
   Backslash while walking should stop it immediately.
   On Celsius – Bridge near the elevator, press grave, then right bracket
   until Brother. Press P to check the starting distance, about 20 steps.
   Press Backslash once and leave movement neutral. Expect one “Arrived.”
   and one chime at the pilot pad, even if the script still holds control.
   Listen for duplicates or restarted movement when control returns. Press
   P again and record the distance, previously 4.5 steps north. The pad does
   not guarantee talk range. Leave Enter alone. Record the controller state,
   field age, distance, site, source and the four hexadecimal talk fields
   (`talk-state`, `flags36`, `aa`, `ab`) from the pilot pad arrival log.
   `source=player-worker` confirms that the controlled actor slot was null.
   If the walk stops, keep the `FFX-2 pilot pad declined` reason and the
   full stop line, including the pilot flag. Record any missing line.
   Separately use a Gagazet save before the jumping tutorial. In Floating
   Ruins – Upper Tier select the reachable Save Sphere and press Backslash.
   Expect “Auto walk stopped: player control disabled” around the 600 ms
   deadline, then the tutorial. Expect room 179 and `pilot=0` in the stop
   log. No pilot diagnostic, arrival, chime or automatic restart.
4. Later, in a field with random encounters, start a longer walk. Finish
   a battle and leave movement neutral. Expect silence during battle and a
   new route to the same target after one second of steady field control.
   Repeat while moving manually on return. Expect no restart. A different
   room, missing target or disabled Auto walk must also prevent a restart.
   The scripted Dock 3 encounter may change rooms and cannot prove recovery.
5. Restore the original settings. Report the room, selected target, keys,
   speech, timing and any missing, repeated or persistent sound.

## Floating Ruins mission

Round 21, English main story, experimental build only. Round 20 passed
the three tutorials. Prioritize the gap jump and onward route. Use an authorized
test installation and backup. **Never save, overwrite, warp or edit progress.**
There is no Base autosave. A restart repeats the approach from Upper Tier.
Stop at any unsafe or unidentified prompt. Keep the session time limit.

1. Choose Final Fantasy X-2. After “FFX-2 screen reader loaded”, choose
   Load Game and the Autosave, Floating Ruins - Upper Tier, play time
   001:56:25 (`ffx2_000`, starting hash prefix `7007b81e`). Enter, listen
   for “Load this file? Yes. No” and “Yes”, then Enter. Expect “Sacred
   Mt. Gagazet. Silent guardian of Zanarkand, city of the dead.” Advance
   each line with Enter through “Yuna You got it!” and the room name.
2. Leave Auto walk off. Use Grave to rescan when control returns, after
   each landing and after scenes. From All use Shift+Right Bracket once
   for Exit, twice for Event. From Event use Shift+Left Bracket for Exit.
   Use the opposite combination to get back to Event. Categories persist.
   Select with unshifted brackets. Expect **one current approach** in its
   named category. Other actors and total counts can vary. P repeats
   bearing and distance. Backslash reads the route to the approach. Follow
   its first segment with the arrow keys, then recheck when the camera
   turns. At a rim use P and keep moving through the edge. Use the spoken
   action binding (X in round 19). Hold it **before** moving for jumps and
   climbs. Release it for drops. Release movement on landing, during scenes
   and when a page opens. There is no automatic jump or jump-window tone.
3. Up reached Jumping Tutorial last time. Enter, then hold X and move
   Up for Jump point. Right reached Climbing Tutorial. Enter, then X
   with Up+Right reached the upper walkway. Follow the current bearing
   if the camera differs. Dismiss Jumping Tutorial 2. Expect “Drop
   point. Hold X with Up and Right to jump across. Release X for the chest”.
4. Follow Backslash to the turn. Press P again. On the round 22 approach,
   hold X and press Up and Right together. Right alone missed the jump.
   Listen for Gap jump. The route ends at takeoff. Keep moving to jump.
   The high edge is near Y -0.15, Z 50. The opposite side starts at Z 80.
   - If below, expect “Return climb. Hold X on approach”. At the old
     chest blockage expect “1.6 steps west” and Backslash “2 west” with
     that camera. Hold X and move Left away from the chest. Near Y 29.7,
     Z 50 expect “Return climb. Hold X and move west”. Keep moving until
     on top. Stop, rescan and reverse for Gap jump. Opening the chest
     is optional. Use the fresh directions if the camera turns.
   - Expect Event “Paine ledge” if the scene has not already started.
     Cross it. Listen for “We’re not getting across this way” and “Let’s
     find another route”. Follow Event “Stairs” then “Foot of stairs”.
     At the bottom select Exit “Elevator room”. Cross the line, advance
     “A dead end” and “Think this machina still works?” Go to Event
     “Elevator controls” if necessary. Face the mechanism and press Enter
     once if needed. Wait for speech before pressing Enter again.
5. Expect “Elevator Controls” and “Start the elevator.” Down should say
   “Never mind.” Up returns to “Start the elevator.” Confirm that choice.
   The intervening empty page has no spoken text. Listen for “I wonder how
   safe this is”, the stopped elevator, Brother and “Floating Ruins -
   Base”. This branch does not require Action Command Tutorial here.
   Plain T should give no race time yet. Ignore Save Spheres.
6. Stay in Event. Follow “Base drop 1” through “Base drop 5” without X,
   “Base jump 6” and “Base jump 7” with X, then “Base climb 8” through
   “Base climb 13” with X. Check the number after every landing. Do not
   use a fixed compass direction. If you slip from climb 9, press Grave.
   Expect “Return to Base climb 9” on the lower terrace. Follow Backslash
   to the wall. Near X 211, Z 84, holding X with Up and Right recovered
   in round 22. Rescan after landing or after a random battle. Expect
   climb 9 or the current later climb. Continue through “Eastern passage”
   if the Leblanc scene has not already started.
   Follow dialogue and finish the encounter. Expect “Mission time.”
   and “Outrun the Leblanc Syndicate!” here, well after the elevator.
7. Dismiss the objective. Expect “Mission timer. 6 minutes remaining.”
   or the first sampled time. Press plain T twice several seconds apart
   while proceeding. Expect remaining minutes and seconds. Automatic marks
   are 5, 4, 3, 2 and 1 minute, then 30, 10 and 5 seconds if reached.
   Do not wait for expiry. If it happens, expect “Mission timer. Time's
   up.” after the last fraction. There should be no per-second reading,
   raw duplicate or guessed result. In battle T reviews battle. Check
   resumption when the field clock returns.
8. In Event follow “Race jump”, “Race drop”, “Race climb”, “Entrance
   jump” and “Ruins doorway”. After its scene select Exit “Ruins
   interior”. Resume Event and check T inside. Use “Hall climb”, “First
   switch climb”, “Mysterious switch 1”. Face the switch, Enter, listen
   for “Mysterious Switch” and confirm “Touch it.” Return via “First
   switch drop”. Repeat with “Second switch climb”, “Mysterious switch
   2” and “Second switch drop”. An activated switch may say “Switch
   already activated.”
9. Hold X for Event “Passage jump”. If down in the pit, follow “Passage
   return climb” back to the near rim and retry. On the far side expect
   “Pillar jump 1” through “Pillar jump 3”, then “Exit climb”. Select
   Exit “Far doorway”. If still inside, use Event “Gallery jump 1”,
   “Gallery side climb” only if on the lower landing, “Gallery jump 2”,
   “Gallery jump 3”, “Gallery drop” and “Gallery climb 1” through
   “Gallery climb 3”. Take Exit “Outer walkway”.
10. Back outside use Event “Outer walkway” if the scene is pending.
    Follow “Jump command”, “Tower climb 1” through “Tower climb 3” and
    “Second jump command”. Check any contextual “X Jump” when offered.
    Cross “End of race”. Plain T should stop reporting the clock.
    Follow “Upper jump” and “Summit climb 1” through “Summit climb 3”.
    Cross “Upper landing” if offered. Continue “Summit climb 4” through
    “Summit climb 7”. Take Exit “Summit path” or Event “Summit approach”
    according to the result. A scene may move Yuna before a rescan.
11. Follow the story and battle on the summit path. If field control
    returns before the transfer, take Exit “Summit”. Listen for dialogue
    such as “Found it!” and one “Mission complete.” at the graphic.
    Do not confirm a save. End without saving and leave restoration to
    the authorized session owner.

On failure, record M for location, Shift+M for position and heading, the
last working target, category, Grave, P and Backslash results, held keys,
delay and surrounding speech. Report which later checks are blocked. Do
not keep walking blindly if a crossing fails repeatedly. See the
[static evidence and pending reads](ffx2-addresses.md#floating-ruins-mission).

## Mission cues and Duty Calls

Use an authorized English main-story test installation with the field
experiment enabled. Never save, warp or edit progress. Stop at an unsafe
prompt. These are pending checks. The second check needs its own save.

1. Start with the [Floating Ruins save and route](#floating-ruins-mission).
   Check F8, Navigation audio, immediately after Arrival volume for
   “Mission cues: On”. Expect “Mission time.” and, if observed at start,
   “Mission timer. 6 minutes remaining.” T gives the current time with
   no beep. If reached, expect rising tones with “Mission timer. 30
   seconds remaining.”, then 10 and 5 seconds. Do not wait deliberately.
   A natural expiry should give one low tone and “Mission timer. Time's
   up.” Each later contextual “X Jump” opening should have one high
   tone. Substitute the current binding. No beep is expected for the
   first gap. Confirm one “Mission complete.” at the summit.
2. Use a Chapter 2 save after obtaining three uniforms, before entering
   the boss's chamber in Chateau Leblanc. From Guadosalam enter the
   chateau, take the living-room briefing and go upstairs to room 88.
   Expect the native “Duty Calls” objective. When the controls open,
   expect one tone and, with Enter bound, “Duty Calls. Reach 32 in 15
   rounds. Hold a direction or release for center. Enter to massage.
   Center. Round 0 of 15. Satisfaction 0 of 32.” The action label can
   change. Missing labels should use “Confirm”. No raw duplicate counter.
3. Hold each cardinal and diagonal direction, then release. Expect one
   name per change, such as “Up left.”, “Right.” and “Center.” Change
   direction rapidly and press T. Expect the current spot, round and
   satisfaction once, without a tone. No solution should be spoken.
4. Confirm each selection and follow the reactions. A five-point first
   round should give a higher tone and “Round 1 of 15. Satisfaction 5
   of 32.” A miss next should give a low tone and “Round 2 of 15.
   Satisfaction 5 of 32.” Other outcomes must use the actual totals.
   A natural failure should end with one low tone and “Target missed.”
   Check the retry starts again at zero. A score of exactly 32 should
   give one high tone and “Round 15 of 15. Satisfaction 32 of 32.
   Target reached.” Higher scores must say the actual number.
5. Confirm T stops reporting the score after closure. If a retry is
   available, set Mission cues to Off. Expect the same speech in silence
   from the timing voice. Restore the previous setting. Record the save,
   room, input device, selected direction, concurrent speech, timing and
   first missing or repeated line. Note any blocked later checks.

See [bindings and pending reads](ffx2-minigames.md#remaining-live-evidence).

## Last Mission (FFX-2 enabled builds)

42. Mode log line. Start the main game, load a save, then quit. Start Last
    Mission from the launcher, load or start a file, then quit. Expect one
    line per run in the mod log: `FFX-2 mode: main game`, then `FFX-2 mode: Last
    Mission`. Report any other mode line or none.

With the experimental build, continue in this order. Use normal progression and a disposable save slot. Record the action, exact words, missing or repeated lines and noticeable delays.

1. Open Last Mission Load. Move between populated rows. Expect the displayed slot, floor, level and play time. Listen for the separate count out of 100. Reopen the list and confirm the current row returns. On Save, listen for the game's new-save label. Recheck a main-story save for unchanged wording and no added count.
2. Start or load a dungeon. Listen for the opening scene, a tutorial and its choices. Move the choice cursor once. Expect just the new choice. Ride the elevator from floor 1 to 2. Expect the game's name once per whole floor. Half and secret floor names await confirmation.
3. Press grave to scan explored cells. Use right and left bracket to browse, Shift with either bracket to change category, and P to repeat distance. One straight cell is one step. Walk and repeat P. Check that distance updates. On a busy floor, press next three times quickly and listen for the final row. Expect “unknown” for unverified bearings. Report stale rows or any hidden trap. Trap reveal, facing and wall routes await verification.
4. Take damage, heal and gain a level. Expect each changed value once, for example “HP 19/60” and “Level 7. HP 19/61”. An unchanged attack should stay quiet. Ability, Equip, Job, result and dungeon-menu cursor speech require additional bindings.

Offline limits and static instruction evidence:
[addresses](ffx2-addresses.md). The code owner resolves pointers, callbacks,
thread ownership and remaining bindings; gameplay feedback requires no code review.

## Chapter 4 field navigation

Follow the [nonvisual test order](ffx2-chapter4-gaps.md#nonvisual-test-order).
Keep saves before the network, landing and show. Check Buddy before and
after the fourth connection, Luca broadcasts, Mi'ihen camera switches,
both Moonflow banks, rehearsal, the Fiend Haunt battle and the return
through Maechen, Leblanc and Shinra.

## Chapter 5 and the ending

Follow the [Chapter 5 test order](ffx2-chapter5-gaps.md#nonvisual-test-order).
Keep separate saves before leaving the Celsius and before the final passage.
Check the available holes, Abyss return, optional episodes, keyboards,
pedestals, final approaches and ending prompts. Record the first missing
or stale announcement, input, location and delay.

## Required story checks

Use separate English story saves with experimental field text and navigation.
Keep Mission cues on under F8, Navigation audio. Check keyboard and pad.
After each transition rescan with Grave. Approach named controls manually.

1. After the [Floating Ruins race](#mission-cues-and-duty-calls),
   check Besaid with partial and complete clues. Listen for each missing
   place. Move between matching digits, edit zeros, submit a wrong code,
   then the collected code. Verify Zanarkand's last reply and Kilika's
   repeat challenge. A wrong answer may lead to battle.
2. Push the musicians into the lift, then obtain the three uniforms.
   Complete [Duty Calls](#mission-cues-and-duty-calls). Check every
   override, the manual door, three blue locks, Signal and
   Stop. A tone marks the displayed action, never a safe landing.
3. Save before Kilika. Practice first. Compare T while waiting and
   the high run cue. Use the displayed action on “Run now.” Check a
   miss, exit practice and try the real run. Check the blue flame route,
   lift directions and Djose current after a working switch.
4. At the Network, move quickly and press T. Confirm Besaid, Kilika
   Port, Youth League and Bevelle before returning to Buddy. Find Tobli,
   rehearse and compare the two beat tones, score and concert departure.
5. Save before the Heart. Follow the available islands and read the
   fragments. On each keyboard compare T, pitch, Play, Back and a wrong
   sequence before retrying. Check the actual barrier, pedestal reset
   and exit to 246. Never assume a battle bypass.

Repeat a cue with Mission cues off. Speech should remain. Stop at the
first misleading, silent or late action. Record room, preceding action,
binding, expected and actual feedback and delay. Offline fixtures cannot
establish NVDA output, physical reachability or a complete playthrough.

## Optional activity checks

Use the experimental build and an existing save before each activity.
The [inventory and save requirements](ffx2-minigames.md#optional-activities)
give the locations and the separate developer probe procedure. No memory
inspection is needed for these gameplay checks.

1. Start with Sphere Break practice. Choose four coins. Move, reverse,
   confirm one and press T. Expect the current coin, core, sum, next
   multiples, turn, quota and time. Try an empty position, two similar
   coins, echoes, failure and a rematch before risking the tournament.
2. At Bikanel, start the tutorial dig and press T. Expect the current
   remaining time, then a cue around 30, 10 and 5 seconds and at zero.
   A timer cannot guide the return to the hover. Report the first point
   where the missing bearing prevents play. Compare the Passage of Sand
   and a duel only after meeting the appropriate mothers.
3. Try the first calibration tower before a harder pair or memory tower.
   Listen for the current bound control. T gives hits and misses.
   Try Beclem's course, then T for time, HP, ammo and score. Check a
   miss, damage, refill, completion or timeout and normal temple entry.
   Stop if the feedback leaves too little time to act.
4. With a save before spending credits, try 0000 cancel and a wager
   in each unlocked Calm Lands game. Check the ticket total or credit
   balance, then the available timer, hits or weight and calls. Report
   any missing position or reveal separately from a wrong number.
   Check Clasko's count, recruitment, ranch and dispatch when unlocked.
5. Check the optional Besaid lock, Mi'ihen pursuit and rescue, Machina
   standings, Luca handouts and ticket sales. Follow the regional list
   for the hunts, publicity, marriage, investigation, arena, Blitzball,
   dungeons and Episode outcomes. Keep saves before branch choices.

Repeat a timed action after turning off Mission cues under F8, Navigation
audio. Speech should remain. Cancel, retry and enter a battle. Expect no
old prompt and no field takeover of battle T. Report the chapter, save
progress, last action, heard line, expected information and delay at the
first blocker. The archive and simulated windows cannot establish live
speech, timing, reveal boundaries or independent completion.

## Shared installation

These checks need an authorized installation of the basic X-2 build.
Offline fixtures use synthetic game files. They cannot verify Steam launch,
spoken output, hardware timing or the real folder's permissions.

1. Close both games and the launcher. Check that setup lists the shared HD
   Remaster folder once. Use Browse to select it again. Stop on a different
   path, a failed stock check or an unexpected loader warning.
2. Install once. Start the screen reader and launch FFX through Steam.
   Check title speech and F8. Quit, choose Final Fantasy X-2 and check
   startup, New Game, Load Game, F11 and F8. Basic Load slots are silent.
   Cancel without saving. Use an existing main-story session for the
   [top-menu Autodetail checks](#autodetail-and-f11). Restore the preference.
3. With both games closed, reinstall. Check preserved settings and both
   launches. When removal is intended, verify the shared Uninstall warning
   and default No. After confirmed removal check the original launcher,
   any prior loader and both games. Report wrong paths, missing speech,
   changed settings, input stalls or stale lines with the action and delay.
