# X-2 Chapter 1 after Gagazet

December 15, 2026. P2.9, main story, English, experimental navigation and
field text. **Speech-only completion remains unverified.** Fixed means the
offline evidence identifies a gap and the experimental reader now covers it.
Open means a specific gameplay observation is still missing. Minigames,
Celsius destination selection and the Floating Ruins route have separate owners.

## Evidence and limits

The read-only Steam archive was `data/FFX2_Data.vbf` (17,867,755,892 bytes).
The installed x86 executable had SHA-256
`6EA7F142F129A43BDAEA7EAABDA4477A9057E60D12FDAE367530C63E9A14CD69`.
No game, live probes, deployment or tester logs were involved.

- Replay with `python src/native/tests/ffx2_chapter1_replay.py "<game>\data\FFX2_Data.vbf"`.
  A missing archive, expected member, script identity or required binding fails
  the check. It uses the repository's VBF and event parsers. No game text or
  bytecode fixture is distributed.
- Under `ffx_ps2/ffx2/master/`, pair `jppc/event/obj/xx/name/name.ebp`
  with `new_uspc/event/obj_ps3/xx/name/name.bin`. Here `xx` is the first
  two letters. ATEL starts at EBP +0x40. PCs below are hex offsets in its code.
  A pair such as `10:2` means local worker 10, entry 2. Message numbers,
  rooms and entrances are decimal. Calls are hex.
- The sweep covers 102 selected scripts and 8,336 primary English message
  records. Two Luca transition scripts have no English bank. 500 records
  contain selector row zero. Two contain the four-place numeric marker.
  These banks span story states and chapters. A record can contain several
  pages. Presence in a bank proves neither display nor speech.
- **Fixed. Unnamed residents in every chapter.** A sweep of all field
  scripts found 406 Talk residents that the chapter tables missed. In
  game they read as "Person" and a worker number, for example eight
  sphere hunters in Guadosalam 81 and a Guado at the Macalania spring 109.
  The [field resident table](../src/native/ffx2_field_actors.inc) names
  them from their first Talk pages and location. A visible speaker or
  party identity still takes priority. Proper names are used only where
  the dialogue or an existing table identifies the person. Replay with
  `python src/native/tests/ffx2_field_actors_replay.py "<game>\data\FFX2_Data.vbf"`.
  It checks each script, worker type, Talk entry and model call, and that
  no two residents in one script share a label.
- Room IDs are inferred from literal map transfers (`D8 0011` or
  `D8 010B`, handler RVA 0x32a970), return entrances and area names.
  The area dictionary at `macrodic.dcp` +0x2c is separate from the room
  number. Confirm the live ID and script variant at each stop. Runtime names
  use script, code size, worker count, type, local and callback. A room
  number alone never selects a label.
- The [crossings](../src/native/ffx2_chapter1_triggers.inc) give each
  covered local, signature and label. 180 type 2 lines and 14 type 3
  rectangles use entry 4. Of 22 type 5 lines using entry 2, two perform
  map transfers. The [chest ranges](../src/native/ffx2_chapter1_chests.inc)
  cover 79 locals with model 0x5002, motion call 501B and reward call 015B.
  The live target must also be a Talk-enabled f002 on entry 2. No contents
  or unopened reward text are predicted.
- The current [name reader](../src/native/ffx2_nav_names.cpp) supplies
  fourteen fallback bindings only for the exact type 1 Talk actor and model.
  Model setters 0001 and 0134 resolve at RVAs 0x3196e0 and 0x31a980.
  A visible speaker, shop or party identity has priority. A formatted
  literal needs the complete first speaker line through the 03 separator.
  No scan into body text or a later page is allowed.
- Native type 3 dispatch at RVA 0x321230 uses a rectangle. Calls 0057,
  0058 and 0059 at 0x311c40, 0x312280 and 0x312030 set center, dimensions
  and height. The Talk test at 0x321648 uses the extra reach, then facing
  at 0x32175b. The callback resolver at 0x32f5c0 uses the table at
  0x95a4e8 unless overridden. Dispatch at 0x32f736 tests the channel bit.
  Rectangles use the shared route and beacon with manual movement, even
  with Auto walk on. A line-side test cannot establish arrival or facing
  here. The mod neither presses a button nor infers a successful climb.
