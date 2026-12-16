# X-2 Chapter 3 field navigation

December 15, 2026. P2.9, English main story, experimental navigation.
**Speech-only completion is unverified.** The browser names enabled
approaches. A guard, closed door, battle or story branch can still prevent
travel. Names never assert success or tell the player which altar to push.

## Evidence and limits

- Run `python -B src/native/tests/ffx2_chapter3_replay.py "<game>\data\FFX2_Data.vbf"`.
  The [replay](../src/native/tests/ffx2_chapter3_replay.py) uses the same
  read-only archive parser, English bank format and [room evidence](ffx2-chapter1-gaps.md#evidence-and-limits)
  as the previous chapters. The installed VBF was 17,867,755,892 bytes.
  The Mission Select fixture checks the x86 executable against SHA-256
  `6EA7F142F129A43BDAEA7EAABDA4477A9057E60D12FDAE367530C63E9A14CD69`.
  No game launch, live probe, deployment or tester logs.
- The new bindings span 88 field scripts. With Mission Select there are
  8,409 primary English records in 88 banks. Only `djyt0700` lacks a bank.
  534 records contain choice zero, 28 contain directional artwork
  (`0B 40`) and three have the clock marker (`12 E2`). The three
  `10 53` number inputs are Calm Lands credit windows. These banks
  span several story states. Only a current window establishes visibility.
  Room IDs, locals, entries and page indices below are decimal. A pair
  like `48:9` means worker 48, entry 9. Code offsets are hexadecimal.
- [173 crossings](../src/native/ffx2_chapter3_triggers.inc) cover 104 exits
  and 69 events. Types 2 and 3 use entry 4 for 62 lines and 37 boxes.
  Types 5 and 6 use entry 2 for 54 lines and 20 boxes. Five monitored
  approaches serve as exits. The replay checks room calls including eight
  delegated Kilika doors, mission handoffs and prompt IDs. Earlier
  [Chapter 1](ffx2-chapter1-gaps.md) and [Chapter 2](ffx2-chapter2-gaps.md)
  bindings stay in force on shared routes.
- [58 controls](../src/native/ffx2_chapter3_controls.inc) use type 3.
  Five altars use Talk, two lifts need both inside and enter, and
  51 boxes use the crossing callback. For crossing prompts the target is
  the place where the game offers the action. The player must still act.
  The same [channel checks and manual approaches](ffx2-chapter2-gaps.md#player-rectangles)
  apply. No automatic gate timing, button presses or puzzle solutions.
- [18 chests](../src/native/ffx2_chapter3_chests.inc) use model f002,
  Talk entry 2, motion 501B and reward 015B. The monks' chest and
  passage chest have different scripts and separate Event names.
  [222 fallback bindings](../src/native/ffx2_chapter3_actors.inc) cover
  217 Talk locals. Five locals have two verified models. An active speaker,
  shop or party identity takes precedence. Numbers distinguish targets in
  one script and convey neither order nor progress.
- The [native tests](../src/native/tests/ffx2_chapter3_fixture.inc) exercise
  capture, disabled channels, callback changes, malformed or stale shapes,
  script revisions, categories, alternate models and speaker precedence.
  The game owner still copies bounded identities and geometry. The existing
  preparation worker names targets and computes directions. No hook,
  polling loop, new snapshot or route owner was added.
- In the synthetic navigation run, route requests reached prepared speech
  in 0.540 ms cold, 1.221 ms warm and 2.842 ms with 500 workers and
  2,048 faces. Lists took 1.111 ms cold, 1.845 ms warm and 3.559 ms
  with 500 slots and 127 actors. Four busy requests took 9.344 ms to
  capture, 10.591 ms to first output and 16.680 ms to last output.
  Moving NPC data age including queueing was 6.684–23.598 ms across
  cold, warm, four rapid and 2,048-face cases. These measurements
  exclude speech backend and gameplay delays.

## Temple missions

### Celsius and return visits

On Bridge 241, `hiku2902` local 7 requests Shinra's `16:3` at 0x6c98.
Locals 8 and 9 use pages 75–79 for the CommSphere and flying CommSphere.
The existing elevator serves the deck, both cabins and engine room.
Clasko, Calli and the Syndicate have fallback names when present.
Mission Select pages 106–109 cover Besaid, 148–150 and 185–186 Kilika,
and 79–80 Djose. **Open.** Check the first hotspot list, travel confirmation,
withdrawal of each completed objective and Djose's availability. Keep a save
before finishing the second rescue. Some optional visits depend on earlier
recruitment or the sphere handoff.

### Besaid

- **Village 127, Great Hall 135.** `bsvr0000` 7, 8, 20 and 30 identify
  Wakka, Lulu, Shinra and a CommSphere. `bsyt0000` 11 n095 opens
  Beclem's warning on pages 61–68. Local 25 is the normal door to 136.
  Local 9 can also send the player there for the optional Gauntlet.
  **Open.** Verify the warning, door and return before and after rescue.
  Check the separate key and chest interaction in the monks' chamber
  (`bsyt0300` 1–2, pages 0–7) without assuming possession of the key.
- **Trials 136, Antechamber 139, Fayth 140.** `bsyt0100` 53 requests
  `48:9` at 0xa6fb2 and `48:10` at 0xa77cc for the rescue. Local 4
  c102 has Wakka's page 15. Player box 54 requests `48:7/8`, including
  a possible return to 136. Chests 37–39 have reward calls. Locals
  22–31 have no ordinary Talk body. `bsyt0500` 26 requests `21:6`
  for the encounter. **Open.** Check actual lift movement, party control
  after the encounter, return to the village and mission completion.
  The course clock, scoring and retry remain separate [Gauntlet checks](ffx2-minigames.md#chapter-3).

### Kilika

- **Port 183 and Woods 70.** Visit Dona in `ptkl2000` and check the
  gate. `ptkl2100` 102 opens instructions, practice and the real run
  on pages 4, 9 and 11. Worker 87 has the separate timing logic.
  `klyt0000` 111 shows pages 73–74, 85 shows Jump on page 76 and
  requests `0:45` from inside. Local 113 can transfer to road 71.
  **Open.** Check toggling the view, guard direction and the cue to run,
  leaving practice, each result, blocked paths and the tree approach.
  A named approach cannot establish timing or a usable held jump.
  Optional Squatter Monkey searches 72–84 use inside entry 5 with
  no matching enter prompt. Check their actual interaction range.
- **Temple 73 and lift.** `klyt0300` 58 leads to Great Hall 74 or
  308. Locals 60–61 delegate to `57:6/7` for chambers 75–76.
  `klyt0500` 21 and `klyt1600` 15 hand off to `19:6` and `13:6`.
  At the lift, locals 26–27 in `klyt0900` and 25–26 in `klyt1700`
  show Down and Up on entry 4, pages 10 and 11. Entry 5 checks
  004C and calls worker 25 or 24, entries 7 and 8. **Open.** Check
  both floors, the actual action and the active script after each ride.
- **Trials, Antechamber and Fayth.** `klyt1500` 26, 27–29 and 30
  cover the encounter, three blue flame approaches calling `20:6`,
  and the passage. Barthello 7 has pages 16–17. Sphere 10 uses
  f095 and reward 015B. Locals 31–32 transfer to 79 and 77.
  The other layout `klyt1000` has four chests and transfers to 310
  and 309. `klyt1100` 22 and `klyt1800` 21 delegate to `20:6` or
  `19:6` for room 80. **Open.** Check which layout loads, changes in
  flame availability after battle, the sphere reveal, return route and
  completion. No particular flame order is assumed.

### Djose and chapter transition

- **Temple 48 and Great Hall 50.** `djyt0100` page 0 is the mission
  briefing. `djyt0300` 41 leads to Trials 53. Monitored box 43
  also has a transfer to 55 in this multi-chapter script.
  **Open.** Check the guards, return from the living quarters and
  availability of each exit after the distress call.
- **Trials 53.** `djyt0600` 8 n190 gives altar instructions on
  pages 16–17. Lift 41 checks 004D on entry 5, calls `0:16` and
  shows Up on entry 6, page 32. Lift 42 calls `0:17` and shows
  Down on page 31. Talk boxes 43–47 are Altar 1 through Altar 5.
  Their entry 8 centers have distinct X values 30, 27, 0, -27 and
  -30 at Y -67. Each Talk callback requests `20:8` and `35:7`.
  **Open.** Verify the correct floor, approach, push feedback, current
  changing state, a repeated push and the path to the antechamber.
  If an electrical barrier remains silent, record the last altar and
  actual movement. No solution or power state is inferred.
- **Optional input.** Local 10 has the password on pages 21–25.
  Pages 22 and 23 each contain 27 choice markers, 30–4A hex.
  The existing field reader supports 32 rows. **Open.** Verify letter,
  focus, correction, cancel and result, including repeated letters.
  Check this separately from numeric credit entry in the Calm Lands.
- **Antechamber 55 and Fayth 56.** `djyt0700` 16 and `djyt0800`
  38 both lead to 56. The latter includes the Experiment branch.
  `djyt0900` 14 returns to 55. **Open.** Check the fight, loss and
  return of control at the hole, subsequent scenes, optional whistle
  input and the first controllable Chapter 4 screen. The later route
  into the Farplane is outside this chapter.

## Other visits and optional missions

- **Luca.** The tournament uses the `_u` versions of Stadium Entrance,
  Bridge, Square and Outskirts. Eleven locals call room 189, including
  the rules attendant `luca0100_u` 20. Other locals can refuse a repeat
  opponent. **Open.** Check travel both ways, the attendance requirements,
  rules, actual opponent, match result and return, qualification and
  withdrawal. Active coin selection, arithmetic and clock need separate
  Sphere Break evidence.
- **Mi'ihen.** `mihn0000` page 1 and `mihn0600` page 0 introduce
  Machina Mayhem from opposite ends. Fifteen player boxes across
  `mihn0000/0400/0500/0700/0800` have encounter work and a possible
  transfer to 37. They remain Events. Machina models also have individual
  Talk callbacks. **Open.** Check both starts, Al Bhed involvement,
  withdrawal of each disabled machine, the count and return to the agency.
  Check timer visibility independently. Clock records occur in
  `mihn0400/0500` page 2 and `mihn0600` page 4.
- **Mushroom Rock.** Reuse the League lifts and checkpoint. Look for
  Shinra, Lucil, Maechen and Maroda on the road, at HQ and in the ravine.
  **Open.** Compare access, fog, sphere events and the return path on
  separate faction saves. Do not infer Den of Woe access.
- **Moonflow.** Keep the earlier Tobli and shoopuf bindings. `genk0100`
  23–30 cover spectators on pages 60–83. **Open.** Check which show,
  crowd and invitations appear given earlier ticket sales, and both banks.
- **Guadosalam.** Check living room meeting `guad0600` 26 and the
  existing passage switch. `guad0800` 69 requests `47:30/31`. Local
  7 n302 identifies Logos. Maechen 8 calls `8:12` with pages 3–5.
  Passage chest 43 can change model and lead to 300. **Open.** Check
  the screening, sphere selection, follow-up conversation and departure.
- **Thunder Plains.** Check Shinra on the south side and `kami0300`
  32 on the north side when the Cactuar search permits it. **Open.**
  Revisit the ten calibration sites and remote approach from Chapter 2.
  Check availability and cancel without assuming a calibration result.
- **Macalania.** `maca0000` 38 calls `27:2`. The defense briefing
  and encounters use `27:3` at 0x6088 and the Fight or Flee choice
  on page 1. Locals 39–40 request `27:5/6`. **Open.** Verify the
  approach, consecutive battles, fleeing, rescue result and entry to 142.
  Check the merchant branch against O'aka's prior debt and recruitment.
- **Bikanel.** Use the camp Pilot to check Cactuar Nation 119.
  `bika0300` 3 identifies Benzo. Boxes 40, 41 and odd locals 43–61
  show page 111. The inside callbacks contain the briefing, Marnela,
  mothers and seal. Locals 19–28 have challenge transfers 297–305.
  Separate encounters include Oasis, Besaid, Kilika, Guadosalam,
  Calm Lands bridge, Thunder Plains and Gagazet. **Open.** Check only
  the currently available request and return. Some require later chapters.
  Verify the digging timer, moving dig sites and camp returns separately.
  Central desert `bika1000` 20 uses 0126 instead of the confirmed 0057
  setup. It remains unbound pending geometry evidence.
- **Bevelle.** `stbv0200` 48–50 cover the inquiry and meetings, with
  pages 46, 82 and 105. Local 51 can return to HQ. Reuse the underground
  controls. In Limbo, `stbv0500` 8–10 identify the Kinderguardians
  and 26 f072 has a reward call. **Open.** Compare both factions,
  return before and after the second rescue, lift access and any sphere
  reveal. Later Via Infinito access remains separate.
- **Calm Lands.** In `nagi0400`, 27 has the cavern approach and 13
  n015 explains the platforms. Worker `24:17` has the rescue request.
  `nagi0500` locals 1–15 call worker 26 entries 8–18. Some share
  group decisions. Page 24 offers follow or wait. Reuse the four warp
  controls. Local 34 can transfer to chamber 104. **Open.** Check
  each escort, refusal, group restriction, core award, unlocked warp,
  rescue count, chamber encounter and return to 102. Recheck Clasko's
  ruins, publicity and credit inputs 335, 340 and 382 in `nagi0000`.
- **Gagazet.** Battle Blockade uses the scripts ending in 01 for
  gate 225, trail 226, prominence 227, scar 228, caves 229–230,
  summit 231 and road 232. `mtgz0001` 25 has destination pages
  141–154. Locals 26–27 call `19:6` and 28–29 call `19:10`.
  Check the trail teleporter 27 and cave teleporters 13–14 for
  unavailable and operational messages. `mtgz1001` 19 requests
  `14:6/7` for the confrontation and possible return to 206.
  **Open.** Confirm Garik's location, accessible lifts, manual cliff
  crossings, the actual summit approach and the road checkpoint.
- **Zanarkand.** Check the tour guide, Shinra and Maechen in
  `zkrn0100`, Isaaru in `dome0000` and the Kinderguardians in
  `dome0700`. **Open.** Check the active dialogue and lift, monkey
  availability after the earlier visit and the changed return to Gagazet.

## Nonvisual test order

1. Load an English Chapter 3 save with experimental navigation. Use M
   for location, Shift+M for position, Grave to rescan, Shift+brackets
   for category and brackets for target. Use P for distance, Backslash
   for directions and F6 for the beacon. Approach boxes manually.
   Use the game's current action. Rescan after each battle or floor change.
2. Preserve a save before each temple. Check Besaid's Great Hall,
   Wakka rescue and return, then Kilika's diversion, tree jump, lift,
   flames and sphere. Check the mission list after each rescue.
3. On an earlier save, check optional visits before they close. Prioritize
   Gagazet, the gorge, Macalania and Mi'ihen. Compare faction saves for
   Bevelle and Mushroom Rock. Check the other visits and tournament.
4. Save again before Djose. Verify the lift prompts and five distinct
   altar approaches, the change in current and passage to the final
   encounter. Follow the scenes through the Chapter 4 transition.
5. Stop at the first silent prompt, stale direction, wrong floor, missing
   control or failure to regain movement. Record room, faction, objective,
   action, first useful speech, delay and actual result. Retry from
   the preceding save. Offline fixtures cannot establish live timing,
   physical reachability or speech-only progression.
