# X-2 Chapter 5 field navigation

P2.9 covers English main-story fields in experimental navigation. The browser
names a currently enabled approach. Its presence cannot establish access,
mission success, reward contents, puzzle order or a particular ending.
**Speech-only completion and live timing remain open.**

## Reproduce the offline checks

- Run `python -B src/native/tests/ffx2_chapter5_replay.py "<game>\data\FFX2_Data.vbf"`.
  The [archive replay](../src/native/tests/ffx2_chapter5_replay.py) reads
  the installed 17,867,755,892-byte archive with the [existing parsers and
  room conventions](ffx2-chapter1-gaps.md#evidence-and-limits). No launch,
  live memory, tester logs, deployment or extracted assets are required.
- The sweep adds bindings in 77 scripts. With the five descent fields,
  shared story areas, ending and Mission Select the replay reads 97 scripts.
  Ten have no separate English bank. The other 87 provide 8,506 primary
  records, including 627 with choice row zero and 23 with directional
  artwork. Clock markers occur in `bika0600` page 14, `mihn0400` page 2
  and `mihn0600` page 4. Only `nagi0000` pages 335, 340 and 382 contain
  the four-digit marker. Shared banks cover several chapters. A record
  alone gives no evidence of current visibility.
- [160 crossings](../src/native/ffx2_chapter5_triggers.inc) include 55
  exits and 105 events. Entry 4 serves 27 type 2 lines and 12 type 3
  rectangles. Entry 2 serves 61 type 5 lines and 60 type 6 rectangles,
  including 16 monitored exits. The replay follows both direct transfers
  and requests to other workers. Numbers below are decimal. For example,
  `18:5` means local worker 18, entry 5. Room numbers and area dictionary
  indices are separate.
- [145 type 3 controls](../src/native/ffx2_chapter5_controls.inc) include
  55 Talk boxes, 24 crossings, 29 inside actions and 37 enter actions.
  The [existing channel and geometry rules](ffx2-chapter2-gaps.md#player-rectangles)
  apply. Inside actions still require enabled inside and enter channels.
  A script can have an empty enter body. Verify both flags and actual
  visibility for these boxes. A rectangle gives manual directions.
- [56 reward chests](../src/native/ffx2_chapter5_chests.inc) require model
  f002, Talk entry 2, motion 501B and reward 015B. Setup uses entry 9 on
  the Road to the Farplane, entry 10 for New Cave local 15 and entry 0
  elsewhere. Other chests with encounter or paired actions remain Events.
  [323 model bindings](../src/native/ffx2_chapter5_actors.inc) cover 274
  other Talk locals. Active party, shop and speaker names take priority.
  Numbered labels distinguish local targets within a script. They do not
  specify order, a game wall ID, cleared floors or current progress.
- Run `src\native\tests\run_tests.bat --ffx2-navigation`. The [native
  fixture](../src/native/tests/ffx2_chapter5_fixture.inc) exercises the same
  capture and preparation owners as [Chapter 3](ffx2-chapter3-gaps.md).
  Cases cover changed scripts and callbacks, inactive channels, nonplayer
  monitors, malformed rectangles, categories, alternate models and speaker
  precedence. No new game-thread scans, native pointer transfers, workers,
  key bindings or minigame inputs were added.

The December 16 offline navigation fixture measured request to prepared
speech across the shared navigation code. A route took 1.233 ms cold,
4.332 ms warm and 1.751 ms with 500 workers and 2,048 faces. A named
list took 0.417 ms cold, 0.240 ms warm and 1.569 ms with 500 slots and
127 actors. Four rapid list requests took 1.830 ms to capture, 2.707 ms
to first output and 8.874 ms to last output. Moving NPC total time and
data age including queue wait ranged from 10.408 to 21.725 ms across
cold, warm, rapid and 2,048-face cases. These figures exclude live game
timing and audible speech.

## Required route and ending

### Celsius and the five approaches

`hiku2904` 8 n063 requests Shinra's `18:3`. Lines 39 and 40 request
`18:2` and `18:10`. Keep the existing elevator at 42 and the separate
Mission Select reader. Worker 3 entries 23 and 25 request `18:4` and
`18:5`. Pages 7–8 and 18–19 hold alternate lists. Page 17 precedes
the shortcut to Farplane Abyss 222. The other options lead to the following
rooms. Each destination's story entry can transfer to 221.

- Besaid 140 uses `bsyt0600` 7:1.
- Kilika 80 uses `klyt1200` 5:1.
- Djose 56 uses `djyt0900` 9:1.
- Bevelle 213 uses `stbv0500` 28:1.
- Calm Lands 104 uses `nagi0600` 7:1.

**Open.** From a save before departure, verify the active Bridge conversation,
available holes, each label, cancel, confirmation and landing. Check the
Gorge option with and without prior access. Test the shortcut after returning.
The flight handoffs are story entries. The browser does not add a fictitious
Talk actor or drop point for a transfer initiated during a scene.

### Road to the Farplane and Abyss

- **221, `ikai0900`.** Locals 64–77 share the flame callbacks and page
  22. Boxes 78–80 call worker 51 entries 6–8 for the encounters. Box 81
  leads to 222. Locals 82–84 offer stepping stones via page 28 and
  `63:6`. Choices are on 29–31. Distinct monitored approaches cover
  island crossings 85–92, platforms 93–102, chest mechanisms 103–106
  and passages 163–169. Chest 14 changes all four mechanism workers.
  **Open.** Compare starts, island choices, decline, actual displacement,
  repeated flame contact, encounter returns and chest changes. Check
  overlapping floors and forced movement. Do not treat the short callbacks
  at 107–161 as independent travel commands.
- **222, `ikai1000`.** Local 26 calls `19:11`. Check Leblanc 11,
  Logos 12 and Ormi 13 and the shop or information choice on page 60.
  The portal at 27 requests `19:13` and can lead to 245. Page 69 asks
  whether to proceed. **Open.** Verify the save sphere, airship return,
  declining the portal, re-entry and withdrawal of earlier scene targets.
  Checked live on 2026-12-27 with a test save (story 5200, teleport
  to 222). The room is announced as "Farplane Abyss". It lists five
  targets: Save Sphere, Ormi, Logos, Leblanc and Heart of the Farplane.
  Auto walk reaches Leblanc. Her choice reads "Got any information?",
  "Can we buy something off you?" and "Nothing!". The shop reads each
  item with price, owned count and help. The information line is read
  in full. Walking into the portal reads "Continue onward?" with Yes
  and No. Choosing No returns field control. The airship return and
  the later story branches were not checked.

### Heart of the Farplane and Vegnagun

- **245, `wegn0000`.** Local 17 m267 offers the survey on page 0.
  Check pan, return and reset separately. Chests 19–21 and the save sphere
  use ordinary Talk. Exit 218 leads to 222. Exit 219 and the approach at
  279 through `116:10` can lead to 246.
- **Keyboards.** Locals 202, 209 and 217 use Talk and choice call 013B
  for page 10. They request workers 117, 121 and 126 at entry 2.
  Pages 17, 19 and 20 give the required note count. Page 18 is the
  control legend. Fragment boxes 201, 206–208 and 210–212 show pages
  9 and 11–16. **Open.** Confirm current note, accidentals, play, back,
  wrong note, retry and barrier movement. The label identifies the
  keyboard. It cannot prove dynamic note focus or entered notes.
- **Heights.** Enter boxes 176, 178, 182, 188, 192, 195 and 199 have
  pages 2–8. The other boxes in 172–199 connect the approaches. Worker
  `169:2` gives page 57. Worker `162:2` has the extending sequence.
  **Open.** Check jumps, drops, reset, ordered inputs, encounters and
  any alternate passage using the [route-dependent checks](ffx2-minigames.md#chapter-5).
  No solution, automatic input or assertion that a battle opens a barrier.
- **246, `wegn0100`.** Local 68 returns to 245. Check Ormi 22, Logos
  24 and approaches 69 and 71–74. They request worker 56 at entries
  3, 12, 14, 16 and 17 respectively. Worker 56 later has transfers
  to 292 and 306. **Open.** Keep a save before the final approach.
  Check which lines still offer a return, all battle transitions,
  dialogue and result speech, party changes and the return of movement.

### Post-Vegnagun scenes

`wegn0200`, `wegn0300` and `end0100` have no type 2, 3, 5 or 6
crossings. The first has placeholder messages. The second has the final
dialogue and a transfer to 343 at `18:6`. The ending also reuses
`ikai1000` with a different story state. Its page 1 holds the response
choice. In `end0100`, the two f013 performers at 4 and 5 receive explicit
entry 2 requests from `7:3`. The scene also requests workers 9 and 10
for dialogue. No evidence identifies those props as player destinations.

**Open.** Check each available ending branch, optional whistle timing,
the response prompt, credits, post-credits dialogue and return to the
title or clear-data prompt. A missing optional scene may reflect earlier
story choices. Record the save's progression and actual input. Verify
whether any segment grants movement and whether stale 222 targets withdraw.

## Episode visits and optional routes

Each item below needs gameplay evidence. Shared paths, lifts, chests and
named characters retain their [Chapter 1](ffx2-chapter1-gaps.md),
[Chapter 2](ffx2-chapter2-gaps.md) and [Chapter 3](ffx2-chapter3-gaps.md)
bindings. Keep a save before finishing an episode. Some branches depend on
the earlier faction, rescues, recruitment, publicity, digging or sphere finds.

- **Besaid.** Check the beach, road and the Aurochs' room against the
  village and house `bsvr0900`. Review Wakka, Lulu, Beclem and Buddy
  when present, the family scenes and return to the ship. Beach local 4
  can change models. Only n095 gets the Beclem fallback. Confirm the
  alternate speaker and active Gauntlet prompt separately.
- **Kilika.** Check the Dock crossing at `ptkl1900` 75 through `68:7`
  to 183, the second route at 78, the troupe, Dona and Barthello, and
  the residential gate. Check Woods, Pilgrimage Road, Great Hall and the
  temple return. The same n109 model has different names at the Dock
  and in Guadosalam. Verify speaker changes, any boat or camera prompt,
  and each reunion outcome.
- **Luca.** Check the Stadium Entrance, docks, Bridge, Square and
  Outskirts, including the whistle pursuit and the handoff to coached
  Blitzball. Recheck generic crossings `lchb0000` 18 and `lchb0200` 10.
  They have multiple destination calls. Verify the active branch before
  assigning one destination. Match controls, recruitment and return from
  Blitzball need separate evidence.
- **Mi'ihen.** Compare the investigation result and travel agency return
  across prior evidence choices. With the colony unlocked, check Newroad
  South `mihn0400` 97 to room 268. In `mihn0900`, Talk locals 96–127
  request `91:8` and show wall feedback 32–36. Check selection, quantity,
  cancel, feedback and changed passages. Distinguish ordinary chests 5–15
  from encounter chests 17–23. Line 134 and the handoff at 135 can return
  to 37. Check the aftermath at 136 and the way out after an obstruction.
- **Mushroom Rock.** On a League save check the lifts, patrols, HQ
  recruits and tournament. In `kino0100`, 61 calls `30:24` for withdrawal,
  62–65 request `30:25–28`. Test continue, withdraw, each fight and
  the result. Compare the other faction. With the relevant spheres,
  check the Ravine seal `kino1200` 25 via `18:7` to 287. Verify refusal,
  entry, Den of Woe encounter `kino1300` 56 and return at 55 to 196.
- **Djose.** Check the three-machine interaction at `djyt0100` 43,
  Great Hall 42, wages terminal `djyt0400` 1 and the Experiment.
  The challenge at `djyt0800` 6 n064 or n189 shows pages 29 and 3 and
  requests `33:8`. Verify displayed levels, challenge and decline,
  availability of repair items, the repeat fight and exit. Check the
  altar and lift states again on return.
- **Moonflow.** Compare both banks, shoopuf, assistants, Tobli and
  show outcomes with earlier ticket results. The Chapter 4 tables own
  the ten shared Talk targets and five exits here. The Chapter 5 replay
  checks all five transfers separately. The small transit scripts
  `genk0600/0900/1300` contain transfers to 61 or 66 without their own
  English banks. Verify whether control is granted during transit.
- **Guadosalam.** Check the gathering, Tromell, the Guado, musicians
  and Chateau entrance against earlier events. Check the Time Capsule
  and the existing hidden passage control before and after the episode.
  Compare a save without the Guado return. A closed door must not be
  announced as a successful passage.
- **Thunder Plains.** Check the north and south mission offers, active
  towers, post-battle changes and the technician at `kami0300` 3.
  The technician can transfer to 249. In `kami1100`, Talk locals 47–49
  give the gil, battle and code references on pages 93, 112 and 130.
  Locals 50–65 call `40:6` and individual workers 21–36. Page 149
  describes code entry but lacks the ordinary four-digit marker.
  Check actual wall number, both clues, counts, digit focus, corrections,
  submit and failure. Check both chests after opening a wall. Local 15
  has a reward call and 16 has a different paired action. Check the
  encounter at 67 and return to 98 at 66.
- **Macalania.** Check Tromell and the musicians in the woods, the spring
  scenes, lake, agency and both merchant outcomes. Confirm the correct
  troupe member and return path after each scene. Compare prior debt,
  recruitment and Guado choices.
- **Bikanel.** Use the camp Pilot and the existing Nation bindings.
  Check the active mother, last challenge, seal and camp battle result.
  In `bika0300`, 64 leads to 284. In `bika0600`, 53 and 55 return to
  119, 61 can lead to 305 and 65 starts the Passage of Sand sequence.
  Page 15 gives instructions and `51:6` has clock page 14. Check timer
  updates, manual crossings, retreat, chests and return. Confirm when
  the west and east variants `bika1200/1300` are loaded. Both have
  transfers to 234 without separate English banks.
- **Bevelle.** Compare Highbridge and headquarters by faction. Check
  the central lift and Limbo route separately from `bvyt0500` 57 into
  Via Infinito. In `stbv0900`, check the encounters at 31–32, sphere
  at 21, chest at 19, Great Cloister lift 33 including refusal on page
  75, return 34 and descent 35. The five ordinary layouts
  `stbv1000/1100/1200/1300/1400` delegate exits to entries 16:3,
  22:3, 24:3, 25:3 and 31:3 respectively. Check mechanisms, moving
  fiends, blocked drops, current floor, surface return and re-entry.
  Confirm each unlocked Great Cloister and the deepest encounter.
- **Calm Lands.** Check the regular field and `nagi0002` if controllable,
  both publicity outcomes, matchmaking, credits, the gorge and chamber.
  Check Clasko and ranch dispatch. When unlocked, `nagi0800` 72 has a
  direct inside transfer to 258. In `nagi0900`, 40–50 request workers
  23–33 and `35:7`. Check gates, the encounter, chests, chocobo event
  and return at 39 to 212. Verify that no closed gate is treated as open.
- **Gagazet.** Check the mountain gate, Ronso and monument outcomes,
  Trail, Fayth Cluster, cave and summit. Compare the mountain teleporter
  at 24, Trail 10 and cave 14–15, including refusal. Verify the summit
  checkpoint and actual route to Zanarkand. The earlier Battle Blockade
  scripts retain their separate bindings.
- **Zanarkand.** Check Ruins visitors and the tour group at 75,
  Maechen, Isaaru, Dome attendants and the lift. Compare monkey and
  tourist states from the earlier chapters. Check both directions at
  the Gagazet road and whether the short transition scripts allow input.

## Nonvisual test order

1. Load an English Chapter 5 save with experimental navigation. Press M
   for location, Shift+M for position and Grave to rescan. Shift+brackets
   changes category. Brackets browse targets. P gives distance, Backslash
   gives directions and F6 toggles the beacon. Approach boxes manually
   and use the game's current action. Rescan after every battle or transfer.
2. Preserve a Bridge save. Check the flight list, cancel, one descent,
   manual crossings, Abyss save sphere and return. Compare the other
   available starts and shortcut from separate saves.
3. Before committing to the ending, check episode visits. Prioritize
   New Cave codes, Fiend Colony, Via Infinito, Ruin Depths, Den of Woe,
   Cactuar Hollow and the Experiment. Record unmet prerequisites.
4. Save before the Heart. Check survey, fragments, all available keyboards,
   pedestals, battle alternatives, the final passage and each encounter.
   Verify ending input and return of control before reloading.
5. Stop at the first silence, misleading name, wrong floor, missing option,
   stale cue or lost control. Record location, objective, preceding action,
   selected label, expected and actual result, first useful speech and delay.
   Recheck after a fresh scan, a warm repeat and four rapid commands.
   Offline tests cannot prove physical reachability, audible output,
   live timing or an uninterrupted playthrough.