- Ordinary pages (0064 and 006A), selectors (013B or 0069 and 006A)
  and numeric entry (0139) already have field readers. No additional
  hook or menu reader was justified. The three global clock markers
  `12 E2` are in Mi'ihen scripts. No mandatory Chapter 1 countdown
  was established. Unresolved icons and value records can still silence
  a page. No FMV or native-voice coverage is inferred.

## Exact reads for an authorized live round

Use these definitions with each open item. They describe later evidence,
not authorization to attach or run a probe.

- **Target read** records the room word at RVA 0x9f8510, script signature,
  local +0x2e, type, state +0x34 bit 0x80, flags +0xab and override +0x44
  before and after the action. Record controller 0xd924d8 +0x1e8 candidate
  local, reach +0x1f0, player XYZ, facing and actor floor +0x838. Compare
  worker geometry +0x558 (type 5 uses +0x284), center, height +0x1c and
  +0x30 through +0x38. For a box these are half width, rotation and half
  depth. For Talk include angle +0x3c and extra reach +0x40. For a line
  include both endpoints and type 5 monitor +0x28. Record the active
  channel and entry plus the destination room and entrance on a transfer.
- **Window read** takes the active slot from the eight pointers at RVA
  0x18ceb20. At first display, each input, confirmation and close, record
  active +0, slot +1, current page +0xf4 through the first 00/01/02,
  callback +0x130, state +0x144, enabled +0x146, kind +0x147 and row +0x148.
  Compare page preparation 0x39b9f0 and selector update 0x3926e0 with
  the spoken prompt and current row. For `12 30..4F`, inspect only referenced
  records at [0x12ef5b0 + 4 × slot] + 16 × index, type +1 and value +4.
- **Digit read** adds callback 0x392490, count +0x14a, lower bound +0x14b,
  current +0x150 and saved +0x154 to the window read. Compare first value,
  each moved place, each edited value, cancel and resumption. Check audible
  leading zeros and repeated digits with the user's punctuation settings.

## Besaid

- **Fixed. Village 127 and house 134.** Village `bsvr0000` local 48 jumps
  to 134 at 0x247d8. `bsvr0900` returns to 127 entrance 5. The exit now
  says Lulu's house. Rest is message 11 in house `3:2` at 0xe09.
  Village `8:2` offers the mission at 0xaf36 (178), then opens 179.
  Local 50 leads to Shop 133. Other covered stops are Lodge 129,
  houses 131 and 132, Great Hall 135 and chambers 137 and 138.
- **Fixed. Promontory 125, Ancient Road 123 and Beach 120.** The old
  browser ignored non-actor Talk rectangles. `bsil0600` local 40 at
  0x62143, `bsil0400` local 25 at 0x4862e and `bsil0000` locals 31 and
  32 at 0x1d579 and 0x1d61e supply the digit through 009E and show
  `12 30` in slot 0, message 61 or 9. Entry 2 requires channel 0.
  The events say Cipher clue or Beach cipher clue A and B. The letters
  only distinguish locations. The script supplies the value and order.
