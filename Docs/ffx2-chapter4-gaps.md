# X-2 Chapter 4 field navigation

P2.9, English main story, experimental navigation. **Speech-only completion
remains unverified.** A named approach identifies an enabled interaction.
The game decides whether the player can cross it, talk or take the next step.
Keep a save before the first network visit, before landing and before the show.

## Evidence and limits

- Run `python -B src/native/tests/ffx2_chapter4_replay.py "<game>\data\FFX2_Data.vbf"`.
  The [replay](../src/native/tests/ffx2_chapter4_replay.py) uses the
  [earlier archive and ATEL readers](ffx2-chapter1-gaps.md#evidence-and-limits).
  Room IDs come from `ffx_ps2/ffx2/proj/event/jp/header/eventid.bin`,
  literal transfers and return entries. The English area dictionary at
  `macrodic.dcp` +0x2c distinguishes the Fiend Haunt (area 246) from
  the New Cave (247). Only the Fiend Haunt belongs to this sweep.
  IDs below are decimal. A pair such as `24:4` means local 24, entry 4.
  Code offsets are hex. No game launch, deployment or live probe.
- The replay covers 62 scripts, including 24 direct network destinations,
  secondary camera views, Mission Select and the scene transitions. The
  56 English banks have 7,635 primary records. No same-name English bank
  accompanies `genk0200/0600/0900/1300`, `kami1000` or `bika1200`.
  There are 612 records with choice row zero and 28 with direction
  artwork (`0B 40`). The three `12 E2` clock markers occur in shared
  Mi'ihen banks on `mihn0400/0500` page 2 and `mihn0600` page 4.
  There is no evidence of an investigation timer from these markers.
  The only `10 53` number inputs are the earlier
  Calm Lands credit windows, `nagi0000` 335, 340 and 382. A bank spans
  multiple story states. Its contents do not establish a visible prompt.
- New names cover 21 scripts. The [31 crossings](../src/native/ffx2_chapter4_triggers.inc)
  include seven type 2 exits on entry 4, 23 type 5 events and one type 6
  event on entry 2. One [type 3 control](../src/native/ffx2_chapter4_controls.inc)
  uses crossing entry 4. Both rectangle types retain the existing
  [manual approach and callback checks](ffx2-chapter2-gaps.md#player-rectangles).
  Camera changes and movement of other actors are excluded.
- [Five chests](../src/native/ffx2_chapter4_chests.inc) use f002, Talk 2,
  motion 501B and reward 015B. Contents stay hidden. The existing engine
  room chest, save sphere, elevator, shoopuf and tower bindings still apply.
- [64 actor bindings](../src/native/ffx2_chapter4_actors.inc) cover 46
  locals and 56 distinct Talk callbacks. Eight workers support two models.
  The actor table defaults to Talk 2. On both bridges opcode 79 installs
  specific alternatives on channel zero. The preparation worker matches
  the actual callback, model and script signature. It preserves speaker,
  shop and party precedence. Numbers distinguish targets within one field.
- [Native cases](../src/native/tests/ffx2_chapter4_fixture.inc) exercise
  enabled and retired rectangles, player monitors, channel changes,
  script revisions, Talk overrides, model changes, categories and
  speaker precedence. Capture, route calculation and speech still have
  their original owners. No new hook, polling loop or input.
- The synthetic navigation fixture measured request to prepared speech
  at 3.122 ms cold, 2.942 ms warm and 3.235 ms with 500 workers and
  2,048 faces. Lists took 0.453 ms cold, 0.252 ms warm and 1.897 ms
  with 500 slots and 127 actors. Four busy requests took 2.114 ms to
  capture, 2.967 ms to first output and 5.796 ms to last output.
  Moving actor data age including queueing was 21.730–35.195 ms across
  cold, warm, rapid and 2,048-face cases. These are synthetic measurements.
  The audio backend and actual gameplay remain unmeasured.

## Celsius and the first four connections

- **Bridge 251 and 242.** In `hiku2903` lines 45 and 46 request
  `24:3` and `24:5`. The latter leads to Shinra's instruction on
  page 39. In `hiku3400` the lines shift to 46 and 47. Check the
  first controllable visit, Rikku, screen focus and the elevator.
  **Open.** Verify each crossing retires, including after a reload.
- **Deck 206 and 219.** Line 41 in `hiku2800/3200` requests
  `33:13` for Paine. That sequence includes `35:11`, page 9,
  and story value 4040. Use the existing elevator crossing to return.
  **Open.** Confirm where movement returns after the scene and which
  bridge script loads. Do not expect both deck variants on one save.
- **Network 285.** Shinra 8 n063 calls `24:4`. Check page 5,
  CommSphere Network, then `tusinsel` page 0. The
  [four connection flags](ffx2-minigames.md#chapter-4) are set in
  `5:4` at 0x10ae, 0x1684, 0x257d and 0x4aba. At story 4100 check
  Besaid, Kilika Port, Youth League and Bevelle. The selector tests
  masks 1, 2, 4 and 8 before setting the bridge flag. Buddy 7 n316
  changes from the reminder to Talk 32, which requests `24:6`.
  **Open.** Return after three calls, check Buddy, then connect the
  remaining location. Verify the discussion and the Moonflow question
  on Talk 40, pages 239–241. Check cancel and re-entry. The evidence
  does not establish a viewing duration or an accessible cursor.
- **Focus and camera.** Network status messages use pages 1–3 and 5–6.
  Pages 4 and 7–10 offer paired destinations. Pages 11–12 return to the
  bridge. The field reader owns current message windows. The network's
  map and camera are separate from Mission Select. **Open.** Test the
  spoken destination before accepting, broken, absent and stolen spheres,
  pan, zoom, subject selection, interrupted calls and return focus.
  Do not assume the player has field movement inside a remote view.

### Remote locations

The replay checks each literal destination and a matching return to 285.
These are possible branches across visits. Availability depends on earlier
installation, faction and story progress. **Open at each location.** Check
the first call, repeat after the Moonflow and check again before landing.
Record missing camera cues, silent choices and the last response before
disconnect. A transfer cannot prove a scene played to completion.

- **Besaid 127 and Kilika 180, 244, 183 and 73.** Check village, both
  port views, the additional port branch and temple. Distinguish the
  Kilika Port choice from Kilika Temple. Record any automatic change
  of subject and which view returns control.
- **Luca 282.** Worker `56:1` can switch to broadcasts in rooms 267,
  275, 278 and 281. Each has a return to 285. Check dialogue on each
  available branch, automatic subject changes, offline status and return.
- **Mi'ihen 35.** The investigation can switch between fields 33, 35,
  37, 38 and 39. Each has a return to 285, camera, zoom and done icons,
  plus switch and Call Rin prompts. In 35, `47:6` opens pages 28 and
  29 with seven or six dynamic names followed by Cancel. Check Travel
  Agency front and back, Ruins, Newroad, Hover Crash Site, Oldroad
  Interior, Shinra's CommSphere and Highroad North Entrance as available.
  Verify the actual focused name, cancel, pan, zoom, Call Rin, a missing
  response and the next cue after a clue. Record which views are enabled.
  The archive cannot establish the culprit or availability on a given save.
- **Youth League 44 or 247 and Bevelle 170.** Compare faction saves.
  Check whether the alternate feed satisfies the same connection and
  whether the bridge offers the meeting only after the fourth call.
- **Djose 50, Moonflow 58, Guadosalam 81 and Thunder Plains 96.**
  Check unavailable equipment, changed responses and the return to the
  network. A remote view of a later playable room must not start a route.
- **Macalania 106 and 141.** Check Woods Entrance and Travel Agency
  independently. Verify selection, changed subjects and return.
- **Bikanel 234, 116 and 119.** Check Excavation Camp and Cactuar Nation,
  including the Oasis branch. Verify a missing feed can be dismissed.
- **Calm Lands 100 and 212.** Check Travel Agency and Chocobo Ranch,
  including a save without the ranch. Credit entry belongs to the field.
- **Gagazet 225 and 228, Zanarkand 145.** Compare Mountain Gate and
  Hot Springs. Check repeated views, camera targets, any interruptions
  and return from Zanarkand.
- **Unconfirmed branches.** Djose 48 and Bikanel 238 contain returns to
  285 in `32:1` and `57:1`. Neither has a direct transfer from `tusinsel`
  `5:4`. Record the preceding connection if either occurs.

## Moonflow pursuit

- **South Bank Road 57.** Mission Select `23:7` transfers to 57.
  `genk0000` shows the objective on `27:14`, page 64. Line 48 calls
  `29:2` and `31:7` for the search boundary. Lines 49–53 call
  `27:16` through `27:20`. Their geometry comes from entry 3.
  Collectors 20–22 take part in these sequences. Page 51 is marked
  unused. No dialogue is inferred from that record. **Open.** Follow
  each enabled approach, reverse direction as needed and rescan after
  the scooter scenes. Check the boundary warning and collector changes.
  The numbers do not imply that all five are enabled or required.
- **South Bank 58, South Wharf 60 and 61.** Keep the earlier Tobli,
  traveler, save sphere and shoopuf bindings. Check the scooter witness
  on page 54, `genk0100` 40 on pages 84–86 and `genk0400` 10–12
  on pages 70–77. **Open.** Verify the blocked path, conversation,
  disappearance of the blockade and both wharf approaches.
- **River and North Wharf.** The transition scripts `genk0600` (62),
  `genk0900` (63) and `genk1300` (67) have five exits to 61 or 66.
  In `genk1000` (64) worker 17 entries 2 and 3 lead to 66 and 61.
  Room 59 has no proven actionable crossing. Check the existing
  attendant choices, arrival on either bank, north-side Hypello and
  musicians if present, then room 65. **Open.** Record which transitions
  actually allow movement. No stop during an automatic ride is assumed.
- **North Bank 68 and North Bank Road 69.** `genk1500` 12 requests
  `5:7` for the collectors. `genk1600` 31 requests `22:8` for the
  meeting, with Tobli's lines on pages 67–73, page 75 and a possible
  transfer to Deck 206. **Open.** Check whether the meeting starts
  automatically, what happens on backtracking and the return to Celsius.

## Rehearsal, concert and return

- **Cabin 193 and 243.** `hiku3000` lines 48 and 49 or `hiku3500`
  lines 49 and 50 lead to `26:6`. The first has instructions 171–173.
  Worker `35:2` sets window 1 slots 1–4 for rhythm, fitness, synch
  and total on page 103. **Open.** Check
  rest, Barkeep, the approach with and without instructions, button
  cues, score, reward and return of movement. The field browser does
  not interpret the rhythm display. Check the landing offer from
  Brother 3 Talk 42 or Buddy 7 Talk 45 after rehearsal. Both offer
  page 231 and can transfer to Mission Select 176. Check refusal first.
- **Thunder Plains 96–99.** Mission Select `23:8` transfers to 96.
  `kami0000` worker `59:8` shows page 2. Check concert staff 13–17
  on the south side and `kami0300` 12–14 on the north. Check the
  agency front, counter and spectators 1–3 inside. **Open.** Confirm
  available paths before and after cleanup. If enabled, the distant
  tower viewpoint 46 requests `38:24`, page 24. It is separate from
  the earlier remote calibration control 47. Tower calibration is optional.
- **Fiend Haunt 248.** South line 76 leads to 248. Inside, `kami1000`
  line 17 leads back to 96. Monitored box 18 requests `12:6`,
  containing battle call 7002 and story value 4530. The sequence requests
  `9:8` for the fifth chest. **Open.** Check chests 5–9 as they appear,
  especially before and after the encounter. Verify manual approach,
  post-battle control, the exit and return to the bridge. Box 16 concerns
  the camera. No additional player switch or lift was established.
- **Show and aftermath.** Check bridge Hypello 10 and 11 and their
  checkpoint. Tobli 9 n148 Talk 12 offers page 249. Accepting can
  request `24:9` for `kamilive` 283, then movie player 286.
  **Open.** Verify cancel, acceptance, movie and subtitle coverage,
  and control on return. Check the Maechen crossing, `24:10` and
  pages 113–148. Engine Room 194 line 50 requests `36:4` for
  Leblanc. Return to Shinra, whose Talk 38 requests `24:11` for
  `ikaisphere` 265. Check the return to 242 and the chapter transition.
  Field labels cannot establish audible cutscenes or scene completion.

## Nonvisual test order

1. Use an English Chapter 4 save and experimental navigation. Press M
   for location, Shift+M for position, Grave to scan, Shift+brackets
   for categories and brackets for targets. Use P for distance,
   Backslash for directions and F6 for the beacon. Approach boxes
   manually and use the game's current action. Rescan after each scene.
2. Check the deck, Paine, Shinra and the four network calls. Test
   Buddy after three and four calls. Save before departure. Check
   optional connections again at each available story break, including
   Luca broadcasts and the Mi'ihen switch list and Call Rin prompts.
3. Follow the Moonflow pursuit through both banks. Confirm the meeting,
   return, rehearsal and landing choice. Save before accepting.
4. Check south, the Fiend Haunt and the return after battle. Check
   optional paths while available. Save before Tobli's show. Check
   Maechen, Leblanc, Shinra and the first controllable screen afterward.
5. Stop at the first missing prompt, stale direction, wrong destination,
   silent camera or failure to regain movement. Record the save point,
   faction, last objective, target, action, first useful speech, delay
   and actual result. Repeat from the preceding save. Offline tests
   cannot establish reachability, audible feedback or gameplay timing.
