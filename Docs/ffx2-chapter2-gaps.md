# X-2 Chapter 2 field navigation

December 15, 2026. P2.9, English main story, experimental navigation.
**Speech-only completion remains unverified.** These names identify field
interactions. An enabled approach can still lead to a refusal, encounter or
cutscene. A destination name never certifies a successful transfer.

## Evidence and limits

- The read-only Steam archive was `data/FFX2_Data.vbf` (17,867,755,892 bytes).
  The installed x86 executable had SHA-256
  `6EA7F142F129A43BDAEA7EAABDA4477A9057E60D12FDAE367530C63E9A14CD69`.
  No game launch, attachment, tester logs or deployment.
- Run `python -B src/native/tests/ffx2_chapter2_replay.py "<game>\data\FFX2_Data.vbf"`.
  It reuses the [Chapter 1 event decoder](../src/native/tests/ffx2_chapter1_replay.py)
  and the [same archive members and notation](ffx2-chapter1-gaps.md#evidence-and-limits).
  Room, local, entry and message IDs are decimal. A pair such as `47:14`
  means worker 47, entry 14. PCs within ATEL code and native RVAs are hex.
  Scripts include several story states. Literal transfer calls, return
  entrances and the area dictionary identify likely rooms. A live room
  number alone never selects a name.
- Across 86 scripts, 81 banks contain 7,576 primary English records.
  `lchb0900/1000` and `mtgz0700/1100/1600` have no English bank.
  671 records include choice row zero. Sixteen contain directional
  artwork `0B 40`. Four contain the clock marker `12 E2` in Mi'ihen
  and the Floating Ruins. Three contain the numeric marker `10 53`,
  all in the Calm Lands. Only the active page or selector can establish
  what is currently visible.
- The [crossings](../src/native/ffx2_chapter2_triggers.inc) add 127 exits
  and 116 events. Types 2 and 3 use entry 4 (102 lines and 8 boxes).
  Types 5 and 6 use entry 2 (104 lines and 29 boxes). Seventeen of
  these monitored targets have explicit transfers. The replay checks
  destination calls, event requests, and the guards for the two spring
  approaches and the six towers.
- The [controls](../src/native/ffx2_chapter2_controls.inc) add 35 type 3
  boxes. 28 use Talk, one uses a crossing, four require both inside and
  enter, and two use enter alone. The [actor names](../src/native/ffx2_chapter2_actors.inc)
  add 161 exact type 1, entry 2 model bindings. A captured speaker, shop
  or party identity takes priority. The [chests](../src/native/ffx2_chapter2_chests.inc)
  add 47 f002 Talk targets across 17 ranges. Each has motion call 501B
  and reward call 015B. No item, dialogue result or puzzle solution is
  inferred. Numbers and letters on otherwise identical targets distinguish
  script locals, independent of route order or current progress.
- The [native fixture](../src/native/tests/ffx2_chapter2_fixture.inc)
  exercises capture, revalidation, category, routing and invalid bindings.
  The game owner copies geometry and fixed identities into the existing
  bounded snapshot. The same preparation worker names targets and computes
  routes. No new hook, input injection, polling thread or navigation path.
- The full native fixture measured request through prepared directions
  at 0.405 ms cold, 0.900 ms warm and 1.326 ms with 500 workers and
  2,048 faces. Names took 0.428, 0.257 and 1.472 ms (500 slots, 127
  actors). Four busy requests took 2.748 ms to capture, 3.691 ms to
  first prepared output and 6.580 ms to last. Moving NPC samples
  measured 14.981–42.515 ms total data age including queue time.
  These are synthetic measurements. They exclude audible speech,
  live input latency and mission-specific animation or loading time.

### Player rectangles

The native type dispatch at RVA 0x320cc7 checks state +0x34 bit 0x80.
Its table at 0x320dc0 sends type 6 through 0x320d47 to 0x322390.
At 0x3223aa the geometry starts at worker +0x284, as for type 5.
At 0x3223be geometry +0x28 selects a monitor. 0xffff uses the player's
positions. A specific worker must match the field controller's controlled
worker at +0x0a. Exclude monitors for other actors. Center is XYZ at +0,
height at +0x1c, half width, rotation and half depth at +0x30/34/38.
Reject invalid dimensions and recheck the live shape before use.

Inside state uses bit 0x40 at 0x32273e. Enter at 0x32275d calls channel 5
through 0x32f770. Leave at 0x322778 uses channel 6. The resolver at
0x32f7af uses the override at worker +0x44 or the default table through
0x32f5c0. Type 6 table 0x95a508 gives entries 2 and 3 respectively.
Only enter with +0xab bit 0x20 and entry 2 qualifies. Type 5 instead
uses channel 4 with bit 0x10. Type 6 entry 2 is never a Talk prompt.

Type 3 uses geometry +0x558 and table 0x95a4e8. Talk requires channel 0
and entry 2, crossing channel 4 and entry 4. At 0x321612, channel 5
uses entry 6, with bit 0x20 checked through 0x32f736. The cavern warps
also need channel 3 entry 5, so both bits in 0x28 must be set. Every
rectangle uses manual movement with the existing route and beacon,
including when Auto walk is enabled.

## Story order and open checks

For each open item, use the [target, window and digit definitions](ffx2-chapter1-gaps.md#exact-reads-for-an-authorized-live-round)
if a later session authorizes instrumentation. Include type 6 monitor,
controlled worker, channel, inside bit and current floor. Record the
action, first useful speech, data age, actual result and return of control.
The following checks need gameplay. They grant no permission to probe.

### Celsius and sphere handoff

- Cabin 193/243. In `hiku3000/3500` the exact Talk models at 13, 14,
  16 and 17 identify Tobli when present, Pukara, Borra and Daraya.
  The player's elevator threshold 51 or 52 calls `0:20`. Separate
  monitors follow the musicians. Barkeep `6:10` uses pages 110–112
  for pausing or continuing. The dance uses `hiku2901` pages 45–48.
  **Open.** Check each approach and push, including a party without
  Tobli, withdrawal of the correct target and the final scene. An NPC
  crossing the threshold cannot be inferred from player arrival.
- Keep a save before the faction choice (`missionsel` 164–165).
  For Youth League, check Road 42, lift 46, HQ 44 and War Room 209.
  `kino0000` 59–61 call worker 36 entries 5–8. Yaibal and Lucil have
  fallback names. `kino1000` 69–71 and `kino1100` 21–23 give the
  three paired crossings. For New Yevon, check Highbridge 170, Central
  181 and HQ 171. **Open.** Compare the offer, actual entrance, guards,
  return to Celsius and later access for each faction on separate saves.

### Three uniforms

Room 194, `hiku3100` page 0, gives the objective. Visit the three sites
in any available order. Check actual acquisition after each encounter
and the ensuing mission update before approaching the Chateau.

- **Djose Highroad 45.** `kino0400` 39–40 call `24:4/5` for the search.
  The four m133 actors at 5–8 and f095 at 14 identify Syndicate members
  and Lost sphere. The latter calls `24:6`, with pages 1 and 3 at
  0x571b and 0x5c29. Reuse the Chapter 1 road and temple exits.
  **Open.** Check which direction starts the search, the reveal of the
  sphere and removal of each Talk target when battle takes over.
- **Bikanel 234 and Oasis 116.** `bika0800` 8 n108 gives Nhadala.
  Pilot 11 n104 retains the Chapter 1 binding. Page 195 at 0x1387e
  covers the Oasis trip. The camp boxes transfer back to 234.
  `bika0000` 47 requests worker 38 during the encounter.
  **Open.** Check the letter or introduction if still pending, the
  Pilot's offered destinations, the sphere and the return. A dig timer
  belongs to an optional branch.
- **Gagazet 89–91, Fayth Scar 217.** Kimahri and Garik have model
  bindings. `mtgz1300` 56–57 show page 2 at 0x126ac/128ac.
  Locals 46–51 cover the approach, cliff, spring and encounters.
  47 calls `33:23`, 48 calls `33:20/21` and 49 calls `33:9/11`.
  Exits 42–44 lead to Scar Cave 218. The spring event runs in 217.
  The routes also cover cave 143, branches 93–95 and Floating Ruins
  179, 210, 207 and 208. `mtgz1400` 17–18 call worker 7 for the
  two switches. Several doors return to 210. **Open.** Check the actual
  ledge, held action, turn-back warning, spring route and alternate
  return through the cave. Confirm 217 versus later room 228. The
  existing [Floating Ruins guide](ffx2-addresses.md#floating-ruins-mission)
  still owns progression on that route.

### Guadosalam and Chateau Leblanc

- **Town 81, entrance 86.** `guad0000` 51 can run a guard scene or
  transfer to 86. `guad0500` 16–18 lead to the living room, town and
  private quarters. 19–21 cover guard approaches. **Open.** Check
  the disguise gate before and after all three uniforms. Record which
  guard or entrance is enabled and the result after each visit.
- **Living room 87 and private quarters 88.** `guad0600` 25 requests
  `19:34` for the briefing, page 33 at 0x540b. `guad0700` 18 requests
  `15:3` for the approach to Duty Calls. Leblanc, Ormi and Logos have
  exact Talk bindings. **Open.** Check the approach, tutorial, replay
  after failure, result and return to 87. Follow the separate
  [Duty Calls checks](ffx2-ingame-checklist.md#mission-cues-and-duty-calls).
  The field approach cannot validate the minigame.
- **Hidden passage 224.** In 87, `22:2` requests `18:2`, then worker
  16 changes the passage state. Exit 24 reaches 224. `guad0800` 55–56
  request worker 47 entries 9/10 and 32. Page 6 at 0xc93e arms the
  traps. Talk boxes 57–59 call entries 14–16 or 18–20 for the three
  overrides, pages 7/9/10, selector 8 and status 13–15. Box 60 uses
  entries 17/21/22 for the door, pages 11–12 and 16–17. Box 61
  inspects the passage. 64 and 71 request `47:23` and `47:26`.
  **Open.** Check the switch's availability, trap reset, return after
  a fall, each override's confirmation and repeat, and the locked and
  open door. Verify the chamber encounter and control return. A target
  name gives no assurance that a trap is safe.
  Checked live on 2026-12-27 with a test save (story 2540, strong
  party, teleport to 87 then 224). Room 87 lists "Hidden passage".
  The chamber battle is read, and control returns in "Chateau - Hidden
  Passageway". The Save Sphere tutorial and save menu are read. Room 224
  lists 12 targets: living room, Save Sphere, two passage approaches,
  Sphere 1, three chests, three security overrides and the security
  door control. Auto walk reaches Passage approach 1. Each override
  route includes a climb step ("Then hold X and move east to climb").
  Timed key presses could not complete the climb, so the overrides and
  the door remain unchecked. The door control reports "No connected
  collision route to Security door control" from the lower floor. Its
  zone is on the upper level at y -20, and no climb route is offered.
  **Still open:** a manual tester must follow the climb prompts, then
  check the overrides, the trap reset, return after a fall and the
  door.

### Bevelle descent

- **Highbridge 170, Central 181 and HQ 171.** `stbv0200` 27 f110
  operates the main lift (103–104). `bvyt0500` 25–26 f084 identify
  its two controls. The central lift at 56 is a player-monitored box
  with transfers to 172. **Open.** Check both faction routes, controls
  before and after changing the destination, the active level and the
  actual landing. Retire the old route when control or geometry changes.
- **Trials 172, Antechamber 173, Chamber 174.** `bvyt1100` 11 f084
  uses page 4. Box 23 calls `20:23` and shows pages 2–3. Exits 24–26
  include a lift that can reach 171 or 215. Platforms and encounters
  occupy 27–33. `bvyt1200` links 172 and 174. `bvyt1300` 9 and 10
  reach 197. **Open.** Check the two-way switch, changing floors, chest
  paths, return option and drop. Verify the actual destination of 25.
- **Restricted Area 197.** `stbv0300` 14 f084 opens instructions
  18–20. Boxes 69/71/73 request `35:2` and contain lockout messages
  15–17. These are the blue towers. 70/72/74 request `35:3` without
  those messages and are red. A/B/C distinguish positions. The reader
  does not supply a lock count or a route order. 45–58 call separate
  player movement entries, 59–62 cover the encounter and chain, and
  63–68 form three paired crossings. 41 and 43 reach 214, 42 reaches
  174 and 44 reaches 205. **Open.** Confirm each color and floor,
  a fresh message at each lock, the return after battle and the changed
  lower path after the third lock. Check the active chain direction
  before and after riding. Stop if a stale target survives a floor change.
- **Gaol 205.** `stbv0400` 34 requests `0:9` for moving platforms.
  Locals 35–70 cover platform approaches, edges and returns. The safe
  position check in `22:1` at 0x85d6 precedes signal page 20 at 0x8608
  and input 004D(7). Stop page 24 is at 0x8969. Exits 30–33 lead to
  214, 215, 197 and 213. **Open.** Check actual safe positions, signal
  and stop bindings, moving geometry, a missed stop, recovery and the
  exit reached. Platform use may depend on the route. No Gaol clock
  marker was found.
- **Labyrinth 214/215 and Limbo 213.** `stbv0600` 16–17 request
  `5:8` on enter. Page 0 teaches the held action for crossing gaps.
  Box 21 calls `0:13`. Box 24 transfers to 213. `stbv0700` 38–40
  address three f110 lifts, 41–44 operate switches, 45 returns to
  172 and 35 starts the encounter. `stbv0500` 36 contains page 88.
  **Open.** Check both switches in 214, the held-action prompt, the
  three lift positions and changing access in 215, then the approach
  in 213, the finale and transition to Chapter 3.

### Optional visits before the finale

The [Chapter 1 route names](ffx2-chapter1-gaps.md) remain in use for
shared roads, temple interiors, shops and boarding points. Keep the
[minigame inventory](ffx2-minigames.md#chapter-2) separate from the
following field checks.

- **Besaid.** In 126, `bsil0700` 21 n095 calls `35:8` for Beclem.
  Datto is 16 n117. Waterfall Way `bsil0501` links 121 and 123.
  **Open.** Check the offer, decline and return to field control, plus
  the active waterfall variant before and after Gunner's Gauntlet.
- **Kilika.** In 183, `ptkl2100` 95 addresses the guards. 96–98
  can transfer to Woods 70. **Open.** Check which gate and guard
  respond on this visit. These scripts also serve later missions.
- **Luca.** The Stadium, five docks, theater, reception, main hall and
  both basements have named connections. `lchb1400` 7 n046 identifies
  Sphere Break practice. **Open.** Check the attendant, practice offer
  and return. `lchb0000` 18 and `lchb0200` 10 retain numbered exits
  because room variants change the destination. Record both directions.
- **Mi'ihen.** `mihn0200` 5 n020 identifies Calli and requests
  `45:10`. Check the hover attendants, Clasko, the agency counter and
  toy chocobo. `mihn0400` 23 and 75 cover the lookout and detour.
  `mihn0800` 62 requests `46:7`. **Open.** Check offer, lost sight,
  retry, rescue and return. Compare clock overlays in 37–39 with the
  [existing timer checks](ffx2-chapter1-gaps.md#miihen).
- **Mushroom Rock and Djose.** Check the League checkpoint on a
  revisit, the lower ravine route and fog, then the Djose registration
  queue and interview if the introduction is still pending.
  **Open.** Record the chosen faction, the actual greeting, changing
  lift access and any missing mission selector.
- **Moonflow.** Retain Tobli and both shoopuf attendants. New fallback
  names cover four assistants or sellers and eighteen travelers with
  an alternate entry 3. Their locals in `genk0000/0100/0400/0500/1100/1200/1600`
  are respectively 18–19, 9 and 14, 1 and 3–4, 6–8, 1–2, 7–9 and
  13–15. **Open.** Compare Talk with the ticket action on both banks,
  the current price, sale or refusal and remaining tickets. No buyer,
  price limit or outcome is predicted.
- **Guadosalam.** Counters in 82–84 cover the data dealer, shop and
  Tobli Productions. **Open.** Check the active choice and changing
  hints during the optional buyer search and the return after a sale.
- **Thunder Plains.** In 96, `kami0000` 68–72 use Talk and pages
  79–80. In 98, `kami0300` 42–45 use Talk and pages 73–74. Remote
  calibration at 47 uses crossing entry 4 and pages 101–102. The
  technicians and agency counter are bound separately. **Open.** Check
  all ten sites, remote approach versus the distant hint, start, cancel
  and results. The timed button sequence needs separate minigame evidence.
- **Macalania.** `mcfr0000` 7, 36 and 38 cover the organizer, request
  and Bayra encounter. Spring `mcfr0300` 5 uses n110 for Bayra.
  The existing formatted speakers identify Pukutak and Donga.
  **Open.** Check each musician's appearance or departure, the return
  to the organizer and any agency or campsite change.
- **Calm Lands and Gorge.** Rooms 100–103 connect the woods, bridge,
  gate, gorge and cavern. `nagi0000` 93/96/99 offer Open Air and
  94/97/100 offer Argent. Talk boxes 155–156 cover the counter and
  lost gil. Pages 335, 340 and 382 have four-place credit inputs.
  `nagi0500` 34–37 test 004D on entry 5 and update prompts on entry 6.
  **Open.** Check each agency, cancellation with all zeroes, changing
  digits and focus, then warp destinations, direction icons and return.
  Preserve a save before spending credits.
  Checked live 2026-12-26 in room 100: the help pages read "Open Air,
  Inc: Open Air Credits" with the dot leaders as a colon. The scan lists
  15 targets, including three representatives per company, the lost gil
  inquiry, travel counter, facility ruins and the bridge. Room 100 holds
  150 field actors; the reader once refused counts above 128.
  Auto walk to a representative 3 steps away once said "Auto walk
  unavailable." The 12307-triangle floor made the route search take
  406 ms, past the 250 ms limit for a fresh walk. The search now skips
  triangles out of the target's reach. Checked live 2026-12-26: Central
  to Argent representative 3 (55 steps) and Open Air representative 3
  (2.5 steps) both arrive, and the walk text queues in 32 ms.
- **Facility ruins 105 and ruins 212.** Clasko 3 n160 is bound in
  `nagi0700/0800`. In 212, 73 calls `61:9`. Chocobos 20–33 use
  f007. Chest 54 sets f002 in entry 9 at 0x18aac, then entry 2 calls
  501B at 0x18959 and 015B at 0x18a30. Fiends 4–19 have no ordinary
  Talk body. **Open.** Check the Clasko prerequisite, active encounters,
  return, ranch contacts and the chest reveal. No fake Talk targets
  or fiend selection advice are supplied.
- **Zanarkand.** The seven rooms in `zkrn0100` and
  `dome0000/0100/0700/0300/0500/0600` contain 25, 6, 10, 9, 7, 6 and
  5 f013 Talk locals. **Open.** Check each active monkey's actual name
  on interaction, disappearance and return after a pair. The browser
  gives stable room-local numbers and leaves pairing to the game.

## Nonvisual test order

1. Use an English Chapter 2 save with experimental navigation. Press M
   for location, Shift+M for position, Grave to rescan, Shift+brackets
   for category, brackets for target, P for distance and Backslash for
   directions. Use F6 for the beacon. Move manually for boxes. Use the
   game's spoken action when in range. Check a rapid rescan after every
   battle, floor change or lost target.
2. Check the cabin push, the dance and the sphere choice. Preserve a
   save for the other faction. Verify each uniform on its own return to
   Celsius. Prioritize the Djose sphere, Pilot's Oasis selector and
   Gagazet cliff. Make optional visits before entering the Chateau.
3. Save before the disguise gate. Follow the briefing, Duty Calls,
   living room switch and hidden passage. Verify each override, repeat
   one and check the door before and after the third.
4. Save before descending below Bevelle. Check the lift destination and
   each blue tower's actual lock message. Follow the active lower route,
   checking manual crossings, platform prompts, lifts and the finale.
   Confirm the next chapter before replaying alternate branches.
5. Stop at the first silent prompt, wrong floor, lost binding, stale
   direction, missing choice or blocked progression. Record room,
   faction, latest completed objective, key, exact speech and result.
   Recover from the matching save. Offline replay cannot establish
   live timing, reachability or speech-only completion.