- **Fixed. Reaching raised clues in 120, 123 and 125.** Village
  messages 215, 222, 230 and 243 describe the climb action (`0B 36`),
  shore and pier. Climbing is hold the action button plus a direction.
  The mesh links the upper floor, so the route ends one short leg from
  the control. When a talk rectangle is more than 3 units above the
  player and the route is under 2.5 steps, the route adds "Raised. Hold
  X and move east to climb" (`climbHint` in `src/native/nav_field.cpp`).
  Live at Ancient Road 123: the pillar top is Y -36.96 and the ground
  -32.04. The hint spoke, holding X and east climbed, and Talk read "9".
  The Promontory 125 clue read "0" without a climb. Both Beach centers
  are in room 120 (spawn 1 is beside Crossroads). Clue B at (204, -67,
  390) sits on a ledge 30 units above the sand. The mesh joins them
  through near-vertical floor faces, so the route now splits there:
  "Then hold X and move north to climb" (`climbRouteText` in
  `src/native/nav_field.cpp`). Collision group 15 faces (Beach tower
  slope faces 1104 and 1105, Gagazet terraces) block plain movement, and
  holding X carries the player across. Those routes say "to cross".
  Auto walk stays off for such routes. Live: one climb reached clue B
  and Talk read "6". Two climbs and one crossing reached the far Beach
  chest, then auto walk arrived and "You scored Hi-Potion!" spoke.
  Clue A near (-457, -123, -343) needs two climb cues, then the
  "Raised" hint. Live, each step spoke, and Talk read "1".
- **Fixed. Crossroads 121 and Cave 190.** `bsil0200` local 10 model f087
  opens switch message 4 at 0x1fe5e. It now says Cipher door.
  `bsil0800` local 6 f095 opens 27 at 0x2085 and now says Sphere.
  Local 8 f094 is the separate Cave cipher switch when enabled.
  Lines 21, 22 and 23 request worker 16 entries 6, 7 and 8. The latter
  two open Wakka's conversation and return. The exit chain also covers
  Valley 122, Waterfall Way 124 and Village Slope 126.
- **Fixed. Lock feedback in 121.** Live with clues 1 and 4 read: the
  door says "Collected ciphers. 0, missing, missing, 9." (screen `0**9`),
  then "Enter the Four Ciphers:" and "0 0 0 0. Digit 1 of 4. 0.". Up
  speaks the whole value and digit ("2 0 0 0. Digit 1 of 4. 2."); left
  and right speak "Digit 3 of 4. 0.". A wrong code says "Nothing happens."
  Live with clues 0, 6, 1 and 9, the door spoke "Access granted!".
  At Cave 190 site `8:2` (0x23c5, message 28) the Cave cipher switch
  spoke "Enter the Four Ciphers:" and the digit feedback. Code 0619 there
  said "Nothing happens." (message 30), so this switch needs another code.
- **Fixed. Unreachable chest on Waterfall Way 124.** The far chest (worker
  30, centre -706, -377, 178) stands on a floor that the path does not link:
  its triangles form a separate mesh component about 217 units higher. Route
  requests used to stop at "No connected collision route to Treasure Chest."
  Now `separateFloor` (nav_zones.cpp) finds the zone's component, compares
  its height and names an Exit entity standing on it. Live: "No connected
  collision route to Treasure Chest. It is on a higher floor, reached
  through Cave." Reaching it from the Cave side is not checked live.

## Zanarkand

- **Fixed. Ruins 145 through Dome 147–149 and Cloister 153.**
  `zkrn0100` line 74 requests `63:2` with choice 48 at 0xa281.
  In `dome0700`, local 17 n115 explains the lift on page 23 at
  0x2e72. Lines 36 and 37 request `0:9` then `0:10` or `0:11`.
  These are Lift crossings 1 and 2 within the room. Local 35 transfers
  to Chamber 177. There, `dome0300` local 5 n115 opens anonymous page 3
  at 0xa19 and now says Tour guide. Local 3 calls `16:2` for choice 22
  at 0x361d.
- **Checked live. Lift handoff in 153.** Take a target read on each side of
  the moving platform, including local 22 entry 8 or 6, which crossing
  becomes active, player floor before and after, and whether control
  returns in time for the next direction. Check the transition to 177.
  Live with a teleport to 153 entrance 0: the scan lists 15 named
  targets, including both crossings, the Lift guide, the Treasure game
  attendant, Pacce, Hana, Taro and two monkeys. Auto walk to Lift
  crossing 1 says "Arrived." on the trigger. A position probe then
  saw controller 137 with no controlled actor for 1.7 seconds, and the
  player came back across the room on floor 784 instead of 1. Crossing
  2 behaves the same way. Navigation now says "Lift crossing ended."
  when control returns in 153 more than two steps from where the
  controller-137 hold began. A pause without travel stays quiet. Checked
  live 2026-12-26: both crossings say "Arrived." then "Lift crossing
  ended." about 1.5 s later. The next scan gives the new bearings. Walking toward the Lift guide
  can start the "monkey" scene, and the walk then says "Auto walk
  stopped: player control disabled". Auto walk to Chamber of the Fayth
  enters 177, and the scan there names the Tour guide, Cid, a
  Zanarkand visitor and four monkeys.
