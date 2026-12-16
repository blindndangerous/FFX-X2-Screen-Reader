# FFX-2 story minigames and skill checks

This is an offline inventory for reaching the main ending. It includes short
field challenges that can block a blind player. Ordinary battles, menu
tutorials, completion percentage and alternate endings are outside this route.
A required scene can have optional practice, rewards or a losing route.

## How to check the evidence

Room numbers below are event IDs. In the installed `data/FFX2_Data.vbf`,
read `ffx_ps2/ffx2/proj/event/jp/header/eventid.bin`. Each eight-byte entry
contains an offset and length for a NUL-terminated name. For example, entry
88 is `guad0700`. The area index 116 in that EBP is a different number.
Under `ffx_ps2/ffx2/master/`, use the repository VBF reader and
`extract_maps.parse_event` on `jppc/event/obj/xx/name/name.ebp`.
Use the matching `new_uspc/event/obj_ps3/xx/name/name.bin` and the US
glyph table. Here xx means the first two letters. Page numbers start at
zero. PCs are ATEL code offsets, in hex. EXE addresses are RVAs in the
[pinned Steam build](ffx2-addresses.md#binaries).

**Proven** here means a script operand, branch, record or native binding.
**Required** and **optional** are route inferences from objectives,
transitions, choices and later events. They have not been confirmed by a
playthrough or an exhaustive reachability proof. A timer search alone misses
scripted input loops. Of the 664 EBP names under that directory, 632 parsed
as EV01. The 32 exceptions were dnfr files outside this story route. The
English credits bank also differs from the field-page layout.

The paired CALL 0262/0264 search returned `mtgz1200`, `mtgz1400`,
`mihn0400`, `mihn0500`, `mihn0600`, `mihn0800`, `bika0600`,
`guad0000` and two test events. In room 81 the 15-second timer at
16d36 requests 9:9 on expiry, opening ambient page 73. It is not a
time limit for the infiltration. The list below also uses objectives,
input checks and progression flags for activities without a field clock.

## Chapter 1

- **Required traversal, no timed win found.** Luca concert and dock pursuit,
  rooms 184–187, `open0000` through `open0300`. The dock sequence uses line
  workers 14, 23 and 28 and battle triggers. No countdown start (0264)
  appears in those scripts. The later moogle balloon handout in 167,
  `luca0100` page 151, is **optional**.
- **Required traversal and race, winning the clock is optional.**
  Floating Ruins, 179, 210, 207 and 208. `mtgz1200` pages 29–32 teach
  the held action, page 4 gives the objective at eb79, and 0262 at fb69
  loads 360 seconds. `mtgz1400` restores the timer at 1388. Line 67
  stops it at 162f3 in the outer ruins. Both `mtgz1500` paths request the
  completion graphic at 14d6 and 18b8. Zero alone gives no result.
  See [the route and clock](ffx2-addresses.md#floating-ruins-mission).
- **Required puzzle.** Besaid, village 127 and island 120–126, cave 190.
  `bsvr0000` page 179 sets the search. Pages 208 and 222 give cipher
  clues. `bsil0200` pages 5–20
  represent collected digits, 21–23 the four-digit prompt and responses.
  Worker 10:2 gives access at 2031e or no response at 203b2.
  Do not confuse the second prompt inside `bsil0800` page 28 with the
  first door. The extra cipher search is **optional**.
- **Required story encounter, bonus answer optional.** Zanarkand 145,
  178 and 216. `zkrn0100` page 46 at 7fb2 sets the sphere hunt.
  `dome0600` pages 32–36 show that the party supplies the password
  (3ff3) before the next question (4067).
  Page 12 has the response choices. `dome0800` pages 3–7 lead to the
  sphere. Pairing monkeys in 149, `dome0100` page 47, is **optional**.
- **Required checkpoints, correct answers optional for progress.**
  Kilika, 183, 70 and 71. `ptkl2100` page 0 at 19c62 sets the heist.
  `klyt0000` pages 59–65 disclose the guard-count rule. Pages 8 and
  `klyt0100` 15–16 and 23 give the challenges and replies. Worker 111:2
  requests the rejection page at 210d8, then battle 1280 at 210fa.
  Workers 113 and 115 also have battle routes at 2163f, 21be8 and
  21cf7. The timed gate at the port belongs to a later visit.

## Chapter 2

- **Required positioning.** Celsius cabin, 193, with matching pages in
  243. `hiku3000` and `hiku3500` pages 110–112 offer to stop pushing the
  musicians for now. Page 112 is at 2c1f and page 0 at 82bc in the first
  script. `hiku2901` pages 45–48 introduce the dance. No score requirement
  was found. This is separate from the later rehearsal.
- **Required traversal, three uniforms.** Room 194, `hiku3100` page 0,
  specifies three. The events are Djose Highroad 45, `kino0400` page 0
  at 4a8d, Gagazet cliff and spring 217/218, `mtgz1300` page 2 at 91fb,
  and Bikanel camp to Oasis 234/116, `bika0800` page 195 at 1387e.
  The timed dig in page 41 at 5d868 is **optional**.
- **Required minigame.** Chateau Leblanc, 81 to 86, briefing in 87,
  back through 86 to 88. `guad0000` page 203 gives the recovery objective.
  `guad0600` page 33 at 540b directs the party to the boss's chamber.
  `guad0700` pages 6–7 identify Duty Calls. The game tests
  32 points after 15 rounds. Failure reopens the instruction sequence.
  The buyer hunt in 82, `guad0100` page 32, is **optional**.
- **Required trap and override puzzle.** Hidden passage 224,
  `guad0800` page 6 at c93e arms the trap. Pages 7, 9, 10 and 11 at
  cb05, ccf6, cee7 and d0d8 identify three overrides and a manual door.
  Avoiding every trap is not established as a success condition.
- **Required Bevelle descent.** 170, 181, 171, 174, 197 and 205,
  with links to 214, 215 and 213. `stbv0100` page 17, `stbv0200`
  pages 103–104 and `bvyt0500` pages 62, 72 and 79 cover changing
  the central lift destination.
  `stbv0300` pages 15–20 require three blue towers to unlock passage
  (5294, 52d6, d358). `stbv0600` page 0 teaches held-action crossings.
  `stbv0400` pages 11, 17, 20 and 24 cover signaling and stopping
  platforms. Worker 22:1 tests a safe position at 85d6, opens page 20
  at 8608 and checks 004d(7). Page 24 appears at 8969. Exits 30–33
  lead to 214, 215, 197 and 213. **Route-dependent** platform use
  remains distinct from the three locks. Which exit requires it is open.
  No global race timer was found in these rooms.
- **Optional.** Gunner's Gauntlet starts in 126, `bsil0700` pages
  68–71, with a decline choice before the objective at 3403b. Page 84
  offers a way out. The course runs back toward 120. Neither this score
  nor the later Cloister high score is a uniform objective.
- **Optional.** Mi'ihen chase and rescue, rooms 37–39 and 41.
  `missionsel` pages 4–5 describe the chase. `mihn0800` pages 0–5
  include the lost-sight timer and a declined retry. The other timed
  scripts use page 2 for time remaining. The separate Machina Mayhem
  challenge in Chapter 3 (`mihn0600` pages 0–3) also offers a decline.

## Chapter 3

- **Required Besaid temple visit, optional Gauntlet.** In 135,
  `bsyt0000` page 0 at 5183 sets the temple rescue. Pages 28–30 at the
  separate high-score menu (222d) include Done. During Chapter 3,
  worker 9:2 requires progress byte +0x19a equal to 11 at 2541 to
  show it. Choosing Run sets +0x192 mask 0x10 before sending the party
  to 136 at 2327. Normal exit 25:4 also reaches 136 at 6da8, with
  no course setup. In 136, `bsyt0100` pages 0–10 cover the rescue
  and 11–14 the optional challenge results. In 127, `bsvr0000` 42:1
  writes 11 at 2189f before the mission-complete effect at 21a25.
  The course becomes available after the story rescue.
- **Required gate attempt, optional practice.** Kilika 183,
  `ptkl2100` pages 3–11. Page 4 at 1c97e gives the rules. Page 9 at
  1cad7 includes leaving practice. Page 11 at 1cb57 is the real run.
  Pages 208–210 at 27c13, 27d22 and 27e2d explain the open gate and
  the second guard. Worker 87:6 checks 004d(5) at 27b96, both window
  flags 44 and 45 at 27ba3, then writes result 1 or 2 at 27bbe or
  27cc3. Practice flag 46 loops at 27ee3. A real failed run sets
  bit 0x04 at +0xa3f and transfers to 70 at 2857b. A perfect run is
  unnecessary. **Required follow-up** in 70, 71, 73, 74 and 77 includes
  the temple mission (`klyt0300` page 0 at bfc4) and blue flame route
  (`klyt0900` pages 0, 3, 10–11). The tree jump (`klyt0000` page 76
  at 16426) is a separate context prompt. Its necessity is unresolved.
- **Required Djose altar puzzle.** 48, 50, 53 and 55. `djyt0100` page 0 at
  fa1c and `djyt0600` pages 16–17 at 13fa require stopping the current.
  The password reward at pages 21–25 is a separate **optional** check.
- **Optional.** Luca tournament in 295/296, Sphere Break in 188/189.
  `luca0100_u` pages 0–1 (4281) give match results and qualification,
  including disqualification. Worker 20:2 transfers to 189 at 425d.
  `luca0600_u` page 53 includes Board airship.
  `missionsel` page 193 offers a dressphere.
  Pages 79–80, 106–109 and 148–150 instead identify the temple missions.
  No tournament qualification or practice match was found on that route.

## Chapter 4

- **Required observation.** Bridge 251, network 285. `hiku2903` page
  39 directs the CommSphere check. In `tusinsel` at story value 4100,
  worker 5:4 sets four bits of descriptor 0x01000032 just before the
  transfers. These are Besaid 127 at 10ae, Kilika Port 180 at 1684,
  Youth League 44 or alternate 247 at 257d (branch on +0xa29), and
  Bevelle 170 at 4aba. Worker 4:1 tests **all four** bits at 2b6–2eb
  before setting descriptor 0x0100001f byte 0 bit 0x02 at 2f7.
  Bridge 24:1 tests that bit at c855 and installs 7:31 instead of 7:29.
  Its interaction 7:32 requests 24:6 at 63fb, leading to story value
  4200 at ec8f. This checks the connections. No viewing duration is
  established. Later network choices are a separate branch.
- **Required pursuit.** Moonflow 57/58. Bridge pages 62–66 start the search.
  `genk0000` page 64 at d034 requires speaking to Tobli. Pages 24 and
  94–97 and `genk0100` page 54 cover the scooter chase. Related dialogue
  continues in 60 and 69 (`genk0400` page 47 and `genk1600` page 75).
  No countdown or capture score was found. Earlier wagon and
  ticket challenges in `genk0000` pages 59–61 are **optional**.
- **Required rehearsal on the ordinary route, score optional.** Cabin
  193/243, `hiku3000` and `hiku3500` pages 171–173 at 12dd0/12dfa
  give rhythm rules. Page 103 at 11403/113f8 reports four values.
  At 11458 the first script awards one of four tiers, including a result
  for zero through 49 at 1144c. Worker 26:6 calls result worker 35:2
  at 895b and sets descriptor 0x0100001f byte 0 bit 0x08 at 8d37.
  Cabin initialization can restore the bit at 7748. At story value 4400,
  bridge 24:1 tests it at c3af. With the bit clear, 3:37 and 7:41
  select conversation entries 38 and 43. With it set, 3:41 and 7:44
  select entries 42 and 45, which offer page 231 and write 4450 on
  landing at 53fe or 6a4a. No minimum score is tested there.
- **Required** concert cleanup in 96, `kami0000` page 2 at 1b5c8, is a
  fiend encounter. Later, bridge worker 9:12 offers page 249 at 827a
  and can request 24:9 at 82a3 to begin the show in 283, `kamilive`.
  Tower calibration in 96–98 is **optional** (page 21, `missionsel`
  pages 23–30). Do not route the concert through calibration.

## Chapter 5

- **Required crossing, route-dependent mechanics.** Farplane 221 to
  222. `ikai0900` page 22 explains flame contact and setbacks. Pages
  28–31 offer floating-island moves and a decline choice. Do not assume
  every entrance requires every island puzzle.
- **Required passage.** Road to Vegnagun 245 to 246. `wegn0000` pages
  2–16 give fragments, pages 17–20 request three, four and five notes
  (12e76, 166a8, 1b785), page 18 supplies the controls, and page 57 at
  2e3d9 describes the ordered pedestals. Pages 21–27 give the extending
  sequence. The required endpoint is passage to 246.
- **Route-dependent music and battles.** The three-note chain
  (workers 117–120) sets array 9 byte 0 mask 0x08 at 165cc.
  The four-note chain (121–125) sets byte 0 mask 0x20 at 1b3d0.
  The five-note chain (126–131) sets byte 1 mask 0x01 at 21a2b.
  The last two masks are also set at 31fcb and 32a6f after battle
  1024 at 31cc1 and 329e6 when getter 7035 returns 2. Both paths
  share subsequent event requests. These are strong alternate-route
  candidates for the latter two barriers. No equivalent battle setter
  was found for the first. Pedestal events 153–159 and 278 also have
  battle 1024 branches. Which approaches are physically reachable and
  whether all pedestal inputs can be skipped still need play evidence.
- **Optional.** Coached Blitzball (191, 254–256), Calm Lands games
  (100, `nagi0000` page 239), cactuar challenges (119 and 297–305,
  `bika0300` pages 30 and 140), Passage of Sand (284, `bika0600` page
  15 and countdown at 10011) and the ranch (212, `nagi0800` page 0)
  are separate activities. None supplies a required note or opens the
  Farplane passage. Alternate-ending inputs are not main-ending gates.

## Required story coverage

These statuses describe the experimental English reader. “Done this wave”
means synthetic coverage and evidence from the installed archive. Gameplay
timing, routes and audible output are unverified throughout. Ordinary text,
bound buttons and response rows still belong to the field reader. Named
approaches still belong to navigation. No other required countdown was
identified beyond Floating Ruins.

### Chapter 1 status

- **Luca pursuit. Already done.** Use the existing dock crossings, actor
  targets, battle and field readers. No victory clock.
- **Floating Ruins. Already done.** The existing race, clock, Jump and
  summit readers above remain the only owners.
- **Besaid lock. Done this wave.** Missing positions speak as “missing.”
  At the first door the four digits are spaced, including zeros. Movement
  names the focused place and digit. Approval and rejection retain their
  own response pages and get different tones. Raised clue climbs need a
  physical check. The optional second cipher is unchanged.
- **Zanarkand password. Already done.** The party gives the password.
  Native selector IDs 0, 2, 3, 4, 1 choose the spoken reply. No answer hint.
- **Kilika checkpoints. Needs live evidence.** Rules and the four replies
  already speak. No visible count is present in the choice. Identify which
  actors are in the group, including the repeat after worker 44 moves.
  The wrong-answer route includes a battle.

### Chapter 2 status

- **Cabin positioning. Done this wave.** Announce increases in the number
  of musicians across the threshold, out of three. Check pushing and
  alignment at the elevator by hand. Tobli is separate.
- **Three uniforms. Already done.** Existing targets, objectives and
  encounters serve Djose, Gagazet and Oasis. Verify the disguise gate after
  all three. No dig timer applies.
- **Chateau and Duty Calls. Already done.** Follow the briefing and score
  reader above. Failure leads back to instructions.
- **Trap and overrides. Done this wave.** The arming warning, choices and
  locked states use pages. An activated switch gives its number and total.
  Door opening has a separate confirmation. No safe trap route is implied.
- **Bevelle descent. Done this wave.** Existing lift, tower and lock pages
  include the two counts and final passage message. Gaol adds a lower
  tone for Signal and a higher one for Stop. These mark revealed controls.
  Platform position, crossing safety and the exit still need live evidence.

### Chapter 3 status

- **Besaid rescue. Already done.** Use temple targets, battle and rescue
  pages. The subsequent score menu is optional.
- **Kilika gate and temple. Done this wave.** Practice and real legends
  enable gate status. Both run conditions produce “Run now” and a high
  cue. Loss of the window gives a low cue. The real run needs a changed
  result to announce success or failure. Practice keeps its feedback pages.
  Jump and temple lift pages cue on reveal. The flame approaches and
  encounter outcomes already use navigation and battle speech.
- **Djose current. Done this wave.** Up and Down have distinct lift
  tones. The five labeled altars share a confirmation when power stops.
  A push without that change does not identify the solution. Check the
  intervening battle and return.

### Chapter 4 status

- **CommSphere Network. Done this wave.** Speak the current location
  and position among 15. Connection analysis, subchoices and return
  remain field pages. Verify pan and subject selection separately.
  A destination is not evidence of a completed connection.
- **Tobli pursuit. Already done.** Use current search approaches and
  witness dialogue. Rescan after each scooter scene. No score detected.
- **Rehearsal. Done this wave.** Each revealed scoring beat has one
  timing cue. The stronger beat is higher. Field pages retain instructions
  and the four result values. Copying Rikku for bonus points is outside
  the required route. Check response time before relying on the beat.
- **Thunder Plains cleanup. Already done.** The concert route uses the
  Fiend Haunt encounter, then the return and show prompt. Tower calibration
  and later New Cave codes remain optional.

### Chapter 5 status

- **Farplane crossing. Already done for text and approaches.** Flame
  warnings, choice pages, declines and named crossings are covered.
  **Needs live evidence** for moving island alignment and actual setbacks.
- **Road to Vegnagun. Done this wave for keyboards.** The reader names
  the current place, note, confirmed play, Back position and completed
  melody outcome. “High” distinguishes a starred pitch. Only revealed
  fragments and ordered sequences are read. **Needs live evidence** for
  pedestal timing, reset, the alternate battle branches and the final
  crossing to 246. No solution or automatic performance is supplied.

## Experimental mission reader

Only `FFX2_EXPERIMENTAL_FIELD_TEXT` adds these observations. The field
page reader owns instructions, legend, action labels, choices and reaction
pages. The existing mission observer samples changing numbers at PInput
and owns the race and Duty Calls HUDs. Other story pages, including the
gate legend in slot 3, retain normal speech. Plain T queries only a valid
mission display. Battle retains
its turn binding. Native callbacks copy fixed-size data and return.
The existing mission preparation worker formats speech and submits
`navAudioTimingBeep` to the FFX field timing voice. No new hook or mixer
is needed. F8, Navigation audio, Mission cues controls this voice in X-2.
It defaults to On. It does not mute speech or change FFX settings.

FFX's scripted completion assists cover Chocobo races, Remiem, butterflies
and Blitzball. Its Gagazet assist addresses throwing and swimmer positions.
None has a matching completion action for these X-2 mechanics. No assist
writes, input injection, forced result, hidden target or guessed jump
window are used.

### Floating Ruins cues

- **Proven.** Outer workers 47 and 48 open page 9 in slot 4 at 158e5 and
  15946. The ten-byte US page has action icon 0b 36 at byte 3. The
  current button name and “Jump” remain field speech. One 1320 Hz cue
  accompanies a fresh opening. The earlier held-action tutorial and the
  first gap have no such cue. See [clock and result evidence](ffx2-addresses.md#floating-ruins-mission).
- **Cue policy.** Automatic clock notices in the final 30, 10 and 5
  seconds use 660, 880 and 1100 Hz. Exact expiry uses 330 Hz. A missed
  threshold reports the current reading once. T and fractional zero
  have no tone. The summit effect still owns “Mission complete.”

### Duty Calls bindings

- **Proven.** In room 88, `guad0700` has 20 workers and 49853 code
  bytes. Worker 9:6 displays the objective in slot 1 at 936a and requests
  8:7 at 9397. At 1b35, 1b3b and 1b41, 8:7 initializes shared variables
  14, 15 and 17 to zero rounds, zero points and spot 1. It requests
  11:2 at 1bf6. The latter sets slot 3 value 0 from variable 15 and value
  1 from variable 14 with CALL 009e, type 0x2c. Page 7 opens at 96c8.
  Each of nine branches refreshes both setters without reopening the page.
  The US text uses 12 31 at byte 73, 12 30 at 102 and a terminator at 109.
- **Proven.** Slot 2 page 3 at 1d78 has Select spot and Massage icons
  0b 40 and 0b 35 at bytes 3 and 23, with a terminator at 36. Slot 5
  pages 4 and 5 at 1db5 and 1deb offer different point scales. The
  instruction uses the bound action name or “Confirm” if unavailable.
  No control or score prompt requires a game clock.
- **Proven.** Variable 17 receives 5, 6, 7, 8, 0, 2, 3, 4, 1 at
  1e47, 2aab, 372d, 43af, 501b, 5c7b, 68db, 753b and 8187. Each
  write precedes CALL 800f(spot + 1) by 60 bytes. Native 0x3350a0
  activates that object. Getter 004c tests directions 12, 14, 15 and 13.
  The diagonal branches use masks 9000, 3000, c000 and 6000 plus analog
  checks. Getter 004d(5) tests confirmation. **Inferred** from these
  inputs, the four diagonals are up left, up right, down left and down
  right. The other five are up, down, left, right and neutral center.
  Only the selected spot is observed. Variable 16 is never read.
- **Proven.** At 8dc9 the script tests round >= 15, then closes slots
  2, 3 and 5 at 8dd6, 8ddc and 8de2. The score >= 32 test at 8e7a
  requests 10:6 on success and 10:7 otherwise. Failure leads back to
  9:6 at 9685. No wait guarantees a final HUD sample. After observing a
  valid attempt the reader can take the final round and points from the
  same variables when both windows close. It requires round 15 and a
  possible gain of zero to five per remaining round. It never infers a
  result solely from closure or announces a reward.
- **Native evidence.** Variable access at 0x326c70 uses 0x3269d0.
  Descriptor bits 25–27 select bank 6 at 0x326ab8, case 0x326a21.
  The address is chunk plus u32 at chunk +0x20 plus the low 24 bits.
  Type 5 reads a dword at 0x326e8f. Workers 0, 8 and 11 share the
  descriptor table at +0x4d0. Descriptors 14, 15 and 17 are
  0x5c000020, 0x5c000024 and 0x5c000030, each with count one.
- **Cue policy.** Opening uses 880 Hz. A new round with points uses
  1100 Hz, no gain uses 330 Hz. A skipped observation reports totals
  without guessing the last gain. Final success uses 1320 Hz and
  failure 330 Hz. Rapid selection changes keep the latest direction.
  T reads a snapshot without a tone.

### Required story bindings

The [archive replay](../src/native/tests/ffx2_story_replay.py) runs from
the installed Gagazet replay. It verifies room IDs, script names, code
sizes, local counts, descriptor tables, page layouts and input branches.
[The native fixture](../src/native/tests/ffx2_story_fixture.inc) supplies
synthetic windows, descriptors and graphics. Neither test establishes
live visibility or correct timing.

- Besaid 121. After value resolution, slot 1 pages 5–20 have four places
  at bytes 22–25. Glyph 44 hex is an asterisk. Only the current page is
  used. Slot 3 has the four-place callback. Slot 0 pages 22 and 23 have
  lengths 18 and 19. The separate cave switch is outside this context.
- Cabin 193/243. Monitors 52–54 or 53–55 request 14:8, 16:8 and 17:7.
  Those entries increment shared dword 22 at offset 0. The first valid
  observation is a baseline. Worker 36:2 sets dword 33 at +0x2c to 2
  or 1. When dword 32 at +0x28 is 1 it shows layer 23, variant 0 or 1.
  Require visible layers 24 and 26 as well. Worker 31 scores these
  states differently. Cue the displayed beat once at 1320 or 880 Hz.
  Never synthesize a beat schedule. Inactive intervals stay quiet.
- Hidden passage 224. Descriptor 13 is 0x0100008f, count 6. Byte 1
  gains masks 8, 16 and 32 after the override animations at cb90, cd81
  and cf72. The door gets 128 at d1bf. Mask 64 alone is not the door.
  In Bevelle 205 slot 1 pages 20 and 24 both show icon 0b 37 at byte 3.
  Their lengths 18 and 16 distinguish Signal (880 Hz) and Stop (1320 Hz).
- Kilika gate 183. Require slot 3 and the current practice or real
  legend, including the run and view icons. Byte descriptors 44–47
  are bank six offsets 2–5. At 27ba3 both 44 and 45 must equal 1.
  The instruction expires after 100 ms in preparation. A fresh state
  retires previous automatic focus even after preparation. On real
  closure report a changed result byte 47 of 1 or 2 only. A repeated
  result from practice can therefore be silent. The field reader owns
  practice feedback. Woods 70 slot 3 page 76 uses Jump. Lift pages in
  77, 309 and 53 use slot 0 and retain the actual action binding.
- Djose 53. Each of 43–47 requests 20:10 on the deactivation path and
  sets mask 4 in descriptor 2, byte +0xe9 of bank zero. Only the rising
  edge confirms the change. The hidden target variable is never read.
- Network 285. In 11:2, layer 10 variant and shared dword 19 (+0x18)
  select row 0–14. Layer 26 Y and dword 20 (+0x1c) must both equal
  114 + 17 times row. Require both layers and slot 1 page 0. On
  confirmation the branch at 6262 copies 19 into 16 for worker 5:4.
  The fifteen branch targets establish the same order as Mission Select.
  Only the names and layer accessors are shared. Page 1 retires focus.
- Keyboard 245. Require slot 0 page 17, 19 or 20 and slot 1 page 18,
  visible layers 0 and 1, plus the active bar of markers 3–5, 6–9 or
  10–14. Worker 132 entries 2–13 put the selected pitch in shared
  dword 28 (+0x54) and show layer 25 plus pitch. The ascending scale
  is inferred from the note heights, displayed fragments and script
  comparisons. US glyph ec is a star. Read it as “high” for the upper
  Do, Re and Mi. No sharp or flat symbol was found.
- A play sets shared byte 62 (+0xa1) to 1. Hold the observed place
  through animation. Back on later places can restart the bar. The
  reader follows the revealed marker prefix. After observing final play,
  require 62 reset and both windows closed. Only then reduce the same
  three, four or five Boolean flags as 120:2, 125:2 or 131:2
  (descriptors 63–65, 66–69 or 70–74 at +0xa2 through +0xad).
  Never speak per-note correctness, predict a solution or claim that
  the physical crossing opened. A missed final confirmation or corrupt
  descriptor suppresses the outcome.
- Plain T reads a current gate, network or keyboard selection without
  a tone. F8, Navigation audio, Mission cues controls sounds. Disabling
  it preserves speech. No automatic action or new binding was added.

For a later authorized capture, compare the exact script and descriptor
table against [the bindings](../src/native/ffx2_story.hpp), the controller
bank at +0x2c, the current window and each layer through input, closure,
cancel and re-entry. Verify cursor settling, pressed-note transitions,
playback, gate timing, contact with switches and queued output age.
Use the [nonvisual procedure](ffx2-ingame-checklist.md#required-story-checks).

### Remaining live evidence

Offline checks use synthetic field packets and the [installed event replay](../src/native/tests/ffx2_gagazet_replay.py).
Missing events, pages, bindings or required inputs fail verification.
The following reads need a later authorized session. They are not runtime
instructions for the player. Use the [nonvisual checks](ffx2-ingame-checklist.md#mission-cues-and-duty-calls)
for saves and expected feedback.

1. At input 0x6b50a0 check main-story byte 0x9c5570, mode dword
   0x12ef654 and battle byte 0x9f68a0 all zero. Check u16 0x9f8510
   for the room. For the race compare the [clock, pages and banner](ffx2-addresses.md#floating-ruins-mission)
   and the lifetime of slot 4 through the contextual Jump action.
2. In room 88 check worker = [0xd924d8 + 0x1c], u16 [worker + 0x2e]
   zero, chunk = [worker + 4] and [worker] = chunk + 0x88, kind 1.
   Check chunk dwords at +0, +0xc, +0x20, +0x30 and +0x38 for 49853,
   0x4c4, 0xd2d4, 0xb34 and 0x88. Check u16 +0x34 for 20 and the name
   at +0x4c4. Confirm the descriptor table and compare u32 +0xd304
   with the active marker on all nine inputs, release and confirmation.
3. After 0x39b9f0 compare [0x18ceb20 + 4 * slot] for slots 2, 3 and 5.
   Check active byte +0, slot byte +1 and text pointer +0xf4 against
   the US pages. At [0x12ef5b0 + 12] verify type bytes +1 and +17 equal
   0x2c and dwords +4 and +20 are score and round. Compare with chunk
   dwords +0xd2f8 and +0xd2f4 before and after the last input, closure
   and retry. Confirm actual lifetime and update order across ticks.
4. Compare device 0x9c59ec and current keyboard or pad binding at
   [0x16bbec0] + 0x1a4 + 4 * (action + device offset), using actions
   4 and 5 and offsets 0 or 14. Compare label tables 0x9c0600 and
   0x9c00a0 with the spoken name.
5. Measure first usable speech and sound from input or page reveal,
   including capture, queue time, preparation, output and sample age.
   Check cold opening, warm rounds, rapid reversals, retries, an active
   speech backlog and field or battle transitions. The inherited timing
   voice drops commands older than 100 ms. Preparation separately drops
   tones already older than 100 ms. Neither bound proves end-to-end
   latency or audible output. A late prompt or a stale direction that
   prevents the next action blocks acceptance.