- **Fixed. Great Hall 152, The Beyond 178, Treasure Chamber 216.**
  `dome0500` rectangle 22 calls 010B at 0x383c for room 178.
  `dome0600` line 20 requests `11:2` for the riddle. `dome0800`
  line 12 requests `7:2` at the sphere approach.
- **Partly fixed. Riddle in 178.** Slot 1 message 12 at 0x2220 draws
  its rows in order 0, 2, 3, 4, 1. The field text fixture pins that
  order: each `10 3n` marker keeps its own text, and the reader speaks
  the row by the native cursor index. Still unchecked live: the final
  row, wrap, rapid reversal and confirmation against the directional
  links at +0x180 + 32 × row. No answer is supplied.

## Kilika

- **Fixed. Dock 180, Residential 183, Dona's house 244, Woods 70,
  Pilgrimage Road 71 and Temple 73.** `ptkl2100` locals 93 and 94
  reach Dona's house. `klyt0000` line 91 opens the trees prompt 54
  at 0x168c9, repeat 53 and continue 62 at 0x16c19. Messages 59–60
  and 64–65 give both parts of the guard-count rule. Line 105 requests
  `68:28`, message 8 at 0x11f45. `klyt0100` lines 111, 113 and 115
  request `104:9`, message 16 at 0x1aff0. These events now have
  destinations in the browser.
- **Fixed. Guard count in 70 and 71.** The four choices contain no
  count, so the password choice now opens with the number of guards
  standing at the checkpoint, for example "4 guards. The password
  is...". Odd means Carved Monkey and even means Craven Monkey. The
  count reads guard models 8277-8279 (n085-n087) within 66 units of
  the player when the choice opens. It never supplies the answer.
  Static check: `klyt0000` worker 105 entry 2 passes only choice 0
  (Craven, even). In `klyt0100`, worker 111 passes 3 (Carved, odd),
  worker 113 passes 0 (Craven, even) and worker 115 passes 3 at both
  asks (Carved, odd).
  Live actor reads, 2026-12-25, with random encounters held off by a
  test-only script: line 105 had 4 guards 29-61 units away (the
  Craven answer passed). Line 111 had 3 guards 30-35 units away and the
  next guard 70 units away (Carved passed, Hi-Potion). Line 113 had
  the regrouped 4 guards 29-44 units away plus 2 posted guards 11
  units away (Craven passed, Ether). Line 115 had 3 guards 22-27 units
  away at the first ask (Carved passed). At "The password! Once more!"
  two more guards joined 41-44 units away, making 5 (odd); Craven at
  that ask failed with "End of the road, League spies!" as the script
  predicts. Spoken live after the fix, from the room 71 autosave:
  "3 guards. The password is..." at line 111, "6 guards." at 113, and
  "3 guards." then "5 guards." at the two asks of 115. Room 70 uses the
  same count but was not replayed. The checkpoint scene clears the
  controlled actor, so the count anchors on field actor 0, the party
  lead.
- **Open. Alternate interaction in 70.** The same bank contains hidden
  path messages 73–74 on line 111 and a Jump icon on local 85 entry 4
  at 0x16426. Chapter 1 activation is unproven. If enabled on this visit,
  take a target read of 85 and 111 with a window read at entry, press
  and exit. Record the current story state and action binding first.

## Luca

- **Fixed. Square 167.** `luca0100` worker 10 message 140 describes
  approaching the window. Rectangle `48:2` at 0x11139 disables itself
  and requests `36:6` and `33:7`. The browser now names the Broadcast
  window and the two enabled staff (n114 and n129, setters at 0x778b
  and 0x7c98). Anonymous responses include 156 and 158. This only
  covers the window interaction. Balloon distribution is out of scope.
- **Fixed. Stadium entrance 156, Bridge 166, Square 167 and Outskirts
  169.** Locals 16 in `lchb0000`, 10–12 in `lchb1800`, 49–50 in
  `luca0100` and 22–23 in `luca0600` have destination names. The
  existing numbered fallback remains for ambiguous or alternate exits.
- **Open. Dock variation in 156–161.** `lchb0200` local 10 can transfer
  to 185, 275 or 156. Take a target read at that crossing and on return.
  Record which script and entrance are selected during the Chapter 1
  revisit. Check for the Square script variant as well. The 282 and
  295 variants lack the base script's Talk window.
  Live with a teleport to 158 entrance 0 from the Chapter 1 Bikanel
  autosave: the room is announced as "Luca - Dock 2". The scan lists
  Exit 1, Dock 3 and Dock visitors 1–3. Auto walk to Exit 1 says
  "Arrived." and enters 156 ("Luca - Stadium Entrance"), so in this
  state local 10 goes to 156. The 156 scan names the Bridge, Dock 5,
  both stadium basements and six visitors, with one numbered Exit
  left. The 185 and 275 branches were not seen.

## Mi'ihen

- **Fixed. South End 33 and Highroad 35–41.** The `mihn0000` through
  `mihn0800` bindings name both north and south routes, the Central
  stretch and the agency. Front 35 rectangle 56 goes into Agency 36.
  Exit 51 from North End 39 leads to Mushroom Rock. Numbered suffixes
  distinguish parallel exits with the same destination.
- **Open. Timed overlay in 37–39.** `mihn0400`, `mihn0500` and
  `mihn0600` contain `12 E2` at message IDs 2, 2 and 4, call PCs
  0x197eb, 0x8af0 and 0x12dad. No Chapter 1 start was proven. If one
  appears on the ordinary route, take a window read on first display,
  one second later and at dismissal. Include timer source 0x395d00,
  current story state, visible clock and first audible output. Leave
  chase and game-specific controls to the minigame phase.
  Live with a teleport to 37 entrance 0 from the Chapter 1 Bikanel
  autosave: the room is announced as "Highroad - Newroad, South" and
  no timed overlay appears. The scan names the Agency front, both
  Highroad north exits, three travelers, three chests and the Save
  Sphere. The overlay needs a mission state this save lacks.

## Mushroom Rock

- **Fixed. Road 42 and HQ lift 46.** `kino0000` lines 57 and 58 request
  `36:4`, choices 0 and 1 at 0xf309 and 0xf530. Clasko's local 3 n160
  opens empty message 111 before his named 112 at 0x1c9e. The mission
  offer and Clasko now have names. `kino0500` line 33 calls `18:2`,
  leading to Elma's introduction in `20:3` at 0x5458.
- **Fixed. Lifts in 42, 43 and 46.** On these twelve enabled rectangles,
  channel 5 entry 6 shows the bound `0B 35` action and Up or Down.
  Channel 3 entry 5 tests input 5 via 004D while inside. Both are
  required. The direction comes from `kino0000` locals 53–54 messages
  260–261, `kino0100` locals 45–47 messages 2, 102 and 103, and
  `kino0500` locals 26–32 messages 40–41. These events say Lift up
  or Lift down. They use the existing field reader for the button.
- **Fixed. Ravine path 43 and lower ravine 196.** `kino0100` line 50
  requests `30:4` and Buddy's sphere signal. Line 67 transfers to
  196 entrance 0 at 0x136c0. `kino1200` line 26 requests `18:3`
  for the meeting and choice 0 at 0x2db5. Line 27 returns to 43
  entrance 2 at 0xc67b. The ordinary road exits also cover Youth
  League headquarters 44 and Djose Highroad 45.
- **Open. Stacked platforms and fog in 43 and 46.** Take a target
  read before crossing, inside and after each lift, especially
  `kino0100` locals 45 and 46 near X -40, Z -599 on different levels.
  Check +0x34 bit 0x40, flags 0x28, channels 3 and 5, player floor,
  slot 0 prompt and active button name. Record whether the input
  reaches `47:5`, then `34:8` and room 46. Compare the return route
  during fog with the chosen collision floor. A disconnected goal
  must not report successful arrival.
  Live with a teleport to 43 entrance 0 from the Chapter 1 Bikanel
  autosave: the Foggy Fiend Frenzy panel speaks in full, including the
  objective. The scan lists 9 targets. Goals on the upper level report
  "No connected collision route", with the floor and "reached through
  Lower ravine". Lift routes are spoken directions only, by design for
  rectangle zones. At the lift the prompt speaks "C Up", then "C Down"
  after the ride. From the top, auto walk reaches the first chest
  through the fog, says "Arrived." and the chest gives a Turbo Ether.
  The return route was not checked.
  Room 46 by teleport to entrance 0: announced as "Mushroom Rock - HQ
  Lift". The scan lists 13 targets: lift pairs, the Lift approach,
  League members 2 and 3, Elma, a chest and the Mushroom Rock exit.
  Auto walk toward Elma starts her scene, and the walk reports
  "Auto walk stopped: player control disabled". Every line speaks with
  its speaker. The reward panel speaks "EXP earned: 0. Gil earned: 0.
  Glass Buckle x1. Garment Grid: Heart of Flame", then "Next" and
  "Exit". Elma then points to Commander Lucil at the top of the lift.

## Djose

- **Fixed. Temple 48, Reception 49 and Pilgrimage Road 47.**
  `djyt0100` lines 49 and 50 request worker 39 entries 10 or 14
  and 15. Registration check and Queue are now selectable. Inside,
  `djyt0200` Talk box 9 opens 16 at 0xc4c and 19 at 0xd63 using
  calls 0064, 0069 and 006A. Message 20 acknowledges registration.
  Great Hall 50 and quarters 51–52 have named entrances. On the
  road, `djyt0000` line 28 calls `21:7` for Gippal's interview,
  selector 0 at 0xa1eb and letter instructions at 0xb51d.
- **Open. Queue advancement and registration in 48–49.** Take target
  reads as each person moves, when exit 46 opens and at counter 9.
  Take a window read of slot 0 with the slot 1 speaker still open.
  Check all three initial choices, the two-row explanation branch,
  return and acceptance. Confirm the letter through the ensuing
  interview and dialogue before proceeding to Bikanel.
  Live with a teleport to 48 from the Chapter 1 Guadosalam autosave:
  the arrival scene speaks every line with speakers, the scan names
  the queue, residents, applicants, Youth League members, Registration
  check, Reception desk and Great Hall, and the queue thins as people
  leave. Registration check speaks "You gotta go register first."
  Auto walk to Reception desk enters 49. At the counter the prompt
  "Whaddaya want?" speaks with its first row, and confirming it speaks
  "Alright. Go on into the temple. Gippal will interview you." The
  other two rows and the interview remain unchecked. Auto walk from
  the temple start can stop on blocking residents; a second request
  from closer succeeds.

## Moonflow

- **Fixed. South Bank Road 57 and South Bank 58.** `genk0000` local
  3 n166 has an empty heading on page 2. Its Talk branches call
  `27:12` or `27:6` at 0x146f and 0x148b. Both lead to mission
  page 61 at 0xc700. The name is Hypello assistant. `genk0100`
  local 3 n148 calls `45:8`, then `51:71` for Tobli's introduction
  at 0x19deb. The browser falls back to Tobli if heading capture
  cannot reach it. The route includes South Wharf 60–61, North
  Wharf 65–66 and North Bank 68–69. The escort itself is separate.
- **Fixed. Boarding contacts at 61 and 66.** The n166 actors in
  `genk0500` local 3 and `genk1200` local 1 start with anonymous
  service messages 2 and 3. Both now say Shoopuf attendant. The
  slot 1 boarding choice 4 is at 0x626 or 0x942 on the south side
  and 0x37e or 0x665 on the north side.
- **Open. Bank transfer at 61 and 66.** The service can be unavailable
  on message 2. Take a target read at the attendant
  before departure, a window read of the boarding choice and the room,
  entrance and control return on arrival. Distinguish a ride request
  from a walking exit.
  Live with the Chapter 1 Guadosalam autosave and a teleport to 61:
  Auto walk reaches the Shoopuf attendant, Talk speaks the unavailable
  message "The shoopuf ish shnoozing. Come back after it ish awake?"
  and control returns. The ride itself needs a state where the shoopuf
  is awake.

## Guadosalam

- **Fixed. Town 81 and rooms 82–85.** `guad0000` labels the Data
  dealer, Shop, Tobli Productions, Time Capsule and through routes.
  Line 62 calls `18:7` or `18:8` for the Farplane guard at 0xf408
  or 0xf4df. This is a conversation event. It grants no passage.
- **Checked live. Chateau approach in 81.** Local 51 entry 4 has both a
  blocked scene and a conditional transfer. With the Chapter 1 Guadosalam
  autosave, walking onto the steps plays the blocked scene. The guards
  say "Authorized personnel only!" and "No solicitors!", both spoken,
  and control returns outside. Auto walk does not path to the entrance
  because it is a rectangle zone; the scan still names it. The transfer
  branch needs a later story state.

## Thunder Plains

- **Fixed. South 96, Agency 97, North 98 and Agency Front 99.**
  `kami0000` locals 73–75 and `kami0300` locals 48–50 name the
  connecting routes. `kami0400` box 8 enters the agency. The chest
  table covers south 52–54 and north 9 and 28–30. The tower dialogue
  at `kami0000` worker 64 entry 13 is a normal field page.
- **Open. South branch at 96.** Local 76 transfers to 248 in the
  shared script. Take a target read on the Chapter 1 visit including
  the line's active bits and monitor, with destination script and
  entrance if the branch is accessible. Tower calibration is excluded.
  Live with the Chapter 1 Guadosalam autosave and a teleport to 96, the
  scan lists eight targets: Guadosalam, three chests, the tower
  technician, the save sphere, Thunder Plains north and the agency
  front. No route to 248 appears, so the branch is not active here.

## Macalania

- **Fixed. North Woods 108 and Spring 114.** `mcfr0200` local 2
  page 0 at 0x645 and `mcfr1300` local 3 page 5 at 0x56d begin with
  09 30 and a literal speaker line. These now name Pukutak and Donga.
  The exits cover Woods 106–115, Agency Front 141 and Agency 142.
- **Open. Repeated conversations at Spring 109 and Campsite 113.**
  `mcfr0300` local 4 opens Tromell's pages from 8 onward.
  `mcfr0900` local 4 has O'aka's choice 42 at 0x2242. Take a target
  read before and after each conversation and a window read of the
  advancing page, choice and return. Check the active Lake Road branch
  versus the campsite branch and record any change in the available
  path after the pursuit scene.
  Live with the Guadosalam autosave and a teleport to 109: Auto walk
  reaches Tromell, the first talk plays his scene with every line
  spoken under his name, and a second talk speaks the later pages
  through "only that you forget us." Rikku and Paine then appear in the
  scan. Campsite 113 at this point has only the Calm Lands path and a
  Guado; O'aka's choice needs the later state.

## Bikanel

- **Fixed. Oasis 116 and western camp 234.** `bika0000` box 45 leads
  to 234 entrance 6. In `bika0800`, worker 38 page 320 at 0x4805d
  gives the formatted literal Picket. Model m267 at 0x47f58 requires a
  specific event binding because it is outside the person models.
  Nhadala's worker 8 calls
  `57:8` and pages 28, 40 and 41. Page 40 directs the player to the
  pilot. Local 11 n104 requests Pilot dialogue in worker 63. Its own
  named page 50 lies beyond the bounded Talk prefix, so it now has
  the fallback Pilot. Digging remains out of scope.
- **Open. Letter and departure in 234.** Take target reads for 38,
  8 and 11 before and after presenting the letter. Compare the active
  character and window for page 73 at 0x60fd3 and the destination
  selector from `63:8` at 0x60ede. Record the offered destinations,
  actual room and entrance. Do not equate the base camp with an
  available dig site.
  Live with a teleport to 234 entrance 6 from the Chapter 1 Guadosalam
  autosave: the arrival narration speaks, but the camp has no people
  in this state and the scan finds only a distant Save Sphere.
- **Fixed. Excavation results in 234.** `bika0800` page 51 draws the
  totals with `07 32` right-aligned values and dash dividers. It read
  "Total digs0" and spoke each divider. Layout 0x79acb0 moves the pen
  for `07 31` and `07 32`, so both now break the word, and dash-only
  lines stay silent. Live it speaks "Excavation Results Total digs 0
  Successful digs 0 Failed digs 0 Rank: Sandbox League".

## Bevelle

- **Fixed. Highbridge 170, Central 181 and New Yevon HQ 171.**
  `stbv0100` locals 43–44 link Central and Macalania. `stbv0200`
  local 45 leads to HQ. `bvyt0500` locals 48–49 return to Central.
  Baralai's local 5 n305 already has a speaker on page 24 at 0x127c.
- **Open. Access to Baralai in 171.** Take target reads of both
  approaches and local 5 before and after the introductory scene.
  Check the active callback, actor position and floor plus the
  window read at the first Talk. A later underground visit is outside
  this chapter.

## Shared window limitation

- **Fixed. Direction artwork, including Village 127 and Great Hall 135.**
  27 records contain `0B 40`. Examples include `bsvr0000` 67 and 270,
  `bsyt0000` 30 and `mihn0700` 2. The field reader used to drop the whole
  page for that icon. Token 40 is one animated icon: dispatch 0x50dab0
  cycles it through actions 0–3 (tokens 41, 44, 48 and 42) by the frame
  counter at 0x16d61b4. The readers now capture all four active bindings
  and speak them joined by "/", for example "Up/Right/Down/Left". These
  pages are not checked live.

## Nonvisual test order

1. Use an English main-story save after Gagazet and the Celsius briefing.
   Keep ordinary progression and preserve separate saves before the
   cipher hunt, Zanarkand lift and Kilika finale. Use M for location,
   Shift+M for position, Grave for a refreshed list, Shift+brackets
   for category, brackets for target, P for distance and Backslash for
   directions. With F6 beacon enabled, follow the turns manually for
   boxes. On arrival use the game's spoken binding or Talk as appropriate.
2. Prioritize Besaid. Find Lulu, rest, accept, then find the four clue
   events. Check each revealed digit, incomplete and complete reminders,
   the door, Wakka, the sphere and the return. Stop at a missed climb,
   missing place, silent prompt or stale target. Do not guess a code.
3. In Zanarkand follow the Dome, lift and guide through to the riddle
   and chamber. Repeat a choice rapidly and verify only the current
   row survives. Keep the pre-lift save if a route ends on the wrong floor.
4. Before the final Kilika mission, visit the optional stops above.
   Keep saves before the Mushroom Rock ravine and lifts, Djose queue,
   Moonflow offer, Macalania conversations and Bikanel letter. Visit
   Djose before checking the letter at camp. The Luca window requires
   its own active story scene. Do not advance minigames for these checks.
5. In Kilika find the voices, listen through both rule pages, and check
   whether the guard groups can be counted without sight. Check every
   road question including the repeat. Save before the final approach
   so that advancing the chapter does not strand an earlier check.
6. At a failure report location, target, last keys, last correct words
   and first missing or stale output. For the engineering round measure
   input through collection, queue, worker and first usable speech,
   plus data age, on the first request, a repeat, a crowded field and
   four rapid changes. Reject stale speech after a scene or transfer.
   Offline coverage ends at script data and synthetic reader output.
   Real reachability, input timing, audibility and completion need gameplay.
