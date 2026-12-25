# FFX-2 address evidence

## December 17 X-2 offline parity

These changes require `--ffx2-experimental`. The plain X-2 build retains
keyboard input. The pinned executable and synthetic callbacks establish
the offsets and reader behavior below. See the [Round 26 additions](ffx2-ingame-checklist.md#round-26-additions)
for the remaining gameplay, timing and audible checks. All addresses are RVAs.

### Field review, gil and routing

The shared dialogue review owner holds the prepared prompt. Plain T
first checks for a recognized mission or activity HUD. Otherwise the
field reader requires the same open main-story text slot, window,
source, page version and load generation. Preparation publishes the
slot and version together only after remembering an ordinary opening
prompt. Cues, choices even without focus, and later captures of the
same page leave T free for other readers. Number entry, Last
Mission and battle do not qualify. This leaves battle T and Shift+T
with their existing owner. F11 remains repeat with available detail.
Native voice detection is still unresolved.

The wallet getter at 0x20c1f0 reads 0x9ffce8. The reward path at
0x3718c6 checks the 999999999 limit. At 0x37191f the remaining gil
countdown is written separately before the wallet adjustment. G uses
the controlled field gate and the shared gil announcement.

U and F8, Navigation share Hide unreachable. The field worker uses
the captured floor, the existing route proof and category filter.
Missing floor data leaves destinations listed. Keep manual Event
crossings, treasure chests and Save Spheres browsable. Selection
already follows the same visit's target identity. Battle return
reuses the shared resume decision, then rechecks the destination
against the visible rows. A room round trip does not restore a stale
target.

### Main-story Scan

The earlier steal and gil observation did not cover all callers of
0x35f210. The Scan path at 0x35c150 calls 0x35b430 to populate the
display at 0xdb8200. The draw code at 0x357e40 checks active byte 1,
phase 4 and the visibility word at 0xdb7ce4. At 0x357f32 the extent
at +2 must equal 0x1000 before the name lookup for actor +4.
The existing battle message tick at 0x354da0 observes this state.
It copies the name and displayed data on the native owner. Closing
the panel, changing the actor or starting another battle invalidates
pending Scan speech.

- 0x35b508 through 0x35b548 populate HP, maximum HP, MP and maximum
  MP at +8 through +0x14. Draw sites 0x35f3d3 and 0x35f466 read
  those pairs. Selecting an enemy alone never supplies this information.
- 0x35f795 through 0x35f855 use the six effects at +0x18. Labels
  come from 0xa103b0 when 0xa103a8 is clear. While labels are busy,
  the reader defers the whole page and retries on the next message tick.
  Element IDs start at 0x3011 and effect IDs at 0x3019. Values outside
  0 through 3 have no spoken effect. The class ID at +0x1b0 uses
  table 0x9f8194. The description at +0x1ac reaches 0x35fa69.
  Missing optional text is omitted.
- The loops at 0x35f570 and 0x35f8f0 draw every occupied icon in two
  24-slot strips at +0x28 and +0xec. Byte 0xff means empty. The
  captions at +0x24 and +0xe9 rotate independently of those icons.
  Each eight-byte cell stores a signed value at +2 and a localized
  label pointer at +4. Capture only when the occupied count matches
  +0x25 or +0xe8. Stat icons 0x14 through 0x1a show the absolute
  count at 0x35f5e2 alongside the sign-specific label.
- The first strip uses active effects (0x35b61c and 0x21d620).
  The second uses the resistance getter (0x35b7fe and 0x21d6e0)
  with the 0xff condition at 0x35b810. The status path clears
  affected bits for this value at 0x224d16 and 0x224d40. This
  establishes the immunity strip independently of popup label 2.
  The worker decodes copied labels once per Scan page.

### Battle results

The existing result opener at 0x3712c0 accepts reward source 2.
Keep its original totals, AP and loot through the countdown. After
0x370390, the state at 0x12bed90 determines which changes to read.

- 0x371560 initializes level markers at 0x12beec8 to 0xff.
  0x3717c4 starts the banner at frame zero after the EXP threshold.
  The skip path at 0x3706d2 advances active markers to frame 15.
  The reader checks up to three displayed members using count
  0x12bdb0c and the existing roster. States 9, 13 and 14 cover
  counting and skip. The reader samples the markers on open so a
  leftover frame 15 cannot announce a new level. An unchanged banner
  speaks once.
- State 14 can offer Next or Exit, selected at 0x37071d and
  0x37072a. State 19 offers Exit at 0x370b3b. The draw path at
  0x372c66 and 0x372c82 checks the visible word at 0x12bee04 and
  uses encoded text through 0x18ce9b0. Read that prompt once per
  visible confirmation state. Leaving the state or hiding the prompt
  allows the next appearance to speak. State 0x18 ends review.

### Controller

The shared SDL thread, command router, binding writer and XInput
bridge handle experimental X-2. The DirectInput and XInput decoders
at 0x6bd2b0 and 0x6bd480 call 0x6bce30 at 0x6bd45d and 0x6bd71c.
The keyboard and mouse callers cannot receive pad writes. The XInput
decoder writes the four axes at +0x370, +0x37c, +0x374 and +0x380,
then button bytes +0x398 through +0x3a7. Calls at 0x6bd4ab and
0x6bd6f1 reach the GetState and SetState import thunks at 0x74e7ba
and 0x74e7c0.

The bridge needs both imports and all three pad hooks. View arms
one mod command. Ordinary play keeps directions and the right stick.
Only the experimental navigation build includes the `Controller X-2`
settings section and binding rows. FFX starts the SDL owner before
installing input hooks. X-2 publishes bridge readiness first. Its
commands use the existing keyboard handlers. The physical gamepad,
native device selection, rumble and gameplay timing still need live
verification.

### Offline timing

The native fixtures time input or callback entry through the prepared
speech sink. On this host, filtered lists took 0.239 ms on the first
single-row request, 0.206 ms warm and 2.360 ms for 127 actors in
500 slots. Four busy requests took 1.854 ms to capture. The first
prepared output came at 3.424 ms and the last at 9.531 ms.
The comparable unfiltered burst finished at 6.258 ms.

The first Scan with a rejected queue claim took 0.235 ms in capture
and 0.320 ms through first prepared output. A warm page took 0.142 ms
through preparation. Four rapid replacements with 48 icons each took
2.534 ms in capture and 2.674 ms through first prepared output.
Only the current page spoke. The 38-row reward case took 0.452 ms
in capture and 5.399 ms through first prepared output.

Use one 60 Hz update (16.7 ms) as a local regression budget for these
bounded synthetic cases, including the four-request burst. The fixtures
drain a controlled queue. Elapsed time through preparation bounds the
age of data copied during the request. It excludes earlier native
readiness, live scheduling delays and the screen reader. Check those
separately during gameplay.

## December 16 X-2 round 25

Round 25 used the Upper Tier autosave at 001:56:25. The second run won
the Leblanc fight on Wait and Slow. It reached the first switch after
the clock expired. The changes below need [round 26](ffx2-ingame-checklist.md#round-26)
with the experimental build. Addresses are RVAs in the pinned X-2 image.

### Battle commands and popups

Session B recorded 13 label-1 popups without a spoken outcome. The
target byte and label are independent of the numeric flags. Capture
the target's name even without HP or MP and say “Miss” for label 1.
Label 2 uses sprite 0x29. Neither the sprite number nor these sessions
establish Guard or Immune. Keep its numeric log. Development builds
record up to 12 unresolved popup contexts with target, command, flags
and hit count.

At 20:36:07 the Hi-Potion line reported 1000 for Paine at 1/241.
The result at 0x2428e0 calls the HP update at 0x242b6c. The update
at 0x21b750 clamps to maximum HP (+0x384) before the popup call at
0x242df3. Pair the party member's HP (+0x3b4) at entry and popup
only for the same actor, target, command, generation and parent call.
A nested application restores the enclosing state. Only the native
owner retains the actor address. The worker reports the gain from
zero through the nominal amount. Unpaired popups keep their amount.
Development builds record up to eight HP restore samples with the
native amount, paired values and whether the comparison succeeded.

The command help reader saw 0xff at 20:32:00 and 20:40:54. This is
an empty cell with no kernel row. Focus now says “Empty” once.
In the installed 0x8c-byte command records, +0x26 gives 4 for Power
Break (0x3065) and Flametongue (0x3069), zero for Trigger Happy
(0x3032) and Swordplay (0x301f). List draw 0x356d2b and validation
0x21a8bb use 0x21acd0. Exclude HP costs (+0x14 bit 28). Account for
free casting (+0x434 mask 0x2000), half and one MP (+0x654 masks 4
and 8) and double cost (+0x650 mask 0x20, categories 1 and 2).
Positive MP belongs to the name. Autodetail adds help and F11 repeats
the full line.

The grouped hook at 0x359b90 observes failed main-story command checks.
Only the Confirm returns at 0x35091a, 0x3514c6, 0x351dd7, 0x351e8d
and 0x351f00 qualify. The native branches play error sound 3. Ignore
automatic selection, successful checks and other actors. Compare MP
(+0x3b8) with the effective cost unless the bypass at 0x9f68c5 is set.
Speak “Not enough MP.” for a shortfall and “Unavailable.” for other
rejected skills. Development builds record up to 16 such decisions.

### Mission clock

At 20:51:12.853 and 20:51:14.904 the outgoing map request and incoming
resource load spoke the same 122 seconds in generations 4 and 5.
The preparation worker suppresses the same accepted automatic time
in the opposite room on the next generation. Plain T remains explicit.
At 0x3272a4 through 0x3272df the last tick clears both counters and
mode. Accept stopped zero only for an already tracked clock with the
same visible timer page, scene and generation. A cold zero cannot
start the timer. Development builds record up to
eight final transitions with the room, epoch, mode, seconds, frames and
page visibility. Live page lifetime at expiry still needs confirmation.

### Base recovery, entrance and switches

The recorded fall at X 251.2, Y 765.9, Z 40.2 fits mtgz12 face 108
within 0.04 vertical units. Its lower shelf connects to the Base climb
8 terrace through three climb edges. The installed replay checks
111/229 to 107, 196/228 to 193 and 1217/224 to 120. An extra lower
ledge uses 200/234 to 198. The Event row says “Fall” on the lower
shelf. Rescan on each landing. No automatic movement crosses the gaps.

At X 88.5, Y 509.9, Z 128.6 the race position fits face 1451, beyond
the entrance jump. A scan on face 312 still names the jump. From Race
climb directly to the enabled doorway (65) or interior line (49),
the worker prefixes “Entrance jump crossed.” once for that transition.
Development builds log up to 16 rescans from jump 6, the lower route
or Race climb, including the floor, player position and next guide.

The Passage script mtgz1400 has 11916 code bytes and 50 workers.
Local 17 entry 2 at 0x1df9 tests byte 0x9a mask 0x20. The unpressed
branch calls worker 7 entry 3 at 0xf04. Calls at 0xf22 and 0xf34 open
“Mysterious Switch” in slot 2. The choice at 0xf4c offers “Touch it.”
and “Never mind.” The first choice sets the bit at 0xf9a. Local 18
uses mask 0x40 and worker 7 entry 4. The archive replay pins both
dispatches, the first prompt, choice rows and both progress writes.

Native evaluation at 0x321648 through 0x321767 considers enabled Talk
on Confirm. It uses reach +0x40 plus controller +0x1f0, controller
position +0x218, player facing +0x34 and angle +0x3c. Selection
+0x1e8 is transient. Retain the reachable walk marker. Use the enabled
control's center and a conservative radius for the turn or Confirm cue
on Backslash. Hide the two redundant A/B events only while the chapter
one guide owns this script. Missing geometry or facing never authorizes
a Confirm cue. Up to 16 explicit switch routes per development run
log floor, pose, center, reach, height, angle and facing. The cue does
not issue input or claim that the game accepted it.

## December 16 X-2 round 24

### Floating Ruins Base

The installed mtgz12 mesh has two group-15 spans. Jump 6 leaves face
1225 through 1325. Faces 1312 and 1313 are a small, connected landing.
Jump 7 leaves 1313 through 1327 for the terrace containing 185. There
is no separate climb 7. Holding the jump key across both spans can leave
the player at climb 8 before the next scan.

Round 24 reached the approach to 9 at 18:28:49.247. Grave still had
9 at 0.4 steps north, then 11. The slip returned to the lower terrace
at X 233.5, Y 689.4, Z 84.3. This position fits face 183 within 0.03
vertical units. Recovery led to 10 and then 12. The other live faces
were not logged. The installed-floor replay uses representative faces
281, 71, 1472 and 65 for the approaches to 9, 10, 11 and 12.

The preparation worker remembers a completed route only for the same
ledge in the current field visit. At that edge it names the next objective
and tells the player to finish the move. The reachable rim still owns
distance and route. On a later terrace the first row names intervening
steps as crossed, in order. The lower recovery detour is never a numbered
step. The next review speaks just the active approach. No timer, extra
scan or assisted input. The new replay covers the 0.4-step repeat,
a single and multiple crossed steps, the slip, recovery and a new epoch.

### Battle help and inventory

The English command table entry 0x3032 contains icon 0b 33 at file
offset 0x134ef. The battle command hook copies the saved HD binding
with the help using the same icon reader as Abilities. Main-story
action 10 maps to key 31 (D) or pad 16 (RB) on this setup. A missing
or blank label falls back to the logical right shoulder button.
Autodetail and F11 use the same owned command line.

Battle callers at RVAs 0x356c95 and 0x3602fa use 0x220ba0. It searches
68 word IDs at 0x9ffe50 for the first match with a positive byte count
at 0xa00050. One copy is excluded if the reserved word at 0x9f847c
matches. The native command hook copies those three bounded fields on
item focus. The existing worker performs the lookup and uses the list
reader's quantity format. Unreadable stock leaves the name and help.
The fixture replays the saved inventory in its actual slot order,
a changed count before draining, a reserved last copy, the three
enemy names and the Trigger Happy menu sequence. Enemy target HP
remains hidden without Scan. Shift+H and ally target HP support triage.

### Leblanc evidence

All fight values here are offline data. The encounter mtgz12_229 has
IDs 0x10f1, 0x10f7 and 0x10fc at 0xbc18. In the English monster table
the corresponding records have 200-byte stride. HP and MP are at +8
and +12. Defense, agility and evasion are at +18, +21 and +23.

- Ormi has 130 HP, 10 MP, 72 defense, 42 agility and 0 evasion.
- Logos has 100 HP, 25 MP, 0 defense, 72 agility and 36 evasion.
- Leblanc has 120 HP, 320 MP, 8 defense, 52 agility and 20 evasion.

Love Tap on Ormi occurs three times and once on Logos. There is no
corresponding HP restoration line. Monster command 0x40f5 has 255 and
40 at +0x4b and +0x63. Haste (0x3176) uses the same pair with 254 and
50. Regen uses +0x4a and +0x62. Cure uses +0x28 mode 6. The evidence
supports a speed buff. It does not establish each successful application.
Rikku's two hits and Paine's one hit took 5, 7 and 16 HP from Ormi.
In 36 seconds between Rikku's first prompt and Paine's prompt the
opponents had already used Sonic Fan and Love Tap.

The preserved Upper Tier autosave (SHA-256 prefix 7007B81E) has the
room at file offset 0x40. Player records start at 0x81f0, stride 0x80.
The command AP reader at 0x20c2b0 uses word index class times 0x350
plus the low 12 bits of the ID, from RVA 0xa01240 (file 0x8d70).
Compare the saved AP with command record +0x86. The party starts full.
The later Shift+H sample of 130, 210 and 209 was after incoming hits.

- Yuna, level 2 Gunner, 163 HP and 21 MP. Trigger Happy is 30/30 AP
  and costs no MP. Potshot is 4/20.
- Rikku, level 4 Thief, 244 HP and 41 MP. Steal and Pilfer Gil are
  learned. Borrowed Time is 24/100.
- Paine, level 3 Warrior, 241 HP and 22 MP. Sentinel, Power Break and
  Flametongue are learned. The last two share Swordplay category 6 and
  cost 4 MP each. Armor Break is 0/30 and Ice Brand is 13/20.
- Item IDs at 0x7980 are 0x2000, 0x2006 and 0x2001. Counts at 0x7b80
  are 41, 6 and 1. Battle focus went from Potion to Hi-Potion before
  defeat. Match stock by item ID because menu order differs from save order.

Config starts at Active, Normal and Default (file 0x7810, bits 11 and 1
clear, speed byte 0x782b is 1). The menu starts at depth minus one,
opens the command row at depth zero and increments for nested lists
and targeting (0x35aff9, 0x35e54a, 0x35c642, 0x35c443). At 0x35e5bb
an active actor and nonzero depth request a pause. 0x234ab0 gates the
request on Wait via 0x20c600. The ATB update checks 0x9f7817 at
0x234448. Startup reads speed at 0x20786a. Select Wait and Slow before
the fight. Check actual battle timing, screen-reader delivery, the win
and race progression in [round 25](ffx2-ingame-checklist.md#round-25).

## December 16 X-2 round 23

### First scan after a jump

In Floating Ruins the route reached Jump point at 16:41:10.504.
The reported Grave press at 16:41:14.875 produced only an input stop.
Backslash at 16:41:16.712 said “Select a destination first.” The next
scan found Climb point. A non-function key requests a speech stop even
when the input guard declines it. The log identifies neither the key nor
the live floor, controller flags or last movement time at that stop.

Two silent paths reproduce offline. Control withdrawal without an active
walk clears the last movement sample. A sample older than 250 ms also
fails the ordinary field check. Grave used that check before dispatch,
so it could never reach the unavailable response. Grave now shares
Backslash's field guard. Capture still requires a fresh controlled pose.
If control changes after capture, preparation replaces a same-generation
scan with “Field changed. Scan again.” once. A new generation still
retires the request. The fixture changes from face 1348 to 549 before
the first fresh movement callback and checks refusal, Backslash and
rescan. These faces are replay inputs. The specific live cause is inferred.

### Damage and KO order

All five logged KOs preceded the killing damage, including Logos (14),
Rikku (32) and Paine (11). Each pair had consecutive speech sequences.
In the installed executable the per-target result at RVA `0x2428e0`
passes target argument 2 to death at `0x242d29` (return `0x242d2e`).
It can then skip the popup or call it at `0x242df3` before returning
at `0x242e0b`. For that caller and parent hook only, keep the confirmed
latch edge and copied name on the native owner until result return.
The popup keeps its original capture point. A KO without a popup still
goes to the battle speech owner on that return. Other death callers report
immediately. Nested results preserve the enclosing observation. Encounter
changes retire it. No timer or extra update is required.

The fixtures check prepared lines and their order. Actual landings,
screen-reader delivery and the race after Leblanc need the
[round 24 checks](ffx2-ingame-checklist.md#round-24).

## December 16 X-2 round 22

### Bridge and field navigation

The first Elevator route began at 14:16:13.648, 1.206 seconds after F8
closed. The stop at 14:16:14.511 reported movement, age 640 ms, room 182,
local 37, controller 139 and zero flags. State 139 passes the controller
check. The reported failure was saved from the gap. The old expiry check
reported a missing pose even if movement had already returned.

The installed `hiku2900` script explains a rejection on return. Crossing
54 runs from (-13.11, 17.25, -95.45) to (-18.28, 18.98, -93.99).
Entry 2 withdraws control (0x5e), requests and waits for player entry 10,
then restores control (0x5d). Entry 10 places the player near
(-16.735, 15.082, -62.891). This moves the player about 32 horizontal
units. The old two-step limit was 22.26. The previous stationary fixture
could never reproduce that rejection. The native log lacks coordinates,
so the exact live trajectory remains inferred.

For the Bridge elevator alone, allow the scripted transfer from within
5 horizontal and 3 vertical units of the crossing midpoint to within 2
horizontal and 2 vertical units of the landing. These are mod tolerances.
Keep the ordinary two-step limit elsewhere. A witnessed withdrawal survives
a null-actor sample during reattachment. No assisted input during the gap.
Only fresh movement with the original actor, room, generation, floor,
camera and target can request a new route. Keep the 3-second ceiling and
manual cancellation. The fixture checks the observed 640 ms gap, a pad
sample before movement and a similar displacement elsewhere that must stop.

The old nearby line was unconditional. The route packet now carries the
controller position and player worker angle. Preparation applies the same
wrapped strict angle comparison used by Auto walk, gives a camera-relative
bearing to the Talk center and distinguishes facing, turn needed and
unreadable facing. No claim about which actor a later Enter will select.
A field cut can invalidate the hotkey guard before dispatch or retire a
request during preparation. Backslash can report unavailable field control
or a changed field without reusing a stale route. New generations still
retire old requests. Input silence alone does not identify a key.

Engine Room local 54 sits near Z -146. Facing into the room from there,
positive X is right. The four chest setups at locals 15–18 use X/Z
(-14.24, 367.12), (14.16, 367.39), (-15.55, 325.94) and (15.88, 326.16).
Their names use far left, far right, near left and near right from the
elevator. Selection, P and route speech share these identities.

### Floating Ruins recovery

The rounded Shift+M readings (258.6, 694.1, 75.6), (229.3, 688.6, 85.5)
and (224.3, 687.6, 85.8) project onto faces 179, 183 and 113. The table
omitted their entire connected terrace, explaining the empty Event scans.
The installed floor flood includes 113, 169–183, 192, 201–203 and 211–213.
After elevator progress, Event offers “Return to Base climb 9”. Face 113
meets wall 209 at (211.58, 683.38, 81.11). Face 210 leads to 1467 on the
climb 9 terrace. The guide waits for the actual landing. It also accepts a
later terrace if continued movement already reached climb 10. The replay
checks the route stays on the lower floor. The high drop now names the
observed diagonal input, holding the bound action with Up and Right.
Releasing the action remains the optional chest drop.

### HD Remaster system menu

The 14:05:41 Escape produced only input silence. The round 22 screenshot
record identifies the five English home rows in order. The installed X-2
movie includes `EscMenuHelpTextRefresh`. RVA 0xa6b2a registers 0xa52c0,
which looks up page and row and queues 0xa5270 at 0xa53f4. The callback
consumes argument zero as a help record. The two tables at RVAs 0x92a408
and 0x92a520 begin with five 8-byte records, help IDs 0x4fc through 0x504
in steps of two, page 1, rows 0–4. The matching captions passed to
`setHomePage` at 0xa56fb have the preceding odd IDs.

The movie pointer lives at RVA 0x9d10d0. The setter at 0x52aa00 writes
the visibility byte at +0x70. Show, Escape close and Resume call it at
0xa6e6b, 0xa6de6 and 0xa6bbb. Both builds check both hook signatures and
ignore other movies. The menu worker receives only a row or visibility
event and a revision. Later focus or hide retires queued speech. No row
is inferred from a key. This covers the main-story English home page.
Submenu values, popup choices and live callback timing remain unverified.
See the [nonvisual retest](ffx2-ingame-checklist.md#round-23).

## December 16 X-2 round 21

The installed-image checks in `ffx2_celsius_map_replay.py` pin the following
transitions and the Celsius archive facts. No new detour is required. Both
X-2 builds use the top menu change. The other changes are experimental.

- Main menu Cancel tests bit 0x40 at RVA 0x3732c5 and commits phase 0x16
  at 0x373302. The current top-menu callback captures only 5 to 0x16 in
  the main story. The worker speaks "Main menu closed" once. Character
  selection and submenu returns follow other branches.
- The HD Remaster overlay remained silent in this build. See the round 22
  native bindings above for the separate X-2 home reader.
- In battle phase 1, T identifies the active ally with "Command: Rikku"
  or answers "No active command." between turns. Target selection may
  independently speak an unprefixed name. Round 21 recorded no physical
  key identities. The time of the reported missing request is approximate.
- The party survival test at 0x21ef70 returns 1 for zero survivors at
  0x21f01d. The caller sets phase 0x1b at 0x21e891 and stores the result
  at data RVA 0x9f84b5 at 0x21e898. The result-1 entry at 0x21ee20 goes
  to 0x21e935. With scripted-loss bit 9 clear the game sets result +2
  to 1 at 0x21e960 and advances to 0x1c. See also the bit test at
  0x31b71e. The existing input callback checks phases 0x1c through 0x26
  after battle start and requires both bytes. On successful capture the
  watch disarms. The battle worker checks the episode and speaks "Game over."
  without waiting for the title menu. Individual KOs cannot trigger it.
- The Bridge stop occurred 609 ms after the last good field tick. The
  request had already started 1.674 seconds after closing F8. The log
  proves controller 137 with flags zero in room 182 on the elevator route.
  It does not establish F8 as the cause. Only this script-bound destination
  and controller state can retain a request beyond the usual 600 ms,
  up to the existing 3-second arm limit from the last valid tick. Input
  stays neutral. A movement tick must verify the actor, room, generation,
  camera, floor, displacement within two steps and unchanged target.
  Round 22 adds one verified scripted displacement exception above.
  The worker then computes a new route. A pad read alone cannot resume
  steering. Manual input still cancels.
- Deck page 111 in hiku2800 and hiku3200 uses action 10 (0b 33), a
  space and Zoom. The slot 5 legend in rooms 206 and 219 uses the
  resolved binding in "Zoom. Press D." Engine Room hiku3100 locals
  15 through 18 each have a Talk entry 2. Their reward messages span
  187–191, 192–196, 197–201 and 202–206 respectively. Distances rounded
  to a tenth of a step are insufficient to merge these four interactions.

## Chapter 3 field interactions

The [Chapter 3 tracker](ffx2-chapter3-gaps.md#evidence-and-limits) records
the installed archive checks and remaining live work. Kilika's lift and
tree jump and the Cactuar Nation prompts use type 3 crossing entry 4 with
an inside action in entry 5. Djose uses inside 5 and enter 6 for its lift
and Talk 2 for five separate altars. Eight Kilika doors delegate their
transfers. The Chapter 2 channel guards and manual rectangle routes apply
unchanged. All additions use the experimental navigation tables.

## Chapter 2 field interactions

The [Chapter 2 tracker](ffx2-chapter2-gaps.md#evidence-and-limits) records
the installed archive replay and the callback and geometry checks for
player-monitored rectangles. On the pinned executable, type 6 enters at
RVA 0x32275d on channel 5, default entry 2. Geometry starts at worker
+0x284. Type 3 uses +0x558 and its entry 2 is Talk. Both shapes use
manual approaches. The existing worker prepares labels and routes.

## Chapter 1 field interactions

The [Chapter 1 tracker](ffx2-chapter1-gaps.md#evidence-and-limits) records
installed VBF evidence by location, room inference, callback guards and
the exact remaining live reads. Experimental navigation copies enabled
type 3 boxes into the existing target snapshot. At RVA 0x3214d0, crossing
dispatch uses channel 4. Talk tests channel 0 at 0x321648. Mushroom Rock
lifts need channel 3 entry 5 while inside (0x3215e9) and channel 5 entry 6
on entering (0x321612). The active callback table and both flags must
agree. The preparation worker names the target and uses the shared
rectangle route. Steering remains manual for these interactions.

## Gameplay qualification (November 15)

Every FFX-2 address and structure offset recorded here remains **UNVERIFIED
in game**. Historical headings such as "Verified" describe static binary
correspondence, not gameplay confirmation. No game was launched, attached to,
controlled or deployed during this work. New submenu and battle code has no
live hook. The already-existing top-menu hook remains the only menu reader.

This file records which FFX function addresses have a verified FFX-2.exe
equivalent, and why. `profileRva()` in `src/native/profile.hpp` reads the
`ffx2Addresses` table under `NativeProfile::Ffx2`. That table holds only the
verified pairs below. Every other FFX RVA throws `Unverified FFX-2 RVA`.

## Binaries

- FFX-2.exe: Steam, 12281600 bytes, SHA-256
  6ea7f142f129a43bdaea7eaabda4477a9057e60d12fdae367530c63e9a14cd69.
- FFX.exe: the installed Steam build (`NativeProfile::Installed`, SHA-256
  starting 0537b2a1). The mod's hook ids are reference RVAs. The installed
  RVA comes from `nativeAddresses` or from the signature extensions in
  `profile_extensions_data.hpp`.

## Method

The scope report (`.local/audit/ffx2-scope.md`) found candidates by matching
the first bytes of each function. A prologue match is not proof, so each
candidate was checked again with a whole-function comparison:

1. Load both executables at their preferred bases and apply relocations.
2. Disassemble the installed FFX function from its entry to its last `ret`
   with Capstone (x86, 32-bit).
3. Mask every operand that the relocation table marks as an absolute
   address, and the rel32 of every `call` and `jmp`.
4. Search the whole FFX-2 `.text` section for the masked byte pattern.
5. Accept only a single match. Then check that every masked global and
   every call target maps to a consistent FFX-2 counterpart, and compare the
   callers and the vtable slots that reference the function.

The ESC, Blitzball and other reader addresses were not checked in this phase.
Ghidra was not running during this work, so the comparison used the PE
images directly. The Ghidra FFX2 project can confirm the same facts later.

## Verified

### 0x225930: PInput::Update (game-thread probe)

- Installed FFX: 0x225770 (signature extension `signature_225930`, owner
  0x22e4f0, installed 0x22e340).
- FFX-2: 0x6b50a0.
- Body: 103 bytes, single masked match in FFX-2 `.text`.
- First 16 bytes. FFX: 80 3d d0 9c cc 00 00 74 27 a1 d4 9c cc 00 6a 01.
  FFX-2: 80 3d a0 31 a6 01 00 74 27 a1 a4 31 a6 01 6a 01. Only the
  relocated globals differ.
- Globals: 0x8c9cd0 maps to 0x16631a0, 0x8c9cd4 to 0x16631a4, 0x830fa8 to
  0x9b25d0. Call 0x224d40 maps to 0x6b4670.
- Callers: FFX 0x22e340 and 0x241800; FFX-2 0x6bdc20 and 0x52810.
- The owner function also matches as a whole: installed 0x22e340 and FFX-2
  0x6bdc20, 86 bytes, single match. It calls the probe first in both games.

### 0x22d770: DirectInput keyboard updater

- Installed FFX: 0x22d5c0. FFX-2: 0x6bcea0.
- Body: 279 bytes, single masked match.
- Calls: 0x54964c maps to 0x47dc24 (four calls), 0x54923a to 0x47d890,
  0x22d550 to 0x6bce30.
- Globals: 0x8613d8 maps to 0x96fab8 (security cookie), 0x8c9cd8 to
  0x16631a8, 0x830e90 to 0x9b24b8.
- Only reference: a vtable slot, FFX 0x73fc44 and FFX-2 0x88a5fc. The
  neighbouring slots also match as whole functions: 0x225ca0 to 0x6b55d0,
  0x2289a0 to 0x6b8280, 0x221ef0 to 0x6b1850.
- The hook reads the DirectInput device at `[ecx+0x14]`. That offset is
  inside the matched body, so it is the same in FFX-2.

### 0x22db80: DirectInput pad updater

- Installed FFX: 0x22d9d0. FFX-2: 0x6bd2b0.
- Body: 450 bytes, single masked match.
- Vtable slot: FFX 0x73ff94, FFX-2 0x88a94c. Neighbouring slots match:
  0x225dd0 to 0x6b5700, 0x2289f0 to 0x6b82d0, 0x228ad0 to 0x6b83b0.
- Calls: 0x228170 maps to 0x6b7a80, 0x352f0 to 0x48cb70.
- Same `[ecx+0x14]` device read as the keyboard updater.

### 0x471d10: per-frame input event

- Installed FFX: 0x471d70. FFX-2: 0x32ce30.
- Body: 211 bytes, single masked match.
- Call at +0xe: 0x487dc0 maps to 0x347290. Globals: 0x48e600 maps to
  0x34c130, 0xf270c0 to 0xf270d4 map to 0xd93a90 to 0xd93aa4.
- One caller in each game: FFX 0x4688fe, FFX-2 0x32304e.
- Verified and in the table, but not hooked yet. The FFX handler on this
  address reads battle and scene state that FFX-2 does not have verified.

## Verified by call graph

FFX-2 grew these two functions, so a whole masked body cannot match. They are
verified by a second method instead:

1. The prologue matches up to the cookie global and argument registers.
2. A log string or flag write ties the body to the FFX function.
3. The callers match two levels up. Each caller pair has identical masked
   bodies, and each function has the same number of callers in each game.

The mod hooks these two only as resource scopes: on entry it starts a new
speech generation, and while the call runs it suppresses other readers. It
reads no argument or structure, so the changed bodies do not matter to it.

### 0x5093b0: map load (load-finished boundary)

- Installed FFX: 0x5093b0. FFX-2: 0x3ba3b0.
- Prologue: `push ebp; mov ebp,esp; sub esp,0x34`, then the stack cookie.
  Only the cookie global (0xc613d8 in FFX, 0xd6fab8 in FFX-2) and the
  argument registers differ.
- Strings: FFX refers to "RAM Inuse : %d u:%d" at 0x50947f. FFX-2 refers to
  "RAM Inuse : %d" at 0x3ba4a2, and also to "FFX2 Loading: loading map %s"
  and "load yn guidemap".
- Tail: both set bits 0x11 in a status global (FFX 0x18ded08, FFX-2
  0x172508c) and call the same-shaped finisher (FFX 0x514250, FFX-2
  0x3bfdb0).
- Body: FFX 217 instructions, FFX-2 256. Instruction similarity 0.66.
- Callers: FFX 0x508370 and 0x5085d0 only; FFX-2 0x3b9060 and 0x3b93d0
  only. Both pairs have identical masked bodies (15 instructions).
- Their callers: FFX 0x46dca0, 0x46dcd0, 0x46dd00, 0x46dd30; FFX-2 0x328670,
  0x3286a0, 0x3286d0, 0x328700. All four pairs have identical masked bodies,
  and each pair calls the same wrapper.

### 0x46fed0: map request (event map jump)

- Installed FFX: 0x46ff40. FFX-2: 0x32a970.
- Prologue: both test bit 0x80 of a flag byte (FFX 0x1326b28, FFX-2
  0x11924d4), call a gate and stop if it returns 0. Both then push
  `[ebp+0xc]` and `[ebp+8]` and call the map jump (FFX 0x48ea60, FFX-2
  0x34c5b0).
- Body: FFX 195 bytes, FFX-2 237. Instruction similarity 0.72. FFX-2 adds a
  log line "svp->LastEventJumpId: %d" and a branch on `[ebp+8]` against
  0x164. FFX compares the word at `[eax+2]` with 0x109; FFX-2 compares it with
  0x17. These are game-specific map numbers.
- Callers: FFX 0x4581c0, 0x458330, 0x458460, 0x458610 (event opcode
  handlers). FFX-2 0x314050, 0x3141b0, 0x314350, 0x314560, and a wrapper
  0x32a950 that FFX-2 adds. Three handler pairs have identical masked bodies.
  The 0x458460 and 0x314350 pair differs (similarity 0.42).

## Not verified

These scope-report candidates are related functions, not the same function.
They stay out of the table.

- 0x4b6260 (installed 0x4b62b0) and FFX-2 0x392490. No masked match.
  Similarity 0.69. Structure offsets differ (+0xc becomes +0x150, +2 becomes
  +0x148) and one FFX block is missing. This is numeric entry, not the ordinary
  dialogue/choice producer; see "Dialogue and field text" below.
- 0x4e2e20 and FFX-2 0x389f20. No masked match, but both are 277 bytes and
  89 instructions with the same control flow. Only structure field offsets
  move: +0x48 to +0x4c, +0x45 to +0x48, +0x58 to +0x5c, +0x90 to +0x94. It is
  probably the same function on a changed structure. The FFX handlers read
  the old offsets, so the address is not usable until those reads are ported.
- 0x376220 (help-page input). No FFX-2 match. FFX-2 does not hook it.
- 0x48dfe0 (installed 0x48e070, field initialize, the third FFX resource
  scope). No masked prefix or whole-body match in this investigation. A second
  instruction-shape search of the field cluster did not establish a match.
  Under FFX-2 `resourceScopeHook()` still returns false for it.

## Text encoding

`src/native/ffx2_text.cpp` decodes FFX-2 game text to UTF-8. It follows the
English path of the game's own converter. Absolute operands below are virtual
addresses at the preferred base 0x400000; function addresses are RVAs.

- 0x111120 loads `%s/ffx2sjistbl_us.bin` (string at VA 0xc34214) from the
  game archive. For English it stores the buffer in the global at VA
  0xdeade0. Japanese, Korean and Chinese use the global at VA 0xdeaddc.
- The table is UTF-8 text. Entry i is its i-th code point. The lookup at
  0x1109f0 turns a character index into a byte offset with fixed ranges,
  because some entries are wider than one byte.
- The converter at 0x110760 dispatches bytes below 0x30 through a byte table
  at VA 0x510860:
  - 0x00 ends the string.
  - 0x01, 0x02 and 0x05 are one-byte controls with no output.
  - 0x03 writes CR LF. The decoder writes "\n".
  - 0x04 is an escape to the Japanese table. It is three bytes when the next
    byte is 0x2f or less, else two. The decoder skips it.
  - 0x06 to 0x2b take one parameter byte and produce no output.
  - 0x2c to 0x2f select a page: index = (byte - 0x2b) * 0xd0 + next - 0x30.
  - 0x30 and above: index = byte - 0x30.
- The runtime reads the table from the game through the pointer at VA
  0xdeade0 (FFX-2-only address `Charset`, see below). The decoder and its
  fixtures use synthetic bytes only.
- Not handled: the meaning of the two-byte controls (FFX uses them for
  button glyphs, colours and name macros). The decoder drops them.

## Menus

FFX-2 has two kinds of menu:

- Iggy (Flash) overlays, as in FFX: `flash/escmenu.swf` (PC settings, with
  the Iggy `EscMenu*` callbacks), `flash/pausemenu.swf`, the save and load
  screens (`saveloadx2_*.swf`, `saveloadlm_*.swf`) and the speed and
  auto-battle toasts.
- The native field menu (Items, Dresspheres, Garment Grid and so on). It
  uses the same module manager and window objects as FFX, with changed
  structures. No FFX menu function matches whole (0x4e0340, 0x4b4460,
  0x4a9ab0, 0x38fd40 and 0x38fc00 have no masked match).

All addresses below come from static analysis. The ones the runtime uses are
in the FFX-2-only table (next section).

### Module manager

- FFX 0x4aaab0 registers a menu module: it clamps the slot to 0..0x18,
  stores the module in the table at VA 0x1840888 and calls the module's
  `+8` init. FFX-2 has the same code at 0x3657b0 (slot 0..0x14, table at VA
  0x16bc590), but FFX-2 inlines it in the dispatcher 0x365280.
- A module is a callback table: `+0` update, `+4` draw, `+8` init, `+0xc`,
  `+0x10` exit, `+0x14` release.
- FFX registers the main menu (table at VA 0xc5b2b0, update 0x4e0350, the
  installed address of the hooked 0x4e0340) in slot 1. FFX-2 registers the
  module at VA 0xd62e20 in slot 2, on the dispatcher's default branch.

### Top-level menu (module VA 0xd62e20)

- Callbacks: update 0x373170, draw 0x373650 (a bare `ret`), init 0x373660,
  0x373690, exit 0x373710, release 0x373730.
- 0x375900 builds the item list. It sets availability bits for item ids 0
  to 11, then copies each available item to the array at VA 0x16befe0 (8
  bytes each: dword id, word available flag at `+4`, word at `+6`). It
  stores the count at VA 0x16bf040 and resets the cursor at VA 0x16bef0c to
  0.
- 0x373170, on up (input bit 0x1000) and down (0x4000): plays the cursor
  sound (0x344710 with 0x80000001), moves the cursor at VA 0x16bef0c with
  wrap-around, then sets the help line from `0x379050(id)`.
- 0x379050 maps the id to a menu-text id (0x1047 + id; ids 7, 8 and 9 have
  special cases) and calls the text getter 0x21d7c0 with space 1.
- The item labels are not text. The draw code at 0x3760d9 uses `id * 18`
  as a row in a 0x70 by 0x12 texture. So there is no game string for an
  item name, only for its help line.

### Item names

The labels are textures, so the item name comes from a fixed English list in
the mod (`src/native/ffx2_top_menu.cpp`, one table indexed by menu id). The
names are the game's own text, not guesses: the help setter 0x379050 maps
each id to a record in `battle/kernel/menu_txt.bin`, and each record holds a
name string and a help string. With the flag at VA 0x16ef654 equal to zero:

- ids 0 to 6: records 0x1047 to 0x104d: Items, White Magic, Equip, Garment
  Grids, Abilities, Accessories, Dresspheres.
- id 7: record 0x104f, Develop.
- id 8: record 0x1050, Team Members.
- id 9: record 0x104e, Config.

When the flag is not zero, 0x379050 maps id 7 to Config and id 8 to Develop.
0x395620 sets the flag from a mode switch: case 0 clears it and the
companion flag at VA 0x16ef6a0, every other case sets both. Zero is taken to
be the main story (inference, to confirm in game). The reader speaks only
when the flag is zero. Other values suppress top-menu capture.

The record table (`menu_txt.bin`): ranges of record ids at `+0xc` (20 bytes
each), 8-byte records from `+0x20` (word name offset, word, word help offset,
word), strings at `+0x20 + [+0x18]`. 0x21d7c0 (space, id) finds the text
space at VA 0xe103b0 + 12 * space, 0x21e3a0 finds the range, and the
getter returns base + word `[record + 0]` (name) or `[record + 4]` (help),
chosen by the space through the jump table at VA 0x61d828: space 0 takes
the name, spaces 1, 3 and 4 take the help. 0x379050 asks for space 1, so the
pointer stored at VA 0x16bd97c is the record's help string. Decoded offline,
record 0x1047 holds "Items" and "Use items.". The reader speaks the help
through that pointer, not by record number.

## FFX-2-only addresses

`ffx2OnlyAddresses` in `src/native/profile.hpp` holds FFX-2-specific RVAs and
layouts, including experimental text sites that cannot use FFX handlers.
`ffx2Rva(name)` throws outside the FFX-2 profile. Hook ids
for these functions are `0xfe000000 | rva`, outside the FFX RVA space that
handlers and resource scopes compare against. Each entry was checked by
reading every reference to it in FFX-2.exe.

- `TopMenuUpdate`, 0x373170: update callback at `+0` of the module at VA
  0xd62e20, which the dispatcher 0x365280 registers in slot 2 (table at VA
  0x16bc590). Prologue `55 8b ec 51 53 e8` (push ebp; mov ebp, esp; push
  ecx; push ebx; call 0x37b250); the reader refuses to hook if these bytes
  differ. A jump table at VA 0x7735e4 dispatches on the module state at
  `[module + 0x1c]`; state 5 is the top-level list.
- `TopMenuCursor`, RVA 0x12bef0c (VA 0x16bef0c): dword. Written only by
  0x373170 (up and down, with wrap) and by 0x375900 (reset to 0). Read by
  the draw code (0x375c50, 0x375cc0, 0x376020), which highlights the row
  whose index equals it.
- `TopMenuItems`, RVA 0x12befe0 (VA 0x16befe0): 8-byte entries, dword id
  at `+0`, word available at `+4` (confirm buzzes when zero), word at `+6`
  (non-zero: the item asks for a party member). Built by 0x375900.
- `TopMenuCount`, RVA 0x12bf040 (VA 0x16bf040): dword count, the wrap
  bound in 0x373170.
- `HelpText`, RVA 0x12bd97c (VA 0x16bd97c): the help setter 0x365a50 stores
  its argument here when it differs from the current value (previous value
  at VA 0x16bd980), then redraws the help window via 0x35fcd0(0x1a).
  0x373170 calls it right after each cursor move, so the after-hook sees
  the new line.
- `Charset`, RVA 0x9eade0 (VA 0xdeade0): written only by the loader
  0x111120, for every language except Japanese, Korean and Chinese (its
  second switch at 0x1112b0 sends those to VA 0xdeaddc). The loader sizes
  the buffer as the file size rounded up to 16 bytes (`add eax, 0xf; and
  esi, 0xfffffff0`), allocates that plus one (0x34c180), reads the file and
  writes a NUL at the end. The previous buffer is freed (0x34b3e0) before
  the store. All 56 other references are reads in the lookup 0x1109f0.
  `parseLoadedCharset` stops at the NUL or at the first malformed padding
  byte.
- `StoryMode`, RVA 0x12ef654 (VA 0x16ef654): dword returned by 0x392ee0;
  written only by the mode switch 0x395620.
- `LastMissionFlag`, RVA 0x9c5570 (VA 0xdc5570): byte. Startup function
  0x0526a0 (called from 0x02f763) compares `argv[1]` with
  `FFX2_LASTMISSION` (string VA 0xc26a34) and writes 1 on a match
  (`c6 05 70 55 dc 00 01` at 0x0526f0), else 0 (0x0526fe). No other
  direct write was found among the 95 references; a data pointer at VA
  0xd6f1bc also names it. `ffx2LastMission()` in profile.hpp reads it
  and only byte 1 counts. Since November 24 the first FFX-2 map load logs
  `FFX-2 mode: Last Mission` or `FFX-2 mode: main game`. The November 25 session sampled StoryMode 0 in both modes. Main-story
  readers check the launch flag as well.

### In game, not yet confirmed

- That 0x373170 runs on the game thread that the 0x225930 probe marks
  (the hook dispatcher drops calls from other threads).
- Which StoryMode values occur across Last Mission floors, menus and scenes.
  The November 25 session recorded launch flags 0 (main game) and 1 (Last Mission).
- The text of each help line on screen.

Additional static instruction checks for the **UNVERIFIED** existing globals:

- Cursor: RVA `0x3731f4`, `a1 0c ef 6b 01`, reads VA `0x16bef0c`;
  RVA `0x37332b`, `a3 0c ef 6b 01`, writes it after a cursor move.
- Item list: RVA `0x3761f7`, `8b 34 c5 e0 ef 6b 01`, reads the dword
  ID from VA `0x16befe0 + 8*cursor`.
- Count: RVA `0x373370`, `3b 05 40 f0 6b 01`, compares against VA
  `0x16bf040` for wrap-around.
- Story flag: RVA `0x392ee0`, `a1 54 f6 6e 01`, reads VA `0x16ef654`.
- Help and charset pointer store bytes are recorded in the submenu and
  charset-capture sections below. Their final gameplay meaning remains unverified.

## Native submenu investigation. UNVERIFIED (November 15)

These findings use only the pinned executable and read-only archive entries.
On November 15 no submenu address was added to `ffx2OnlyAddresses` and no
submenu hook existed; the Config and list readers below came later.
The parsers in `ffx2_submenus.*` consume supplied, owned bytes only. A passing
synthetic parser test does not verify which live controller owns those bytes.

### Items and Abilities list reader. UNVERIFIED (November 23)

Built only with `FFX2_EXPERIMENTAL_LISTS=1` (`build_dinput8.bat
--ffx2-experimental`). Code: `ffx2_lists.*`, `ffx2_list_reader.cpp`.
Fixture label: `run_tests.bat --ffx2-lists`. Every address below comes
from the pinned executable only; none has been seen in a running game.

- Items input callback: RVA `0x37e100` (prologue `55 8b ec 83 ec 08 53
  56 57 e8`). Constructors at RVA `0x37bc86`, `0x37bfc4`, `0x37c439`,
  `0x37ca91` and `0x37de37` store it at window `+0xc`; the window is the
  one stored at `ItemsWindow` RVA `0x12bf514`. It returns at once when
  dword `+0x84` is 1 (inactive pane). Phase dword `+0x28`, bound `0x19`,
  jump table VA `0x77e808`: phase 4 is the interactive phase. Up (`0x1000`)
  and Down (`0x4000`) change word `+0x4c` and call help refresh
  `0x37eb30`; Left (`0x8000`) and Right (`0x2000`) change the column.
  Help refresh `0x37eb30` uses list mode byte `+0x46` (jump table VA
  `0x77ec00`): mode 0 reads the main rows at RVA `0xdb8e00`, modes 2, 4
  and 6 read other arrays (`0xdb9400`, `0xdb9a00`, `0xdb9e00`), modes 1,
  3 and 5 show no row help. In mode 0 the stock count is byte `+3`, drawn
  at `0x37f80a`. Byte `+2` is the availability flag. See the November 26
  alternate Items section for modes 2, 4 and 6.
- The Abilities screen has two panes, not one:
  - Dressphere pane: window RVA `0x12bf268`, input callback RVA
    `0x377190` (prologue `55 8b ec 51 53 56 57 e8`), installed by RVA
    `0x378d17`. Phase table VA `0x777784`, bound `0x13`; phase 4
    (`0x3772a8`) calls help refresh `0x377b80` before phase 5
    (`0x3772c3`), the input phase. `0x377b80` reads the character byte
    at RVA `0x12bf266`, the block byte at VA `0xd62e78 + 2 * character`
    (RVA `0x962e78`), and rows at RVA `0xdba210` + 16 * (block * 17 +
    index), then calls getter `0x3943d0`.
  - Ability pane: window RVA `0x12bf26c` (stored at RVA `0x376b34`),
    input callback RVA `0x376ea0` (prologue `55 8b ec 53 56 e8`),
    installed at window `+0xc` by RVA `0x378c84`. Phase table VA
    `0x777160`, bound `0xb`; phase 4 (`0x376f9e`) calls help refresh
    `0x3777e0`, phase 5 (`0x376fb7`) is input. `0x3777e0` reads rows at
    RVA `0xdbc400`, stride 16. The earlier note that `0x377190` reads
    these rows was wrong: it belongs to the dressphere pane.
- Names and help: getter `0x3943d0` calls `0x39b2a0(id, out)`, which
  selects a text table by `(id >> 12) & 0xfff`: kind 2 items through
  pointer RVA `0x9f8170`, kind 3 abilities through RVA `0x9f8164`, kind
  5 dresspheres through RVA `0x9f8188`. Each table has the menu text
  layout read by range lookup `0x21e3a0`; word `+0` of the record is the
  name, word `+4` the help. Item records reach `+0x88`, so the shared
  range check allows strides up to `0x200`. Kind 5 maps some ids through
  VA `0xd48288`; the reader speaks only ids up to `0x21` in that kind.
- Ordinary Items can speak the displayed name and count without help. The
  wide Abilities rows require reveal byte `+0 == 1` before any text read.
  Type 8 names and help come from the auto-ability table at `0x9f8174`.
  The 17-row block uses `+2` for Master and DWORDs `+8/+12` for AP.
- Speech: entering the input phase or moving the focus speaks
  `Name, quantity. Help` for items and `Name. Help` for dresspheres and
  abilities. Returning to the input phase from a sub-pane repeats the
  focused entry.

### Items. UNVERIFIED

- Route: top ID 0 dispatches slot 5. RVA `0x37621a`, `6a 05`, followed by
  `e8 8f e8 fe ff`, calls the module activator. Registry slot 5 contains
  module VA `0xd631e0`, whose update is RVA `0x37b6f0`.
- Window pointer: RVA `0x12bf514`, VA `0x16bf514`. RVA `0x37b715`,
  `8b 15 14 f5 6b 01`, loads it into EDX. RVA `0x37b78e`,
  `0f bf 51 4c`, reads its signed word cursor at `+0x4c`.
- The effective column is the signed activity/column byte at `+0x48`,
  clamped against byte `+0x45`. Negative activity suppresses help. RVA
  `0x37eb50`, `0f bf 4e 4c`, reads the row; `0x37eb54`,
  `8b 44 96 5c`, reads the column base at `+0x5c+4*column`;
  `0x37eb58`, `8d 0c 48`, computes `base+2*row`. The `+0x98` dword
  must be nonzero (`0x37eb5d`, `39 86 98 00 00 00`).
- Main item rows: RVA `0xdb8e00`, VA `0x11b8e00`, stride 4. RVA
  `0x37eb82`, `0f b7 04 8d 00 8e 1b 01`, loads the word ID.
  RVA `0x37eb79`, `38 04 8d 03 8e 1b 01`, tests byte `+3` against zero.
  Other list modes use other arrays; this is not permission to reuse the
  main item layout for every inventory pane or target/quantity dialog.
- Help: RVA `0x37eb8b`, `e8 40 58 01 00`, calls getter RVA `0x3943d0`
  with the ID. RVA `0x37ebf7`, `e9 54 6e fe ff`, forwards the resulting
  pointer to RVA `0x365a50`. The selected help pointer is the existing
  `HelpText` RVA `0x12bd97c`.

### Abilities. UNVERIFIED

- Route: top ID 4 dispatches slot 4. RVA `0x376298`, `6a 04`, followed by
  `e8 11 e8 fe ff`. Registry slot 4 contains module VA `0xd62eb8`,
  update RVA `0x376870`.
- Window pointer: RVA `0x12bf268`, VA `0x16bf268`. RVA `0x376a07`,
  `a3 68 f2 6b 01`, stores the result of the constructor at `0x378d00`.
  The selected help helper is `0x3777e0`. Constructor RVA `0x378d17`,
  `c7 46 0c 90 71 77 00`, installs update callback `0x377190` at `+0xc`.
  RVA `0x378d25`, `c7 46 14 10 8f 77 00`, installs `0x378f10` at
  `+0x14`; callback roles must be traced rather than assumed by offset.
  Correction (November 23): `0x377190` is the dressphere pane input; the
  ability rows below belong to the second pane at RVA `0x12bf26c`, input
  `0x376ea0`. See the list reader section above.
- Cursor/list indexing: help callback RVA `0x37780a`, `0f bf 4e 4c`,
  reads the signed row. `0x37780e`, `8b 44 96 5c`, reads its column base;
  `0x377812`, `8d 04 48`, computes `base+2*row`. Activity/column
  handling at `+0x48` and `+0x45` matches the Items calculation.
- Rows: RVA `0xdbc400`, VA `0x11bc400`, stride 16. RVA `0x377815`,
  `c1 e0 04`, multiplies by 16; `0x377818`, `05 00 c4 1b 01`, adds
  the table. Byte `+0` gates availability (`80 38 00` at `0x37781d`);
  the dword at `+4` supplies the ID (`ff 70 04` at `0x377822`).
- Help: RVA `0x377825`, `e8 a6 cb 01 00`, calls `0x3943d0`;
  `0x37783c`, `e9 0f e2 fe ff`, forwards to `0x365a50`. The final
  pointer is again `HelpText` RVA `0x12bd97c`.

### Garment Grids. UNVERIFIED

- Route: top ID 3 dispatches slot 6 (`6a 06` at RVA `0x376276`).
  Module VA `0xd631bc`, update `0x37b550`, enters the legacy controller:
  RVA `0x37b586`, `e8 c5 75 e7 ff`, calls `0x1f2b50`; update RVA
  `0x37b59c`, `e8 3f 73 e7 ff`, calls `0x1f28e0`.
- There are several panels. The node cursor is signed word RVA
  `0x16c9a68` (VA `0x1ac9a68`); a separate list/action cursor is
  signed word RVA `0x16c9b88` (VA `0x1ac9b88`). RVA `0x1f2961`,
  `0f bf 05 68 9a ac 01`, reads the first; RVA `0x1f2942`,
  `0f bf 05 88 9b ac 01`, reads the second. The node-edit callback reads
  panel `+8` (`0f b7 47 08` at `0x1f34fa`) and bounds it below 32
  (`66 83 f8 20` at `0x1f3507`). Do not confuse this node cursor with
  a selected Garment Grid ID or the available-dressphere list cursor.
- The selected grid is signed word `+0xe` in the node panel at VA
  `0x1ac9a60`, hence RVA `0x16c9a6e`. Constructor RVA `0x1e53ef`,
  `0f b7 05 78 5d df 00`, reads the current grid at VA `0xdf5d78`;
  `0x1e53f6`, `66 89 46 0e`, stores it in that field. Constructor
  `0x1e53d2`, `c7 46 1c 20 00 20 00`, initializes a 32-node bound.
  Update `0x1f095e`, `0f bf 43 0e`, reads the grid, and `0x1f0962`,
  `a3 78 5d df 00`, synchronizes the current-grid global after transition.
- A sorted byte ID list is at RVA `0x9f4fc4`, VA `0xdf4fc4`: getter
  `0x1ea7a6`, `0f b6 80 c4 4f df 00`. Its count is stored at RVA
  `0x9f502c` (`89 3d 2c 50 df 00` at `0x1ea7fa`). The builder at
  `0x1ea7b0` filters records through `0x20c6e0` before sorting. This is
  an available-dressphere list used by the controller, not proof of a
  complete owned-Garment-Grid catalog.
- Grid node data comes through pointer RVA `0x9f4fc0`, VA `0xdf4fc0`.
  Getter `0x1eb9e6`, `8b 15 c0 4f df 00`, reads it; subsequent shifts
  compute `(grid*32+node)*8` bits and return an eight-bit node value.
  It is not a string list.
- Help routes include `0x1f30a0`: signed panel `+8` (`0f bf 40 08`
  at `0x1f30a8`), plus `0x1088` (`05 88 10 00 00`), text getter
  `0x21d7c0` with space 1, then help setter `0x3638a0`.
  The list callback at `0x1f30d0` handles the final three action rows
  separately; other rows reach record-based helper `0x1e5920`.
  RVA `0x1e5970`, `0f b7 40 04`, takes the help offset from a resolved
  record; `0x1e597b`, `e8 20 df 17 00`, calls the same help setter.
  Setter RVA `0x3638b6`, `a3 7c d9 6b 01`, stores the shared help pointer.
- The node parser selects byte `grid*32+node` from an owned node bank,
  matching getter `0x1eb9e0`. Zero is empty: the native clearing helper
  `0x1ebf30` writes zero, and the clear action at `0x1f38d1` tests for a
  positive getter result. Main-story grid/node parsing has separate tests
  from the available-dressphere list. Whether node-only focus refreshes the
  shared help pointer remains UNVERIFIED; another pane's stale help is not usable.
  It requires panel kind 2 (`66 89 46 18` at `0x1e5401`, following
  `mov eax,2`) and the constructor's 32-node count, excluding other pane layouts.

### Dresspheres. UNVERIFIED

- Route: top ID 6 dispatches slot `0x11` (`6a 11` at RVA `0x3762d2`).
  Module VA `0xd636d0`, update `0x385650`, delegates to controller
  `0x75e480`: RVA `0x385671`, `e8 0a 8e 3d 00`.
- The parent selection panel is VA `0x1ac9a00`: RVA `0x75e554`,
  `68 00 9a ac 01`, passes it to constructor `0x1e5470`. The signed
  cursor is `+8`, RVA `0x16c9a08`; constructor `0x1e54b6`,
  `66 89 47 08`, resets it, and `0x1e54c6`, `66 89 77 1e`, stores
  its count at `+0x1e`.
  The parser requires parent kind 0 (`66 89 47 18` at `0x1e54f9`,
  following `xor eax,eax`), excluding the node and text-display panes.
- Selection callback `0x75e6b0` proves the list binding: `0x75e6b7`,
  `0f bf 46 08`, reads the cursor; `0x75e6bc`, `e8 df c0 a8 ff`,
  calls byte-ID getter `0x1ea7a0` over VA `0xdf4fc4`. Its return is the
  selected dressphere ID, stored at RVA `0x1665ba0` (VA `0x1a65ba0`)
  by `0x75e6c8`, `a3 a0 5b a6 01`.
- Help: `0x75e6d9`, `e9 42 72 a8 ff`, forwards that ID to `0x1e5920`,
  then to help setter `0x3638a0`. The help line is the shared pointer at
  RVA `0x12bd97c`.
- The child display at VA `0x1ac9a60` mirrors the parent cursor:
  `0x75e6cd`, `66 89 0d 68 9a ac 01`. It is not the primary input owner.
- Globals VA `0x1a65b94` and `0x1a65b98` are **not cursor addresses**.
  For example `0x75e8e5`, `89 0d 94 5b a6 01`, and
  `0x75eb3f`, `ff 0d 94 5b a6 01`, change the first inside rendering.
  These control display animation. The selected ID at VA `0x1a65ba0`
  is also distinct from the parent cursor.

### Garment Grids list and Dresspheres panel readers. UNVERIFIED (November 24)

Built only with `FFX2_EXPERIMENTAL_LISTS=1`, in `ffx2_list_reader.cpp`
beside the Items and Abilities hooks. Fixture label `--ffx2-lists`.
Static evidence only. Addresses are RVA unless marked VA.

- Input phases: these menus use the shared panel framework, not a phase
  switch. Panel input `0x1ee590` (called from `0x1f0870`) writes the new
  signed cursor at panel `+8` for Up `0x1000`, Down `0x4000`, Left `0x8000`
  and Right `0x2000`, then calls the selection callback at panel `+0x3c`
  with the panel. `0x1f0870` also calls `+0x3c` once when a panel becomes
  active. The reader hooks those callbacks and runs after them.
- Panel fields: cursor `+8`, kind word `+0xe` (constructor `0x1e5470`
  argument), count word `+0x1e`. Kind 0 builds 16 ids with `0x1ea7b0` and
  adds three action rows (count = ids + 3); kind 1 uses `0x1ea810` and has
  no action rows. Both fill byte list `PanelIds` `0x9f4fc4` (`0x68` bytes)
  and its count `PanelIdCount` `0x9f502c`; getter `0x1ea7a0` reads it.
- Garment Grids list: panel VA `0x1ac9b80` (`GridListPanel` `0x16c9b80`),
  kind 0 (`push 0` at `0x1f2e05`). Callback `GridListSelect` `0x1f30d0`
  (prologue `55 8b ec 8b 4d 08 56`), stored at `+0x3c` by `0x1f2e69`.
  Rows at or past count - 3 load menu text `0x108b + cursor - count`
  (`0x1088` to `0x108a`) from text space 1 through `0x21d7c0`; other rows
  pass the id to `0x1e5920`.
- Dresspheres menu: panel VA `0x1ac9a00` (`DressphereMenuPanel`
  `0x16c9a00`), kind 1 (`push 1` at `0x75e54d`). Callback
  `DressphereMenuSelect` `0x75e6b0` (prologue `55 8b ec 56 8b 75 08`),
  stored at `+0x3c` by `0x75e5c5`; it forwards the id to `0x1e5920`.
- Text: `0x1e5920` picks the character from byte table VA `0x5e5998`
  (index `(id | 0x5000) - 0x500c`, 16 entries; 3 means `MenuCharacter`
  `0x9f5d80`). `0x21de90` folds characters 3 to 8 onto classes 0 to 2
  (`0x20c250`), and for classes 0 to 2 replaces the id with word
  `DressphereTextRemap` `0x948288 + 2*(3*id + class)`. Ids up to `0x21`
  read `KernelDressphereText` name and help. The reader mirrors this and
  refuses remapped ids past `0x21`.
- Gates: the hooked panel argument must be the expected panel, StoryMode
  must be 0, and the id count at most `0x68`.
- Grid node panel VA `0x1ac9a60` (`GridNodePanel` `0x16c9a60`): built by
  `0x1e53b0` (called at `0x1f2c7d`) with node cursor `+8` = 0, grid word
  `+0xe` = current grid VA `0xdf5d78`, type `+0x18` = 2, columns and count
  `+0x1c`/`+0x1e` = 32, and every callback 0. Garment Grids then sets only
  `+0x34` (`0x1f34f0`, confirm), `+0x38` (`0x1f1bf0`) and `+0x50`
  (`0x1f38a0`, button `0x10`). So `+0x3c` stays null and there is no
  selection callback to hook. Type 2 input (`0x1ee9a2`) moves `+8` through
  the grid's link data and plays sound 1 on a change; the null `+0x3c` is
  skipped. The reader wraps `PanelUpdate` `0x1f0870` (prologue
  `55 8b ec 83 ec 08 53 8b 5d 08 56`, sole caller `0x1f0d06`, which loops
  over the 32 registered panels VA `0xdf5f10` every frame) and acts only
  when the argument is the node panel. `+4` nonzero means inactive; the
  update sets `+5` on the first active frame. It speaks after the call when
  the panel is active and it just activated, the node moved, or the node's
  byte changed. Node bytes: pointer `GridNodes` `0x9f4fc0`, one byte per
  node at `grid * 32 + node` (getter `0x1eb9e0`); the byte is a dressphere
  id in the `PanelIds` space (compared with `0x1ea7a0` at `0x1f355c`).
  Speech: the remapped dressphere name (as above, no help line) or `Empty`
  for byte 0. `parseGridSelection` in `ffx2_submenus.cpp` owns the parse
  and refuses type other than 2 and count other than 32, so the Dresspheres
  menu child display at the same address (type 3, count 1, `0x1e5610`)
  stays silent.
- November 25 added the placement refusal and localized grid name. See the
  November 25 offline fixes below for the name field and resource chain.

### Config. UNVERIFIED

- Route: top ID 9 dispatches slot 8 (`6a 08` at RVA `0x376320`). Module
  VA `0xd63924` has update RVA `0x388880`; its window pointer is RVA
  `0x12d5f44`, VA `0x16d5f44` (`a3 44 5f 6d 01` at `0x388a6c`).
- Cursor: dword RVA `0x12d5f38`, VA `0x16d5f38`. Up reads/decrements it
  at `0x388d30`, `8b 15 38 5f 6d 01`, and stores at `0x388d40`,
  `89 15 38 5f 6d 01`; Down stores at `0x388d97` with the same bytes.
  The scroll origin at VA `0x16d5f30` is separate from this cursor.
- Item list: pointer RVA `0x12d5f40` (VA `0x16d5f40`) selects a table of
  setting-record pointers. Main-story mode zero takes the default branch:
  `0x3889fd`, `c7 05 40 5f 6d 01 b4 38 d6 00`, selects table RVA
  `0x9638b4` (VA `0xd638b4`). `0x388a07`, `c6 05 48 5f 6d 01 09`,
  sets count RVA `0x12d5f48` to nine. The mode lookup uses the same
  `0x392ee0` getter as the top-menu story guard. Other mode branches are
  outside this main-story parser.
- Record prefix: word `+2` is the setting label ID (`0f bf 40 02` at
  `0x389b29`); word `+4` is the choice count; words `+6/+8/+0xa` are
  choice label IDs (`0f bf 04 13` at `0x3897a2`, with EBX initially 6).
  Signed word `+0xc` is the current choice (`0f bf 41 0c` at `0x3891bc`).
  The parser copies only this 16-byte prefix and never follows record callbacks.
- Label/value strings use resolver `0x379170`, which calls `0x21d840`
  with space 1 (`e8 c1 46 ea ff` at `0x37917a`). Unlike `0x21d7c0`,
  this resolver returns the name offset, word `+0` of the kernel record:
  `0x21d881`, `0f b7 00`. Selection speech must use that distinction.
- Help line (correction, November 21): the help Config shows is the help of
  the selected **value**, not of the setting label. The nine main-story setting
  records name Spherechanges, ATB Mode, ATB Speed, Cursor, Battle Help,
  Vibration, Subtitles, Subtitle Names and Guide Map; their label help fields
  contain the literal `UNUSED`, but each value record has real help. In the
  input phase, `0x3891b4..0x3891cc` loads the row record from `[VA 0x16d5f40]`
  and the cursor, reads signed word `+0xc` (`0f bf 41 0c`), takes the value ID
  at `+6+value*2`, calls `0x379150` (which is `0x21d7c0` with space 1, the
  help word `+4`), then passes the string to the shared-help setter
  `0x3638a0` (stores RVA `0x12bd97c`). Example values from the English
  `menu_txt.bin`: Subtitles ON `Display subtitles.`, OFF `Hide subtitles.`;
  ATB Mode Active `Set Active Time Battle mode to Active.` (the word Active is
  wrapped in colour control `0x0a`, one parameter byte).
- Input phase: RVA `0x388c40` (VA `0x788c40`), prologue
  `55 8b ec 83 ec 1c e8`. `0x388a30` installs it as the module callback at
  `[obj+0xc]` (`movl $0x788c40,0xc(%eax)` at `0x388a3c`). The phase dword is
  `[arg+0x28]` (`8b 48 28` at `0x388ca2`, bound `0xe`, jump table VA
  `0x7892f4`); phase 3 is interactive input. Up (`0x1000`) and Down
  (`0x4000`) move the cursor; Left (`0x8000`) and Right (`0x2000`) change
  record `+0xc`; confirm and cancel go to phases 8 and `0xa`.
- Menu text space table: RVA `0xa103a8` (VA `0xe103a8`), 12-byte entries.
  `0x21d7c0`/`0x21d840` refuse a space whose byte `+0` is not zero and read
  the table pointer at `+8`. Range lookup `0x21e3a0`: dword count at `+0`,
  20-byte ranges from `+0xc` (`first,last,stride,strings,records`); the record
  is `table+records+(id-first)*stride`; strings are at
  `table+strings+records`. An unknown ID falls back to the first range; the
  mod refuses it instead. English `menu_txt.bin` has one range `0..0x13a`,
  stride 8, strings `0x9d8`, records `0x20`; IDs are masked to 12 bits.
- Experimental reader: `src/native/ffx2_config_reader.cpp`, compiled out
  unless `FFX2_EXPERIMENTAL_CONFIG=1`. It hooks `0x388c40` before/after and
  speaks on entry and on a row or value change in phase 3, with story mode zero, the
  main table `0x9638b4` active and nine rows. The hook copies the encoded
  label, value name and value help from the space-1 table plus the charset;
  the worker decodes. It computes help from the table because the shared help
  pointer updates on a later frame. UNVERIFIED in game.
- Entry signal (November 23, static, UNVERIFIED in game): phase 0
  (`0x3891f9`) calls setup `0x388ab0` and sets phase 1. Phase 1 (`0x38920f`)
  steps the three animation arrays through `0x372eb0`; when none is still
  moving it sets byte `+0x42` to 1 and phase 3 (`c7 40 28 03 00 00 00` at
  `0x38925c`) in the same call. So one call of `0x388c40` enters with phase 1
  and leaves with phase 3; the reader speaks the focused row (as a row move)
  on exactly that call. Scroll phases 4..0xb also return to 3 but are not
  entries, and the nine-row main table never scrolls. Cancel in phase 3 sets
  phase `0xc` (`0x3891eb`); phase `0xc` calls `0x388bc0`, clears `+0x42` and
  sets `0xd` (exit animation).
- Correction to the initial descriptor hypothesis: the 16-byte arrays at
  RVAs `0x12d5f50`, `0x12d6000`, `0x12d60b0` are animation state,
  not label/value/help text objects. Their consumer `0x372eb0` decrements
  a delay (`fe c8` at `0x372ebd`) and advances an interpolation frame
  (`66 89 47 08` at `0x372f35`). The old descriptor-copy parser was
  removed after tracing this consumer; it did not identify text.

### Shops and save points: candidate modules. UNVERIFIED (November 23)

Static notes only; no reader exists and none is planned until a live check
names the modules. All addresses are VAs in the pinned `FFX-2.exe`.

- Menu requests: `0x604dc2` reads a request dword at VA `0xdf6870` (`-1`
  means none; it is written at `0x6061c9` from an event-script value) and
  calls `0x77b300(flags)`, which reaches `0x765aa0`, then `0x7645e0`, then the
  dispatcher `0x765280(flags,arg)`. The dispatcher registers every module in
  the slot array `0x16bc590` and activates one slot by flag: `0x10000` calls
  `0x75fcb0` and activates slot `0xd` (module `0xd62d78`, callbacks
  `0x770390`, `0x770d00`, `0x7712b0`); `0x20000` slot 9 (module `0xd636a4`,
  callbacks `0x782970`, `0x7828f0`); `0x80000` slot `0xa` (module `0xd633f8`,
  callbacks `0x780d20`, `0x780f40`) unless `0x792fa0()` returns `0xb`;
  `0x100000` activates Load (slot C), `0x200000` activates Save (slot B), and `0x800000`
  activates slot 0x12 then registers the top module in slot 2. The default
  path activates slot 2. Comparisons use exact values (RVA 0x36557a onward).
- Slot 9 is the shop. The Buy/Sell/Done text IDs are confirmed below. Window input callbacks
  installed there: `0x783070` (help: reads list `[0x1cce804]`, entry word
  `+2+2*row`, forwards to `0x7637c0`), `0x784270` (help: reads `[0x1cce800]`,
  item rows `0x11b8e00` or `0x11b9400` by mode byte `+0x46`, getter
  `0x7943d0`, then setter `0x3638a0` RVA), `0x783fd0` and `0x7842d0`/`0x7842e0`.
  Shared input handler `0x7830c0`: phase `+0x28` bound `0x13`, jump table
  `0x78369c`, Up/Down move word `+0x4c` with the cursor sound `0x80000001`.
  The buy list at `0x1cce804` and the owned-item rows match a buy and sell
  pair, but no shop name or price field was traced.
- Slot `0xa` window callback `0x781000` (installed at `0x780dac`, `0x7820ca`):
  phase bound `0xb`, jump table `0x781758`, help from `[0x16d5d80]` through
  `0x765a50`; state words at `0x16d5d68` to `0x16d5d7c`. Role unknown.
- Slot D activates after a 0x480-byte clear at VA 0x75fcb0. Nearby callbacks
  installed at VA 0x76fa37..0x76fb3a belong to a different controller called
  from 0x76bd32/48. Slot D's own callback logs treasure from events, battle
  end and item acquisition at RVAs 0x3715fb/0x37161a/0x371621. Slot 0x12
  requests and terminates tutorials at 0x38026e/0x3802d4. The save sphere request
  and native focus on entering the Flash screen still need live evidence.

## Battle command menu and targets. UNVERIFIED (November 25)

Static only (radare2 on the Steam `FFX-2.exe`). Addresses below are VAs at
the preferred base `0x400000`; the reader uses RVAs (VA minus `0x400000`)
because the live base was `0x920000`. No FFX battle function matched X-2
by masked bytes, so `battle.cpp` paths are not reused: X-2 keeps one
command block instead of FFX's window array. Built only with
`FFX2_EXPERIMENTAL_BATTLE=1` (`ffx2_battle_reader.cpp`, pure text in
`ffx2_battle.cpp`, fixture `ffx2_battle_fixture.cpp`).

Hooked (prologue checked before install):

- `0x750fe0` (RVA `0x350fe0`), high: opens the top command menu. Slot 3 of
  callback table `0xd61dd0`. Reads the actor word `0x1cce28c`
  (RVA `0x18ce28c`), sets open flag `0x11b6aec` to 1, loads the command id
  list through `0x60cdd0(actor, 0, &count)` into `[0x11b6afc]`, count
  `0x11b6b00`, then tail-calls `0x75d100(first id)`. Before-hook = turn cue:
  the next command line starts with the actor name.
- `0x75d100(id)` (RVA `0x35d100`), high: info-bar help setter. Clears
  `0x11b7d00`, gets the record with `0x625130(id, &base)` and copies
  `base + word[record+4]` (help). Runs every input tick from the top list
  (`0x750a5d`), sub list (`0x751603`), grid list (`0x7521f7`) and
  `0x753604`, so the reader dedupes by id.
- `0x75cc10(actor, command)` (RVA `0x35cc10`), high: target setup. Clears
  the target mask, builds per-side lists (counts `0x11b62d8`/`0x11b62dc`,
  lists `0x11b62e0`/`0x11b6320` from `0x60cdd0(0, 0x12|0x14, &n)`), default
  side `(record+0x10 >> 1) & 1`. Before-hook resets dedupe state.
- `0x7604c0` (RVA `0x3604c0`), high: target input handler, reached only by
  the jump at `0x752b01`. Writes the target mask each tick. Its second
  instruction holds an absolute address, so only the first 6 bytes are
  compared.

Read:

- Target mask dword `0x11b64b8` (RVA `0xdb64b8`), high: one bit per battle
  index 0 to 30. Other target state: actor word `0x11b64a0`, command word
  `0x11b64a2`, side byte `0x11b64bd`, per-side cursor words `0x11b64e6`.
- `0x625130(id, &base)`, high: record getter by `id >> 12`: 0 character
  name, 2 items (`[0xdf8170]`, KernelItemText), 3 commands and abilities
  (`[0xdf8164]`, KernelAbilityText), 4 `[0xdf8168]`, 5 via `0x60c250`,
  6 `[0xdf818c]`. Record word +0 name, +4 help. The reader only names ids
  whose `kernelTextFor` table is Items or Abilities; others log
  `FFX-2 battle command id=N has no kernel text`.
- Battle character `0x611420(idx)`, medium-high: index below `0x1f` is
  `[0xe0ebac] + idx*0x17e0` (RVA `0xa0ebac`); `0x1f` to `0x9a` use
  `[0xe10394]` with stride `0x2c0`. Name at +0x358 (`0x625bf0`), current HP
  +0x3b4 (`0x625ae0`, alive test at `0x624c66`), max HP +0x384
  (`0x625b00`), MP +0x3b8, max MP +0x388.
- Ally rule, high (live 2026-11-25): `0x6103b0(idx)` returns the character
  id word +0xe shifted right by 12: 0 for player characters, 1 for monsters.
  Prologue battle: party ids 0 to 8 at indices 0 to 8, Goons id `0x1085` at
  indices 0x10 and 0x11. `0x610470(idx <= 0x16)` is not a side test; the
  first build used it and spoke Goon HP. The reader speaks HP only for player
  characters; enemies speak the name only, as the game shows no enemy HP
  without Scan.

Original investigation and dead ends. See [battle events](#main-story-battle-events-and-rewards) for later bindings.

- Battle action messages: banner flag `0x11b7bbc` and id word `0x11b7bc6`
  are set only from menu code (`0x75dc20` via `0x75c180`, `0x75c430`,
  `0x75c600`, `0x75e4c5`). `0x75f210` is the steal and gil result window.
- `0x65d040` is a debug ATB menu. No ATB-full event was isolated; the turn
  cue uses menu open instead.
- Scan and dressphere change in battle: not traced.

## What runs under FFX-2

### Charset capture and preparation (November 15)

The top-menu hook copies the loaded charset and selected help bytes into one
owned `ffx2_menu_snapshot.hpp` packet. Only the existing speech preparation
worker parses UTF-8, decodes game text, assembles speech and logs it. Native
capture performs no allocation, decode, logging, wait or worker-memory read.
Queue refusal drops the observation; there is no synchronous fallback.
The packet retains its originating speech generation. Retired packets are silent.

There is no pointer-keyed cache: an allocator can reuse the same charset address
after a language/resource reload. Every move captures the current bytes. Missing
or malformed charset data produces the item label alone. Read-only archive
inspection found the pinned English charset file is exactly 310 bytes. The
loader therefore allocates 321 bytes, including padding and its final NUL.
Capture reads only those 310 file bytes; the old 1024/512/336-byte attempts
could all exceed the allocation. This extent remains **UNVERIFIED in game**.
The shared native capture in `ffx2_table_text.cpp` has two extent rules.
Menu preparation requires all 310 file bytes, no NUL and 192 valid UTF-8 glyphs.
Field pages copy through the first NUL within 1024 bytes and use `parseLoadedCharset`
on that owned copy. A missing field terminator suppresses the page.
Help capture copies through the encoded terminator, at most 256 bytes, without
reading beyond it. NUL control parameters are copied as parameters. An unreadable
or unterminated line produces the label alone. Japanese/Korean/Chinese escape
text and parameterized controls remain unsupported. Do not report those as
localized speech support.

Static evidence for the **UNVERIFIED** charset pointer: RVA `0x11124c`,
`a1 e0 ad de 00`, reads VA `0xdeade0`; RVA `0x11125e`,
`89 3d e0 ad de 00`, replaces it after freeing the preceding buffer.
RVA `0x11121a`, `c6 04 37 00`, writes the trailing NUL at `[edi+esi]`.
The existing **UNVERIFIED** module phase offset `+0x1c` comes from
RVA `0x3731c4`, `8b 47 1c` (`mov eax,[edi+0x1c]`);
only phase 5 is eligible for top-menu capture. The synthetic boundary fixture
checks source-buffer mutation, same-address reload, profile and phase guards,
missing/malformed charset, queue pressure and generation retirement.

Archive provenance (read-only; no extracted asset saved):
`data/FFX2_Data.vbf`, entry
`ffx_ps2/ffx2/master/jppc/ffx2_encoding/ffx2sjistbl_us.bin`, 310 bytes,
192 UTF-8 code points, SHA-256
`9f96e3b904c0ed332bb6859ec74f36b5a440c9c10c00fad24099afd42bd39af8`.

- MinHook starts.
- Window message hooks (PeekMessageA/W, GetMessageA/W) for key capture.
- 0x225930 probe: marks the game thread on entry, drains queued commands on
  return.
- 0x22d770 and 0x22db80: DirectInput keyboard capture. The keyboard is
  swallowed while the mod menu is open. The pad is only neutralized while a
  mod input dialog has focus, because the controller owner is not installed.
- Hotkeys: F8 opens a speech-settings mod menu (Speech, Speech options with
  punctuation names, Close). F11 repeats the last speech.
- 0x46fed0 and 0x5093b0: resource scopes. Each call logs "native reader
  resource scope begin" and "end" and invalidates pending speech. The return
  logs "native load return".
- 0x373170 (FFX-2-only): the top-level menu. On each eligible cursor move it
  captures owned text. Preparation speaks "<item name>. <help line>" and logs
  "FFX-2 top menu id=<id> charset glyphs=<n>".
- No other reader, menu, battle, field, controller, beacon or minigame hook. The
  input code skips the ESC menu, Blitzball, field, battle-sensor and minigame
  predicates under FFX-2, because they read FFX memory.

## Dialogue and field text

November 15, 2026. **Static only; every X-2 item in this section is unverified
in game.** No game launch, debugger attachment, deployment or game-directory
write took place. The executable hashes are the ones above; the full FFX hash
is `0537b2a1047f3266e73495cd4e35f63f0777f4231d417699f979954686da686d`.
Executable copies, disassembly and analysis scripts remain outside Git in the
task scratch directory `ffx2-text`. Ghidra had no running instance; analysis used
PE relocations and Capstone 5.0.7 on the copies.

### FFX capture path and search results

Addresses below are RVAs, not virtual addresses. "FFX" means the reference hook
id, followed by the installed Steam RVA where established. Confidence describes
static function identity or explicitly stated functional correspondence. It
does not establish thread affinity, live visibility, speech or voice policy.

- **Text setter: FFX 0x4b8980, installed 0x4b89d0; X-2 0x396fc0.
  High static confidence.** Three cdecl stack arguments: slot, primary text,
  alternate text. FFX starts `55 8b ec 81 ec 20 04 00 00`; X-2 starts
  `55 8b ec 83 3d`. There is no whole masked-body match. Both select the
  alternate-language pointer, write two start/current pointer pairs, then
  select a pair into the displayed start/current pair. FFX offsets
  `+0x5c/+0x60`, `+0x74/+0x78`, `+0x90/+0x94` become X-2
  `+0xbc/+0xc0`, `+0xd4/+0xd8`, `+0xf0/+0xf4`. X-2 calls 0x3962e0 to
  measure this text. Its six direct callsites are 0x314dd2, 0x35e7cd,
  0x35e820, 0x35e880, 0x35e8e0 and 0x35e940. In the wrapper at 0x35e7b0,
  the same pointer is pushed twice before the slot, exactly as the FFX wrapper
  does at 0x49b196..0x49b19c. The script-event caller also calls the X-2 window
  opener at 0x314e79. The experiment observes this setter only to invalidate
  its previous page identity; it does not speak text while the window is hidden.

- **Page changes: FFX 0x4de350/0x4de5b0, installed
  0x4de370/0x4de5d0; X-2 0x397a40 plus 0x39b9f0.
  High confidence in the page-advance mechanism; no one-to-one body match.**
  FFX signatures begin `55 8b ec 83 ec 0c d9 ee 56 57` and
  `55 8b ec 83 ec 0c d9 ee 53 56`. Both advance their current text pointer
  from the previous page end, then scan the next page. X-2 separates advance
  from preparation. 0x397a40 begins `55 8b ec 57 8b 7d 08`: slot is its
  sole cdecl argument. At 0x397a7f..0x397aa3 it loads `window+0xf8`, adds one,
  writes `window+0xf4`, calls 0x394330, and stores the new end at `+0xf8`.
  The primary and alternate pairs advance similarly. Its two direct callers
  are 0x390fd2 and 0x3911f2. At 0x397b1e it tail-calls the window's `+0x128`
  callback with the window pointer as a cdecl stack argument. 0x397090 and
  0x397920 install 0x39b9f0 into that slot. 0x39b9f0 begins
  `55 8b ec 81 ec 14 01 00 00`; at 0x39ba19 it reads `+0xf4`, computes
  current-page measurements/reveal bounds, and chooses the input callback.
  The experiment copies the page on this preparation return, not from the
  raw renderer or from the next-page scanner.

- **Ordinary choice input: FFX 0x4b6490, installed 0x4b64e0;
  X-2 0x3926e0. High static confidence.** FFX starts
  `55 8b ec 8b 4d 08 66 a1`; X-2 starts
  `55 8b ec 8b 55 08 66 a1`. Both accept a slot, save/restore the default
  focus on cancel, accept a row on confirm, and move the focus on directional
  bits before sounding the cursor. X-2 uses a 32-byte directional-link row
  structure at `window+0x180`, rather than FFX's simpler wrap path. At
  0x39bc7d the current-page preparer installs this exact function into
  `window+0x130` when `+0x147==1`. The callback is indirect, so a search for
  direct calls alone finds none. It is cdecl, with slot at `[ebp+8]` and a
  plain `ret`/tail jump. The hook reads the focused row after native processing;
  it does not emulate keys or compute selection from physical input.

- **Numeric input: FFX 0x4b6260, installed 0x4b62b0;
  X-2 0x392490. Medium static identity confidence; hooked by the field text
  experiment since November 24 (see below).** The
  matching masked prefix includes `55 8b ec 83 ec 14`, the cookie and local
  zeroing. No whole-body match. Both decompose the numeric value with a
  decimal-power table and handle digit movement/value edits. X-2 uses
  `+0x148` for the digit and `+0x150` for the value, replacing FFX's `+2`
  and `+0xc`. X-2 0x396d60 installs it at `+0x130`, with a pointer operand
  at 0x396dfc; 0x39b9f0 selects it for kind 2 at 0x39bc63. This corrects the
  scope report's description of 0x392490 as a general dialogue window.

- **Choice drawing: FFX 0x4b5f60, installed 0x4b5fb0;
  no exact X-2 match. Confidence unknown.** FFX prefix
  `55 8b ec 83 ec 38` leads into reset cursor-draw globals and separate TK
  cursor objects. Masked prefix/body searches fail. X-2's larger draw loop
  at 0x391c20 tests each active window and `+0x144==1`, but is not established
  as the same function. The experiment uses the ordinary native input
  callback instead; initial focus is observed on its first visible call.

- **Review/lifetime reset: FFX 0x4b8510, installed 0x4b8560;
  no verified X-2 identity. Confidence unknown.** FFX prefix
  `55 8b ec 56 8b 75 08 b9 01 00 00 00`; it writes the native state and
  invokes callbacks. `messages.cpp` calls its observer `closed`; that name
  alone does not identify an X-2 operation. The experiment instead observes
  the independently traced X-2 opener 0x396280, beginning
  `55 8b ec 56 8b 75 08`. It sets active byte `+0` to 1, state `+4` to 0,
  calls 0x390490 and 0x38e130, and is called after text installation in
  0x35e7b0 and the event handler. FFX's analogous wrapper opens through
  0x4ade10, not the 0x4b8510 hook. This is a new X-2 lifetime observation,
  not a claimed RVA substitution for the FFX review hook.

- **Event end: FFX 0x471a50, installed 0x471ab0;
  no verified X-2 match. Confidence unknown.** FFX prefix
  `55 8b ec 51 53 56 57 8b 3d`; no masked prefix/body match. A second
  instruction-shape search of X-2's field cluster suggested 0x32ca40 at only
  0.33 similarity; that is insufficient evidence. No X-2 dialogue-review
  lifetime or T-key review implementation is inferred from it.

- **Decoded event/tutorial output: FFX 0x376a50, installed 0x376940;
  no verified X-2 match. Confidence unknown.** FFX prefix
  `55 8b ec 83 ec 7c`; caller RVAs 0x36f618 and 0x36fcbd.
  `subtitleAfter` observes the output buffer in argument 0, while the Help
  observer associates it with the selected SPS2 entry. Masked prefix search
  fails. Instruction-shape searches in the X-2 menu/script region did not
  establish a candidate. Native window messages can include tutorial text,
  but this does not cover dedicated tutorial pages or event subtitles.

`messages.cpp` installs all nine direct sites above: one subtitle site, one text
setter, two page sites, three TK sites, one review reset and one event-end site.
Its FFX-only helpers must not be installed wholesale under the X-2 profile.

### Decoder, location names and remaining text hooks

- FFX's `text.cpp` / `owned_text_decoder.hpp` use a built-in glyph table.
  `message_text.cpp` first walks the current native page until 00/01/02,
  resolves name/value controls through FFX 0x4b6610 (installed 0x4b6660),
  resolves button labels, and sends owned instructions to the worker. It
  reads window pointers at reference RVA 0x14676b0, separate TK cursors at
  0x1468a50, window current text at `+0x94`, and cursor visible/row/count at
  `+1/+2/+5`. These offsets cannot be used in X-2.
- X-2's macro getter candidate is **0x399fd0, medium static confidence**,
  compared with FFX 0x4b6610. Both accept `(slot, token)` and dispatch on
  the token byte minus 0x10 and parameter minus 0x30. FFX starts
  `55 8b ec 51 53 56 8b 75 0c`; X-2 starts
  `55 8b ec 83 ec 0c 53 8b 5d 0c`. X-2 adds controls and uses different
  backing tables. Calls include 0x39a54f, 0x39a5cb, 0x39bc25 and 0x39bd2e.
  The return can point into a reused formatting buffer at VA 0x16ef6b0.
  The experiment never calls this getter. Since November 24 it copies the
  table-backed names itself (see "Field name tokens and numeric entry"),
  and token 12 value records and button text (see "Field value and button
  tokens"). Other formatted values remain unresolved.
- **Location getter: FFX 0x46c3c0, installed 0x46c430;
  X-2 0x326b20. High static confidence.** A unique whole masked match:
  60 bytes, 26 instructions. Prefix `55 8b ec 56 57 e8 ?? ?? ?? ?? ff 75 0c`.
  It takes `(index, text-bank)`, calls the language selector (FFX 0x3851f0,
  X-2 0x20c680), bounds the index by the table's first word shifted right
  two, reads a language-selected 16-bit offset and returns table+offset.
  The bank lookup changes from FFX 0x4b7f60 to X-2 0x3944b0; X-2 reads
  `[VA 0x16d6200 + bank*4]+0x2c`. Callers include 0x36a16e, 0x36b184,
  0x39efbc and 0x3a04ec. This getter is not a display event. No automatic
  location announcement was added at this checkpoint. The November 25 field
  reader below uses a controllable room change and reads the selected area.
- X-2 0x394330 scans to the next 00/01/02 boundary, using the token-width
  tables at VA 0x794388/0x794398. 0x397dd0 advances one token, using
  VA 0x797e10/0x797e20. 0x39a7b0 interprets window text and its row markers.
  Its byte dispatch is at VA 0x79b244, jump table VA 0x79b230; category
  dispatch VA 0x79b26c. The 0x10 branch at 0x39ae50..0x39afe7 subtracts
  0x30 from the parameter, handles 0xff as a row end, stores row geometry
  at `+0x180 + row*32`, and enables cursor byte `+0x146`.
- The existing X-2 charset/converter evidence above remains authoritative.
  The field decoder adds page termination and row separation; unlike menu
  decoding, it refuses incomplete or unsupported text. It accepts glyphs,
  03 line breaks, 05, and verified presentation controls 09/0c/0e with one
  parameter. Native 0x39acac..0x39ae50 changes presentation for these controls
  without adding text. It refuses Japanese escapes, unresolved buttons,
  name/value macros and other unknown controls rather than deleting them.

No X-2 counterpart is established for the remaining FFX Help hooks:
0x375df0, 0x375ef0 (initialization), 0x376220 (input), 0x36f960 (draw scope),
0x4e52e0, 0x4e75c0, 0x4e52b0, 0x4ee210 (accepted text draws), and 0x374630
(control diagrams). Existing signatures did not establish an X-2 match;
separate tutorial state, SPS2 layout and image labels remain unverified.

FMV captions are a separate FFX path: 0x2dad80 selects a timeline row and
0x505d30 observes its selected text. No X-2 matches are established here.
The supporting FFX movie sites (0x6273b0, 0x548cf4, 0x628330, 0x627e90,
0x67c90a, 0x628350, 0x2d9db0, 0x2d72e0, 0x2d90f0, 0x2d77b0) and dialogue
voice sites (0x30b6b0, 0x30b250, 0x548c9a, 0x548ca6, 0x30aec0, 0x30a680,
0x307b40, 0x30b8e0, 0x30b420, 0x30b3a0, 0x30b460) are inventoried, not
ported or individually matched in this task. Confidence in their X-2 mapping
is unknown. In particular, field text is not proof of opening-movie subtitles
or of audible native voice. Do not install the FFX voice readers in X-2.

### X-2 layout and experimental implementation

All offsets below are independently visible in X-2 instructions, not copied
from FFX. The initializer 0x3968f0 points each of eight slots at one window;
the pointers are at VA 0x1cceb20 (RVA 0x18ceb20). The initializer
0x395790 clears exactly 0x5a0 bytes per window.

- `+0`: active byte; set to 1 by 0x396280, tested by the draw loop 0x391c20.
- `+1`: signed byte slot, used by 0x39b9f0 and the font calls.
- `+4`: dword window lifecycle state; reset by the opener. It is not FFX's
  state word at `+0x2c`.
- `+0xf0/+0xf4/+0xf8`: selected text start/current/end.
- `+0x128`: current-page preparation callback; 0x397a40 calls it after advance.
- `+0x130`: cursor input callback, selected by the page preparer.
- `+0x144`: word cursor state. The draw loop tests equality with 1; confirm
  in 0x3926e0 changes it to 2. It is not FFX cursor byte `+1`.
- `+0x146/+0x147`: cursor enabled/kind bytes; kind 1 is ordinary choices,
  kind 2 numeric entry.
- `+0x148`: signed focused row/digit byte. The reader bounds it to 0..31.
- `+0x180 + row*32`: per-row native geometry/directional links.

`FFX2_EXPERIMENTAL_FIELD_TEXT` defaults to **0**. The ordinary build does not
register this speech domain or install these hooks. Defining it to 1 explicitly
enables only the five `Ffx2Only` sites: setter 0x396fc0, opener 0x396280,
page preparer 0x39b9f0, ordinary-choice updater 0x3926e0 and numeric entry
0x392490. All signature
prefixes are checked before registration, in addition to executable/profile
validation. The short prefixes are sanity guards, not independently unique
function signatures. The general FFX-to-X-2 RVA whitelist is unchanged.

Native hooks run only on the hook framework's PInput owner. They copy an owned,
bounded current-page/charset snapshot, attempt the existing nonblocking speech
capture once, and return. They do not decode, format, log, invoke text getters,
wait or retry for workers. Workers never dereference native pointers. Native
identity/focus prevents idle repetition; an explicit new text/open lifetime
allows identical words to be spoken again. A rejected queue submission leaves
the identity available for a later observation. Generation changes reject old
packets. Per-slot atomic versions also retire captures superseded by a newer
page, focus, text/open lifetime or observed selector acceptance before speech
preparation. Worker-owned page identities preserve the prompt when the first
capture is overtaken by a rapid focus move. These guards do not retract audio
already submitted to the backend. Only story-mode flag 0 is accepted, as in the
existing menu reader.

Limits per observation: 0x14c window bytes, up to 4096 current-page bytes, and
up to 1024 charset bytes. A missing page terminator or incomplete charset copy
is refused. The parser never reads the page after 00/01/02. The worker speaks
the prompt and current native choice, not every choice or a guessed label.
The default-off and enabled synthetic adapter hosts cover copies surviving
complete source removal, idle silence, repeated equal-text lifetimes, selected
row changes, closed selector state, rejected queues, stale generations,
unsupported macros, inactive windows, invalid slots and unsupported mode.
Rapid-focus and same-generation lifetime/acceptance regressions also pass.

### Field name tokens and numeric entry. UNVERIFIED (November 24)

Static evidence only; fixture label `--ffx2-text`. Getter 0x399fd0 subtracts
0x30 from the parameter and dispatches on token - 0x10 through byte table
VA 0x79a524 and jump table VA 0x79a4f0. The page copy replaces these tokens
with the string the getter would return, read from the same tables:

- `13`: character name, parameter 0 to 0x16 (bound 0x210470). 0x20c470 uses
  40-byte records at `CharacterNames` 0xa04ffc, or, when `NameTableIndex`
  0x12bf6d4 is not 0, the pointer at `NameTables` 0xa0eb74 +
  (index - 1) / 2 * 4 when it is not null. The reader refuses an index
  above 16.
- `16`: item name, 0x21de70 through `KernelItemText`.
- `19`/`1a`/`1b`: bank `+0x18`/`+0x1c`/`+0x20`, index = parameter.
  `24`: bank `+0x18`, index = parameter + 0xcf. `1c`/`1d`: bank `+0x24`;
  `1e`/`1f`: bank `+0x2c`; `20`/`21`: bank `+0x34`, index = (token - first)
  * 0xd0 + parameter. Bank = `[TextBanks 0x12d6200]` (0x20c660 always
  returns language 0). String = table + word `[table + index*4]`. The
  reader also bounds the index by the first word / 4, as the location
  getter does.
- Token `12` is resolved since November 24 (see "Field value and button
  tokens"), except parameters `0xe0` to `0xef`.
- Unresolved, so the page stays silent: `11`, `14`, `15`, `17`
  (table 0x9f8190, kind unknown), `18`, `22` (flag test, then menu text
  0x1033), `23` and the rest.

Numeric entry: the page preparer stores callback 0x392490 at window
`+0x130` when kind byte `+0x147` is 2 (0x39bc63). The callback takes the
slot. Value dword `+0x150`, saved value `+0x154` (restored on cancel),
signed digit cursor `+0x148`, digit count `+0x14a`, lowest cursor `+0x14b`.
Up `0x1000` and Down `0x4000` change the focused place by the power of ten
from VA 0xd64410; Right `0x2000` and Left `0x8000` move the cursor; confirm
sets `+0x144` to 2. The page shows the value at row marker `10 50..56`
(0x39ae67, width marker - 0x4f), which the decoder now accepts. The reader
hooks 0x392490 (after), checks the window, its callback and `+0x144` not 2,
and queues only changes: the whole number with leading zeros on first sight
or a value change, the focused digit on a cursor move.

### Field value and button tokens. UNVERIFIED (November 24)

Token `12` in getter 0x399fd0 (case at 0x39a00d), parameter byte `p`:
- `p` below `0x50`: value record `p - 0x30` of the getter's slot. Records
  pointer per slot: `ValueRecords` `0x12ef5b0 + slot*4` (16 bytes each;
  slot -1 returns null). Type byte `+1`, dword `+4`. Type 0: `+4` points
  at encoded text. Type 1: plain number (`0x395ca0`, format low word 1).
  Type 2: number with digit grouping (`0x395cc0`, hi word 2 writes byte
  `0x46` between groups). Types `0x2b` to `0x32`: number right aligned in
  `type - 0x2a` places (`0x39b660`, `%Nd`; padding spaces become blank
  platform glyphs). Type `0xff` returns `3b 3b 3b` (VA 0xd63f88); types
  `0x13` to `0x23`, `0x33`, `0x34`, `0x36`, `0x38` call other lookups.
- `p` from `0x50` to `0xdf`, or `0xf0` and up: button text. Table
  `[ButtonText 0x12d6298]` (set to VA 0x16d6218 at 0x3951ac); word offset
  at `table + (p - 0x50)*4`; string = table + offset. Offset `0xa` is a
  device-dependent glyph: device `[0xd639a8]` 9 or 10 shows VA 0xd63f68,
  other non-zero devices VA 0xd63f78.
- `p` from `0xe0` to `0xef`: other formatted values (0x395d00,
  0x395ce0) into buffer VA 0x16ef6b0.

The formatter 0x39b660 clamps negatives to 0 and writes ASCII digits, which
are the game's own digit codes (`0x30 + d`). The reader copies the record
without calling the getter. It writes text records as they are and numbers
as plain digits, without padding or group separators. It keeps the token,
so the page stays silent, for types it does not know, the placeholder, the
offset `0xa` glyph and a slot without records. Medium
confidence: the slot the reader passes is the window slot, the same one the
interpreter passes to the getter.

**Remaining limitations:** no FMV/event-subtitle path, dedicated tutorials,
unresolved value record types,
native-voice qualification or T-key dialogue review. The experiment treats its
accepted pages as unvoiced, so it can duplicate native voiced dialogue and
does not implement the saved voiced-dialogue policy. Keep it disabled for
distribution. F11 still repeats the last speech through the existing system.
Real callback affinity, first visible focus, reveal timing, pointer lifetimes,
NVDA speech, queue pressure and latency remain live-check requirements.
The ordinary text-window close/event-end path remains unmatched; immediate
cancellation at that boundary is not claimed by the experimental capture guard.
Worker diagnostics report capture duration and preparation age; they do not
prove time to audible speech. No latency budget is claimed from these static
or synthetic results.

## November 25. Main-story field navigation and arrival

`FFX2_EXPERIMENTAL_NAVIGATION=1` requires the hash-locked FFX-2 path.
`--ffx2-experimental` enables it. Plain `--ffx2` leaves it off. Confidence
below describes the installed Steam executable and original Luca event assets.
Every executable address in this section is an RVA. Add the current module base.

- **High, player and controller.** `0x323040` walks controller slots from
  `0xd924d8` with stride `0x238`. Slot zero must be active, have field control
  (flags & 3 equal 3), and have index zero at +0x1a. `0x32ca40` attaches the
  player at `0x32cb6c` and sets control at `0x32cc3e`. `0x32c890` withdraws
  control. Setter `0x2e01a0` writes `0xd6e260`. `0x2d62f0` walks the actor
  pool at `0x18c9604`, count `0x18c9600`, stride 0x910, active byte +2.
  `0x2dfe90` uses `0x2e5be0` for float XYZ at +0xc/+0x10/+0x14.
  `0x2e5c50` reads yaw at +0x158 in radians. `0x2edc30` clears the signed
  floor index at +0x838. Main-story gates are `0x9c5570` and `0x12ef654`, both zero.
- **High, input and camera.** `0x205456` calls the pad sampler `0x2df5f0`.
  It writes buttons to `0x18c664c` at `0x2df606`, horizontal to
  `0x18c6645` at `0x2df63c`, and vertical to `0x18c6644` at `0x2df64c`.
  Field movement `0x2df700`, called at `0x2056d7`, reads the pair at
  `0x2df706` and `0x2df715`. The next native sample replaces both bytes.
  `0x2ef4c0` reaches `0x250d20` and `0x25a090` for the direction from
  camera eye (+0x7ac) to target (+0x60), under pointer `0x16ccd78`.
  `0x2dfd84` selects overridden angles. Auto walk declines angle override
  `0xd6e29c` and nonzero offset `0xd6e25c`.
- **High, collision.** `0x2edc30` publishes root `0xd6e5c4`, faces
  `0xd6e5b4`, signed count `0xd6e5b8`, vertices `0xd6e5bc`, and scale
  `0xd6e5c0`. Root +0x18 points to vertices. Root +0x1c points to a block
  with count +8 and faces +0xc. `0x2ed180` and `0x2ec7d0` index 16-byte
  faces and 8-byte signed vertices. `0x2ebc70` uses actor flags +0x1a4 and
  collision group aliases 48–63 in `0xd6e508`. Its byte selectors at
  `0x2ebd04` and dispatch at `0x2ebcec` match the shared collision decoder.
  **High for Luca**, signed vertex count at root +0xa. The original
  `lchb00..03/bin/mapout.vpa` floors have 305, 612, 737 and 722 vertices and
  439, 981, 1158 and 1160 faces. The largest referenced vertex is count minus
  one on all four floors. Every neighbor fits its floor. The relocator
  `0x2eec90` repairs +0x18/+0x1c and each face-table pointer before publishing.
- **High, workers and exits.** `0x324f30` combines the active total at
  controller +0xc, group counts +0x14/+0x16/+0x18 and base +0x1c.
  Group strides are 0xb98/0x558/0x5b8/0x2e8. Worker +0/+4 identify the
  script header/chunk, +0x2e is its local index and +0x9c holds its actor.
  `0x32f5c0` selects callback overrides at worker +0x44 or the type default
  at `0x95a4d8` (talk channel 0), `0x95a4e8` (type-2 line channel 4),
  or `0x95a4f8` (type-5 line channel 4, entry 2).
  `0x3269a0` resolves geometry at +0x558. The native talk test at
  `0x3210ff` uses range +0x40 plus controller +0x1f0, height +0x2c and
  worker eligibility flags. `0x2e6540` compares actor +4 with a model key.
  The preparation worker orders named actors and labeled exits and builds routes.
  **Medium**, classification of model keys beginning with n/c as people.
  Other model keys default to objects. Multiple actors can share a model key.
  Current speech uses the [field destination naming rules](#field-destination-names).
- **High, room and localized area name.** `0x20c810` returns the save at
  `0x9f8510`. The map jump at `0x34c5b0` preserves the former room at
  +2 and writes the new room at +0 (`0x34c638`, `0x34c65c`).
  `0x326b00` selects the area word +0xe, or +0xd4 when byte +0xd6 is set.
  The current-area display at `0x36afb2`/ `0x36b179` supplies this ID to
  `0x326b20`. The lookup selects bank zero from `0x12d6200` and its +0x2c
  table through `0x3944b0`. First word / 4 bounds the area. Language bit 3
  at `0x9ffce0` (`0x20c680`) selects the word in each four-byte entry.
  Charset pointer `0x9eade0` is the existing English decoder binding. Poll
  at the end of controllable field movement. Queue owned bytes on a room,
  area or generation change, and retry when resources are late.

The 32 identities in `ffx2_luca_exits.inc` come from original
`jppc/event/obj/{op,lc,lu}` EBP scripts. Each accepted type-2 local has a
crossing callback with literal map-jump arguments. Example: `lchb0200`,
5931 code bytes, 13 workers, locals 10 and 11. Branches in local 10 can
select rooms 0xb9, 0x113 or 0x9c. A numbered exit avoids announcing one
branch's destination before the game selects it. This coverage excludes
unidentified story triggers, untalkable scenery and unproved callback variants.

The opening uses `open0000` (area 42, stadium entrance), `open0100` (43,
Dock 1), `open0200` (44, Dock 2) and `open0300` (45, Dock 3). These names
and indices agree with the English `menu/macrodic.dcp` table at +0x2c.
**High** for opening-line identities: in `open0100`, local 14 requests the
next sequence and transition to room 0xba, entrance 0. In `open0200`,
local 23 requests the next sequence and room 0xbb, entrance 0. Local 22
returns to room 0xb9, entrance 1. In `open0300`, local 28 requests worker
17 entry 2, the encounter sequence. These gates are type 5 rather than the
ordinary type-2 doors. `0x320cc0` dispatches type 5 to `0x3227a0`.
`0x322820` compares the monitored actor's motion to both endpoints at
worker +0x284 and +0x2b4, applies height at geometry +0x1c, and at
`0x3229c9` requests crossing channel 4. `0x32f736` tests the channel bit.
Navigation labels these active lines “Continue chase,” “Return to previous
dock” and “Boss approach.” The routes cross the line. Native scripting owns
the encounter.

`open0200` local 2 has the only nonempty type-1 talk entry in the playable
dock scripts. Its initializer requests model 8, and the original `c008`
texture contains the stitched Moogle costume and pom-pom. The reader says
“Moogle” only for this script identity, talk entry and current model key
`c008`. Other model variants use the ordinary actor naming rules.

### Main-story navigation audio and battle return

The experimental provider uses the field, pad, room, camera and collision
bindings above. The shared PInput update (X-2 RVA `0x6b50a0`) also samples
battle state when field movement stops. The three navigation hooks stay
inactive until the group is ready. Last Mission keeps its own browser.

**Proven statically** on the pinned executable, image base `0x400000`.
The byte at RVA `0x9f68a0` has preferred VA `0xdf68a0`. Encounter setup
at `0x2076c0` writes 5 at `0x207b95` (`C6 05 A0 68 DF 00 05`) or 4 at
`0x207c12` (`C6 05 A0 68 DF 00 04`). The dispatcher at `0x2099e1`
loads it and bounds the index after subtracting four
(`0F BE 05 A0 68 DF 00 83 C0 FC 83 F8 23`). The function at `0x207c70`
tests for zero (`80 3D A0 68 DF 00 00`) and clears the byte at `0x207d4c`
(`C6 05 A0 68 DF 00 00`). The getter at `0x207e40` is
`0F BE 05 A0 68 DF 00 C3`.

**Inferred** phases 1 through 0x27 mean a battle is in progress. Zero alone
does not prove that the results screen has closed. A failed read or an
out-of-range value prevents movement. Only an engaged walk can resume.
The shared timer allows three seconds of free field control for a battle
to begin. After battle, require one second of stable control and generation,
the original room, at most 22.26 units of player drift and a fresh route.
The return expires after 60 seconds. A newly observed room or a replacement
actor cannot inherit the walk.

Selection is in memory only. A scan restarts the current category. A new
visit clears the row and retains the category. After a control interruption,
reattach only to a unique authored script, local, callback and model match.
Battle resume also checks the shared name, ID and five-step target bound.
FFX, X-2 and Last Mission use separate browser storage. The shared camera
owner remembers the last spoken target for up to 60 seconds in its generation.
No target is written to settings or a save.

Only a new request copies the list and route floor. Movement supplies the
selected worker, pose and collision facts. The wall worker caches geometry.
Preparation computes route bearings and submits audio to the shared SDL
mixer. FFX releases the parked SDL owner from its controller pump. X-2
has no such pump, so bootstrap signals that owner after creating its events.
It initializes events and audio without opening a mod gamepad. Only the
device worker waits for audio readiness.

The pre-hook at `0x32c890` signals a control transition before the actor
setter runs. During an active field walk it starts the existing 600 ms
pose grace period measured from the last verified movement tick. The input
pump enforces expiry even if field callbacks stop. While suspended the mod
silences cues and leaves native axes untouched. A fresh movement tick must
verify the same room, epoch and actor. The surviving walk can restore its
audio context after checking the live floor and target. Assisted arrival
waits for the walker to confirm the approach.

**Bridge pilot pad, inferred.** Two Bridge stops showed zero flags and
different states, 137 (0x89) at 609 ms and 139 (0x8b) at 625 ms. P reported
4.5 steps in both runs, as early as 367 ms after the second stop. Gagazet
also showed 137 at 641 ms before the jumping tutorial. The old stop log
combined the stored pose failure with current controller bytes. It did
not record the actual callback, actor binding or distance at expiry.
The last “Route to Brother” hint came from the camera cut cue.

**Native actor binding.** Withdrawal passes null to the controlled actor
setter at `0x32c89a` before clearing controller bit 1 at `0x32ca2e`.
The usual restore installs the player worker's actor at `0x32cb6c`.
The alternative at `0x32cc47` passes null and still sets bit 1 at
`0x32cc56`. Either observed state can therefore lack a controlled actor.
The offline fixture reproduced both stops this way.

**Observed at expiry.** In room 182 the input pump reached 610 ms with
controller 137, flags zero, destination 3 and `source=player-worker`.
The controlled actor slot was null and the player worker supplied a live pose.
`reason=target enabled` with `old=1 new=0` means the eligibility test returned
false. The check stopped before validating the callback, talk shape, actor
or distance. P reported 4.5 steps north about 27 seconds later. The log
cannot identify the failed bit or establish that a script disabled talk.
In Gagazet room 179, controller 137 at 625 ms correctly stopped the walk
to the Save Sphere before the jumping tutorial.

Only a walk to the English talk target Brother in room 182 can finish at the
pad after a controller gap expires. Require 137 or 139, zero flags at
controller +0x1a, a fresh pose and camera, the original actor, epoch, room,
floor geometry and stationary target, and at most five horizontal steps
to the model. Use the current position even when the script still holds
control. An old position could be on either side of the five-step limit.
That limit rounds up the later distance reports. It does not establish talk range.

The terminal check alone accepts a disabled talk worker. Keep the worker
slot, address, header, chunk, local ID, callback, actor, model, live pool
membership, party binding where present and talk shape checks. Keep the
0.1-unit stationary drift limit for the talk center and model. Measure
the five steps against the fresh model position even within that drift.
All four talk fields must be readable. The arrival log records the state
word at +0x34 and bytes at +0x36, +0xaa and +0xab in hexadecimal.
Ordinary talk eligibility still requires state bit 0x80 set, mask 0x220
clear, mask 0x08 at +0x36 clear, +0xaa equal to 1 and mask 0x01 at +0xab set.

Only when the controlled actor slot reads successfully as null may this
terminal check use the player worker. Native code at `0x320cd7..0x320cfe`
resolves controller +0xa through the worker layout. Check type 1, local
ID, +0xaa and party assignment before reading worker +0x9c, following
`0x32cad1..0x32cb10`. The actor must still be live in the current pool
and match both the plan and the last field tick. Read its position now.
An observed controller gap survives a null actor during reattachment.
An isolated missing actor never establishes that gap.

For either controller state, the walk owner sends the validated final
pose to the field motion queue for the matching walk, epoch, room visit
and revision. A disabled talk worker can outlast the control gap. Ordinary
movement still rejects it but preserves the queued chime for that completed
pad arrival. The worker checks the serial,
context and 250 ms age limit before consuming the route's single arrival
cue. Neither path writes axes or arms battle resume. The terminal pose
never restores navigation.

At expiry, record the callback and pose source on arrival. A failed
pilot check logs its first rejection once as `FFX-2 pilot pad declined`
before stopping. A negative step value means no validated distance.
The control stop includes the room, destination ID and pilot flag even
if the plan lacked the pilot tag. The input pump runs on the native owner
and identifies itself as `checkWalkGap`.
The [gameplay checks](ffx2-ingame-checklist.md#navigation-audio-and-battle-return)
cover cue timing, control changes, and battle transitions that offline
fixtures cannot establish.

### Field destination names

Addresses here are RVAs in the hash-locked main-story X-2 executable.
Worker +0x40 starts at -1 (0x3275cc). The type-1 setter at 0x319b18 and
the binding at 0x32d290 copy the assigned ID to actor +0x198 (0x2e6049).
The game's SET display at 0x3386c0 identifies IDs 0, 1 and 2 as Yuna,
Rikku and Paine. Navigation requires agreement on both records before using
the current 40-byte character name from 0x20c470. The Dock 2 costume keeps
its visible Moogle identity.

Field call 0x64 assigns a message to a window at 0x313a30. Getter 0x326610
reads the primary bank at controller +0x34 and reconstructs an offset from
an eight-byte message record. Call 0x6a opens the window and supplies those
bytes to the setter at 0x314dd2. The page preparer measures the text before
control 0x03 at 0x39ba32 and stores the result at window +0xb8. The Subtitle
Names option reads bit 5 at 0x20c640 and the renderer tests this width at
0x398aff. Opening-script examples include an empty heading, literal question
marks and a dictionary token at the start of `open0300` message 12.

The experimental reader walks the first 512 bytes of the Talk entry in
instruction order, up to its first return. ATEL opcodes from 0x80 carry a
two-byte operand. Both immediate (`0xae`) and constant-pool (`0xad`) arguments
are supported. Pool indexes are bounded by worker header +4, with the relative
pool offset at header +0x18; unreadable or out-of-range arguments retain the
numbered fallback. The first literal set (0x64) names the actor only when a
literal open (0x6a) on the same window follows before that return. Celsius
Talk entries put camera, facing and branch calls before the first set. The
Cabin Barkeep (`hiku3000`/`hiku3500` worker 6) sets message 104 at byte 134
of entry 2. Its heading is dictionary token 19 7f. A sample of 200 Talk
entries in the `bs`, `hi`, `ki` and `lu` groups set their first message
between bytes 33 and 419. Unnamed villagers start with an empty heading. A
person can use a literal speaker, a nonparty character-name token or a
dictionary-name token in that heading. The shop request below still needs
the strict literal prefix. A prop with an exact Save Sphere, Treasure Chest or Shop
heading gets that category. A direct 0x401d request with selector 0x20000
also identifies a shop (0x328179, 0x778a22, 0x365b11, 0x3645ea, 0x36563d).
The Dock 3 encounter line is an Event. The lines that change docks are Exits.

An unmatched row uses its kind and one-based worker slot. This number is unique
in the current field snapshot and survives distance sorting. Compound scripts,
unmarked props and unsupported text can therefore still say “Object” or
“Person” followed by a number. The retained opening scripts contain no working
shop, save sphere or treasure chest Talk sample. See the [Celsius and Upper Tier
bindings](#celsius-and-upper-tier-bindings) for the later field scripts and
the [nonvisual checks](ffx2-ingame-checklist.md#field-destination-names).

To replay the three forward chase lines, build the navigation fixtures, then
run `python src/native/tests/ffx2_luca_replay.py <FFX2_Data.vbf> <ffx2_nav.exe>`.
The helper reads the dock floors and entrance-zero coordinates, pairs them
with each line's six original float operands, and exercises the same destination
and route handlers. Actor/control, camera and collision remaps are fixture
inputs. No game assets are included with the mod.

From entrance zero the original-floor replay crossed all three forward
lines in 207, 333 and 44 simulated stick samples respectively. The fixed
test camera and synthetic speed do not measure gameplay time. A separate
fixture timed the key handler through first prepared route speech at
0.054 ms cold, 0.050 ms warm and 0.728 ms with 500 worker slots and 2048
faces on the test host. Four rapid queued actions and a fifth refusal
recovered. The full input queue, NVDA, the game's frame scheduling, camera
cuts, frame-to-frame collision updates and encounter handoff require the
live checks. A new walking plan older than 250 ms is discarded, and 1500 ms
without measured progress stops steering.

The final MSVC x86 experimental build and focused runner passed. The
location fixture counted 556 checks enabled and two disabled, and the
navigation fixture counted 4386 checks, including guarded memory reads.
The mesh fixture and default-off navigation executable also passed.
The full runner logged 170 PASS lines before an existing utility fixture
required external `native/collisionReplayBody.bin`. The available 211-byte
reference slice produced FNV-1a `d9899468c68fd5dd`. The fixture requires
`513793fdee6b7a5d`. The original expectation is preserved.

Luna implemented the bounded mesh adapter and the location adapter as
separate assignments. Sol reviewed them, integrated the control-loss and
input paths, and verified the resulting readers and original dock routes.
A third Luna assignment ran the full suite, isolated the linker stall and
verified the remaining external-input mismatch.

Discarded leads: the adjacent save-preview branch at `0x36b17c` supplies a
different area's index. Calls to the name getter occur while browsing menus.
Neither is an arrival event. An FFX camera address match alone also failed
to establish X-2 input orientation. The binding follows the X-2 movement call chain.
Step counts use FFX's 11.13 coordinate units per step pending X-2 calibration.

## November 25 offline fixes and remaining live checks

Evidence uses the 12,281,600-byte US Steam executable, SHA-256
`6ea7f142f129a43bdaea7eaabda4477a9057e60d12fdae367530c63e9a14cd69`.
Addresses below are RVAs unless marked VA. New speech uses the existing
experimental build flags.

- Auto walk compares the controlled actor's group-13 collision bit (0x4 at
  +0x1a4), remaps, geometry and live target on every sample. Other flag changes
  cannot alter that floor test. Run 9's composite stop message did not record
  which input changed. Same-room reselect uses a unique authored script/local
  identity plus callback and model. A new room visit retires the selection.
- The shared FFX destination browser orders the captured rows, filters the
  active category, and announces the count before its first row. X-2 supplies
  the script and actor identity used to restore a selection after control returns.
- Dock 2 event `open0200`, locals 20 and 22, both request room 0xb9,
  entrance 1. The generic line initializer is at event PC 0x344c, the named
  return at 0x3640. The generic line can move at 0x3490 in another branch.
  The X-2 field reader keeps the named crossing when the active spans overlap and
  keeps the alternate generic crossing when separated.
- Location text getter 0x326b20 also serves menu previews. The current-room
  stores at 0x34c638/0x34c65c precede field readiness. The existing movement
  callback 0x2df700 supplies the first controllable pose and current area.
  Repeat M requests a new serial. A battle in the same room does not reset
  an already spoken arrival. Run 8 reported Dock 1 on the first controllable
  tick at 17:45:09.453. On a later same-room return the next name followed
  input silence by the same millisecond at 17:47:48.145, with zero queue
  and PRISM milliseconds. The log does not identify the input.
- Shop flag 0x20000 activates slot 9 at 0x36563d. Its constructor references
  menu-text IDs 0x10d9/da/db (Buy, Sell, Done) at 0x383d76/89/93. Sell
  categories are at 0x382d87/91, quantity at 0x3839d3, total cost at
  0x383b51 and transaction limits at 0x382e8e/9c. Dispatcher registrations
  at 0x3652f2/0x365328 bind slots B/C to VA 0xd62bb8/0xd62bdc. Their
  callbacks 0x3682d0/0x368370 log explicit SAVE TYPE / LOAD TYPE labels
  from VA 0xc4ac88/0xc4acb0. The US save text table includes the area
  selection and overwrite prompts. The X-2 save/load SWF
  selector is 0x12acb0, reached through 0x11d294/0x11d8ab. The sphere's
  field request, row focus, actual price and quantity snapshots remain open.
- Field token 12 e0..e3 reads the save structure at 0x9f8510 directly.
  Seconds are at +0x12c and frames at +0x130. Modes 0/1 at 0xd9f315 select
  divisors 90/50. A nonzero flag at 0x9eaf7d selects speed 1, 2 or 4 from
  0x942280. Token 12 e4..ef reads per-window integers at +0x64 and +0x74
  through 0x12ef5b0. Formatters 0x395d00/0x395ce0 render the final component,
  seconds and final, or minutes, seconds and final. Fields have at least two
  digits. The worker uses the captured charset for the digits and colon.
- Value record types 0x33 and 0x36 read kernel names via 0x396120 and
  0x3960d0, masking the ID to 12 bits. Loader 0x208487 names `a_ability`
  and 0x2084bf stores its buffer at 0x9f8174. The US table has 162 auto
  ability records, including First Strike and Initiative. Types 0x13..0x23 normalize the full
  signed value into token pages of 208 at 0x39a1e8/0x39a201. Only resolved
  character, item and bank forms speak. Type 0x34's getter 0x23b840 returns
  zero. Type 0x35 uses the typed lookup at 0x225130. Type 0x38 uses a
  remap with an 0xff sentinel. Their displayed fallback text and native
  record lifetimes still need evidence. Unknown substitutions silence the page.
- Garment Grid name draw at 0x1f5c09 passes VA 0xdf5d78 to 0x1e4ca0.
  Getter 0x21df60 looks up field zero in the name table at 0x9f818c.
  In the node panel +0xe selects the grid. Resource pointer table 0x9f5c3c
  leads through the resource-relative offset at +0x24 to a block pointer.
  That block has a count and 32-byte records. Placement at 0x1f3539..43
  rejects a nonzero first signed word at block+4+32*node and plays sound
  3 at 0x1f37c8. Speech describes the placement refusal. Unlock conditions
  are unknown. Missing resources leave the ordinary node announcement intact.
- Last Mission uses the same executable with argument `FFX2_LASTMISSION`.
  The recorded session saw flag 0x9c5570=1 and StoryMode 0x12ef654=0 once.
  Top menu, Config, lists, battle and field navigation now require both
  main-story values. Shared event dialogue remains available for testing.
  `Docs/Scripts/Offline/last_mission_dump.py` reads the eleven US tables
  offline. Runtime readers do not use its output.

## November 26 shop

All addresses in the November 26 sections are RVAs for the pinned main-story executable unless marked VA. Offline evidence only. The shop, save and alternate item readers use `FFX2_EXPERIMENTAL_LISTS`. Battle uses `FFX2_EXPERIMENTAL_BATTLE`. Both flags default to zero.

Slot 9 (dispatcher 0x365280, flag 0x20000) owns Buy and Sell. Input wrappers 0x383070 and 0x384270 require a positive signed parent byte at +0x48. The active list object comes from 0x12d5e20 or 0x12d5e24. Shared input 0x3830c0 uses phase 5, visible byte +0x42, cursor +0x4c and count +0x30. The buy builder at 0x383cc0 accepts up to 16 item IDs from a ranged stock record at +2, selected by 0x12d5e0c from the table pointer at 0x12d5e18. Sell uses up to 256 four-byte rows at 0xdb8e00 or 0xdb9400. The active item/accessory table pointers are 0x9f8170 and 0x9f8190. Both names and prices use the selected record.

A buy price uses the unsigned item +0x88 or accessory +0x20 value, times the multiplier at 0xd934a0 divided by 100 (0x383be0, 0x384e5c). A sell price is a quarter of the base price (0x3851fd, 0x385353). The stock panel uses two bytes per low-byte ID at 0xdb9200 or 0xdb9800. The second accessory byte is equipped count. Sell gates the stock panel on row byte +2 at 0x38479c and drawing the name/price on +3 at 0x3852d1.

Quantity owners 0x383fd0 and 0x3842e0 render phase 3, signed amount +0x4c and unit price +0x64. The displayed total uses their product at 0x383b9d. Accept enters phase 4 and directly changes gil and inventory (0x3841cc, 0x3844c1). Cancel enters phase 6. The two shop limit messages share the return address 0x382eb3 at message constructor 0x38a6f0. IDs 0x10dc and 0x10dd supply capacity and insufficient-gil text. No separate purchase-confirmation text or success popup was established.

## November 26 Save and Load

Dispatcher 0x365280 maps 0x200000 to B (Save) and 0x100000 to C (Load). Slot callbacks 0x3682d0 and 0x368370 reach the X-2 frontend through 0x11d250 and 0x11d850. Selector 0x12acb0 chooses the SWF, including the Last Mission variant. The shared save reader accepts the main story and Last Mission. The Last Mission help setter is documented below.

The list opens at 0x12b380 and clears at 0x12ac40. Caller 0x11e3ec supplies 0x12b070 with the UI row index, the separately formatted slot number, displayed location and play-time string (arguments 0, 1, 2 and 7). See 0x11de01, 0x11e143, 0x11e14f and 0x11e2fa. Focus at 0x12afa0 takes scroll base plus cursor. Row indices are bounded to 0..199. New Save at 0x12adb0 has its own localized label (0x4d6, UTF-8 buffer 0x9ef748) and no file details. An index lacking a populated row carries no displayed empty-slot label.

The popup at 0x12b2f0 copies UTF-8 prompt and button buffers 0x9ef2a8, 0x9ef4a8 and 0x9ef528. Callers near 0x11d7fc and 0x11d815 choose the overwrite question and its two labels (0x4d9..0x4db). The overwrite caller sets choice 0 before or after dispatch, depending on the selected row (0x11d809 and 0x11d81a). Input changes that value before tail-calling the button update at 0x11d044. Button updates at 0x12ac20 use 0x9eb3b8, with 1 selecting the affirmative branch at 0x11d053. Close at 0x12ac80 ends the popup. The single-message popup 0x12b290 supplies UTF-8 at 0x9eee68. Dismissal uses 0x12ac60 (hidePopUpStd). Teardown at 0x12b440 releases the frontend and clears its pointer. These events retire pending speech. The field save sphere's first menu and its initiating request remain unbound.

## November 26 alternate Items lists

The shared input at 0x37e100 uses window mode +0x46. Alternate arrays contain 256 four-byte records, as shown by clears 0x37d350, 0x37d390 and 0x37d3d0. For each mode the owner, active phase and record family qualify the capture.

- Mode 2 is Accessories. Constructor 0x37c498 uses primary 0x12bf514. Rows 0xdb9400 contain 0x9xxx IDs from table 0x9f8190. Draw at 0x37f73d..0x37f810 uses byte +3 for the stock count including zero. Help at 0x37ebb2 requires a nonzero +3.
- Mode 4 is the character's field ability list (White Magic). Constructor 0x37caf1 uses the primary window and rows 0xdb9a00 with 0x3xxx IDs from 0x9f8164. Builder 0x37d641 reads action cost, 0x37d6db writes +3, and 0x37fa61..0x37fa6a draw it when nonzero. Casting debits MP at 0x37c8c2. A placeholder has no name.
- Mode 6 is Key Items. Constructor 0x37bca1 uses secondary 0x12bf518 over the dormant primary. Rows 0xdb9e00 carry 0x7xxx IDs. Loader 0x22a79e names `@important`. Getters 0x22a740 and 0x22a770 use table pointer 0xa12044. Draw at 0x37fc06..0x37fc1b requires +3, and 0x37ebce supplies help. No stock number is drawn.

## November 26 battle target and reveal boundaries

Target input 0x3604c0 publishes the selected mask at 0x360614..0x36061d. Potion uses the ordinary target selection. Read the character name, the side from ID +0xe, and current/maximum HP for allies. A missing character, HP field or charset, or a rejected queue packet, must allow the same still-focused ally to be retried. Group builder 0x35cc10 also runs from internal paths 0x3548da and 0x35493d. It cannot establish that the target selector is on screen.

The [December Scan trace](#main-story-scan) supersedes the earlier interpretation of 0x35f210. A Libra reference at 0x1ffcc1 names a Last Mission debug path. It cannot establish main-story visibility. For Spherechange, 0x3521df..0x3521f7 updates grid cursor help and 0x20c920 looks up dress information from multiple contexts, including near 0x35efc1 and 0x3608e9. The `%menu_dressup` asset at 0x8303b0 identifies the presentation. For the subsequent job commit evidence see [main-story battle events](#main-story-battle-events-and-rewards).

## November 26 tutorial pages and movie subtitles

0x361513 calls 0x34aab0 to load localized `menu/tutorial.msb` (path at 0x84a898). Slot 0x12 chooses a 16-byte tutorial record at 0x38023d..0x38024a, table VA 0xd63254. Then 0x380254 calls 0x37b1f0, which reaches script request 0x3296c0. The paths at 0x38026e and 0x3802d4 log script activity. Presentation code 0x380510 calls 0x3982d0 and draw routine 0x7ae0d0. These sites did not supply a final localized page, a current page index or a text-visible boundary. Shared field pages can already pass through 0x396fc0 and 0x39b9f0. Dedicated tutorial narration awaits a confirmed page producer.

Movie initialization at 0x137b93 calls 0x3959b0 (`TOInitMovie`). Other leads include movie startup logging at 0x14205c, a missing-video check at 0x3883d and the subtitle option check at 0x37b4a3. The `setSubTitle` call at 0xa607f..0xa60a2 belongs to ESC-menu setup beside other interface setters. None of these identifies a timed FMV caption, display lifetime or voice policy. No subtitle hook was added.

## Floating Ruins mission

December 15 offline evidence for the main story. All EXE addresses in this
section are RVAs in the Steam binary pinned above, image base 0x400000.
"Proven" means static disassembly or installed data. Round 19 reached Base
and established the early loss of tutorial targets before the physical moves.
Round 20 retained the tutorials but stopped at the Yellow Ring chest.
Use the [nonvisual route check](ffx2-ingame-checklist.md#floating-ruins-mission)
to qualify the rest.

### Proven scripts and approaches

The repository VBF reader and event parser read
`ffx_ps2/ffx2/master/jppc/event/obj/mt/<name>/<name>.ebp`.
The corresponding English bank is `new_uspc/event/obj_ps3/mt/<name>/<name>.bin`
under the same master directory. PCs below are byte offsets into ATEL code.
The chunk starts at EBP +0x40. Its dword +0x30 locates the code.
Name, code length, local count and code offset are respectively

- Upper Tier and shared ruins, `mtgz1200`, 96297, 107, 0x3a58.
- Interior, `mtgz1400`, 11916, 50, 0x1158.
- Summit path, `mtgz1700`, 11433, 21, 0x964.
- Summit, `mtgz1500`, 9507, 18, 0x7e8.

In `mtgz1200`, local 34 requests setup entry 3 on locals 56, 58 and 60
at PCs 0xc32a/0xc340/0xc356 and 0xc473/0xc489/0xc49f. Each type 5 line
sets six floats with CALL 0054 (RVA 0x310a60). Its entry 2 disables the
line with CALL 0056(0) and requests a sequence on 34. Those sequences
request local 40 entries 26, 27 and 28. The three paths are

- Jump point, local 56. Setter 0x15e03 from (145.93, 4.31, -52.43) to
  (151.81, 1.40, -46.72). Entry 0x15dc7 requests 34:10 at 0xd7ff.
  PC 0x10f21 sets message 29, bank +0x656.
- Climb point, local 58. Setter 0x15f01 from (107.53, 10.21, 26.91) to
  (111.88, 9.33, 24.09). Entry 0x15ec5 requests 34:11 at 0xd85e.
  PC 0x10f64 sets message 30, bank +0x6f3.
- Drop point, local 60. Setter 0x15ff9 from (60.85, -0.01, 32.60) to
  (60.96, 0.00, 35.36). Entry 0x15fbd requests 34:12 at 0xd8b2.
  PC 0x10fa7 sets message 31, bank +0x755.

These are tutorial approaches. The instructions use token 0b 36, action 5.
The experiment copies the current binding once per target capture. An
unreadable binding leaves just the point name. The tutorial lines can retire
before control returns. They remain a fallback when there is no qualified
physical approach. A current approach suppresses all three tutorial lines.
There is no new input, automatic jump or jump-window tone.

Run `python src/native/tests/ffx2_gagazet_replay.py <FFX2_Data.vbf> <ffx2_nav.exe>`
after building the navigation fixture. The replay checks the tutorial, timer
and effect calls and the two English clock banks. It uses `mtgz12` mapout
(1492 faces, 1264 vertices) and three independent starts from PCs 0x11f,
0x39a and 0x15f86. They represent the scripted arrival, a scripted movement
destination and a point on line 59. Each gives a route to its tutorial in
the fixture. The mandatory navigation run also checks every named route stop
against three installed meshes, adjoining connectors, outward aim, landing
connectivity, progress writes and a remapped key. It fails on missing data.
The route replay covers 71 stops with 142 cases plus the three original
lines and a separate chest sequence. Twelve starts use actor placements
or entrances. Others include earlier line midpoints and samples just
inside the landing floors. Each planned segment must fit on the starting
terrace after excluding vertical connectors and group 15. Tests check
the two stair transitions and three switch endpoints. The chest sequence
turns a synthetic camera and checks exact speech. Physical traversal,
runtime actor collision, camera placement and audible output need play.

### Floor and progress evidence

The native owner validates room, player worker zero, current actor, script,
floor counts and scale. It copies bounded values and indexes a constant
face table. The existing preparation worker builds speech and routes.
The derived target reuses the controlled actor's otherwise excluded row.
The target is revalidated against the current face and stage. The manual
route ends at the near rim. P normally aims two map units through the rim
to keep a bearing there. The chest crossing uses the actual lip on both
levels and speaks a camera-relative push at the edge. Auto walk cannot
take over a manual approach. A named script crossing requires the
enabled native player line and its callback.

ATEL dispatch at 0x31e91f/0x31e94a resolves indexed reads (A2) at
0x31eea6 through 0x328af0, 0x328e90, 0x326e30 and 0x326c70. Descriptor
records are eight bytes at chunk + [header+0x14]. Bank zero selects
0x3269f7 through 0x3269d0/0x326ab8. Its base is [controller+0x2c].
0x31b709 selects the field controller 0xd924d8. The low 24 bits give the
offset and 0x326cdd gives byte stride for type zero. The scripts use
descriptor zero (0x20000a00) for story progress through 1500. In
`mtgz1200` the pool at +0x1958 has descriptor 11 (0x01000099, count 2)
and 12 (0x0100009b, count 1). Interior descriptor 3 at pool +0xc20 and
path descriptor 4 at pool +0x528 share the first pair of bytes.

The following script calls, coordinates, flags and mesh connections are
**proven**. Labels, chosen paths, movement type at each rim and whether
control returns on a specific face are **inferred**. The source/connector
face pair on every manual move is in
[`ffx2_gagazet_steps.inc`](../src/native/ffx2_gagazet_steps.inc).
Positive Y is down. Vertical walls divide terraces. Group 15 spans also
separate them. A popup changes neither test. A new settled face selects
the next move, including when the script moves Yuna. There is no saved
step counter. Backtracking selects the approach for the current terrace.

- **Upper Tier**. Actor 0 entries 27–29 include movement coordinates at
  0x39a/0x400/0x44f. Their projections are on faces 555, 549 (shared
  edge with 551) and 473. Each remains on the approach side of the
  respective move. The first jump and climb use 554/1229 and 548/514.
  Faces 467–476 retain Drop point after the popup. On 477–478 the same
  selection says Gap jump. Holding the action is the onward choice.
- **Yellow Ring recess**. The first chasm has a group-15 span. The recess
  has none. Its near connection is 478/511 at (5.88, -0.15, 50.00)
  down 29.88 units to 480/512 at Y 29.72. These share X 4.61–7.14.
  The far wall 483/509 at Z 79.98 rises to 485 at Y -0.15. Actor 18
  at (4.47, 26.13, 76.80), PC 0x7530, stands across the lower approach.
  Both reported stalls are about 9.5 units from its center. The old
  route aimed at that wall. P used (5.57, 25.87, 81.98), 14.36 horizontal
  units from (7.1, 27.1, 67.7), or 1.29 steps at 11.13 units per step.
  East was a camera-relative octant. Shift+M reports actor yaw.
  On 479–483, Return climb aims back toward decreasing Z. The upper
  jump approaches increasing Z across the 29.98-unit gap. The descending
  edge branch at 0x2ecd26 calls 0x2ec3b0. With actor +0x1a4 bit 0x4000
  set and +0x18c unequal to 1, held input mask 0x40 selects 0x2ec470
  and release selects the fall. The near return is below the 30-unit
  limit at 0x2ecd72. Round 19 crossed with X and Right, with no recorded
  takeoff coordinates. Actual launch, reach and landing remain inferred.
- **Stairs and lift**. Line 61 requests 34:13, which sets byte +0x99
  mask 0x02 at 0xda28. Stairs and Foot of stairs now end inside faces
  1255 and 1271. The former 1.5-unit goal stopped on 1254 and then on
  the 1257/1271 seam. Walk targets use a 0.5-unit goal.
  Exit line 62 requests 34:14 and sets mask 0x04 at 0xdbd6. Elevator
  controls approaches the interaction at (35.32, 69.99, -35.20), radius
  10.5, local 45 at 0x157ec. The old endpoint was 10.96 units away.
  The new marker is on face 525 at (35.32, 69.99, -25.20).
  The first choice in 34:15 requests 0:49. PC 0x9c3 places Yuna at
  (47.76, 559.98, 6.83). PC 0xe118 sets mask 0x08. **Base still uses
  mtgz1200, room 179**.
- **Base and start**. The eastern route crosses five descending walls,
  two group-15 spans and six ascending walls. It leads to line 64 at
  0x161bf, (207.14, 530.44, 134.13) to (290.90, 529.98, 162.20).
  Entry 64:2 requests 34:17 and 34:18. The latter calls 014a(3072,0,0)
  at 0xe798 and requests 34:19. That sequence shows the banner and
  objective, requests 37:2 for the clock and sets +0x99 mask 0x20 at
  0xebf3. The lift alone cannot start this sequence.
- **Race**. Race jump, Race drop, Race climb and Entrance jump lead to
  line 65. Its two branches set +0x99 mask 0x80 at 0xee78 or 0x16206.
  Exit 49 calls 0011(210,0) at 0x159de. The reciprocal exits and entrances
  identify room 210 as `mtgz1400` (3031 faces, 1828 vertices).
- **Interior**. Switches 17/18 have centers at 0x1de3/0x1e37 and
  radius 10.5. The first marker moved from X -73, beyond the floor,
  to -72. The old projected route already ended in range. Entries 7:3/4
  set +0x9a masks 0x20/0x40 at 0xf9a/0x10f2.
  Both lead to the group 48 change at 0x15d9. This route visits both.
  Their necessity for mission completion is unproven. At Z 192.20 the
  near rim is Y -9.98, the bottom 19.99 and the opposite rim -19.99 at
  Z 207.30. A direct climb from below would rise 39.98 units. The
  collision path computes a height difference at 0x2ecc6d and rejects
  values above 30 at 0x2ecd72. The descending branch below -3 can call
  0x2ec3b0, where input mask 0x40 distinguishes a jump from a fall.
  Guide a held jump across the 15.10-unit gap. If Yuna falls, direct her
  back up the 29.97-unit near wall. Actual reach is inferred. Passage, pillar
  and exit edges lead to 20, which calls 0011(179,3) or 0011(210,3)
  at 0x1f7d/0x1f95. The second path uses the gallery. Its exit 22 calls
  0011(179,3) at 0x208d. Gallery side climb covers a lower landing.
- **Outer walkway and finish**. Line 66 requests 34:21/22, setting
  +0x9a mask 0x02 at 0xf1ad/0xf2f3. The two jump spans flank three tower
  climbs. Entries 0:83/84 can move the player to (-82.89,354.56,92.00)
  and (-109.76,268.46,67.62). Line 67 stops the timer and sets +0x9b
  mask 1 or 2 at 0x16319/0x16343. The first branch enables line 68 on
  the third landing. Its 34:24 sets mask 4 at 0xf562. After seven climbs
  the two branches use exit 52 or line 69 and 34:26. Both transfer to
  (207,0) at 0x15b5e/0xf79f. No timing result is inferred from these bits.
- **Summit path and summit**. Room 207 is `mtgz1700` (204 faces, 157
  vertices). 13:6 names 207 at 0x1782. Exit 18 returns to (179,7).
  13:7 requests battle 1281 at 0x19f8. 13:8 can move Yuna through the
  exit via 0:12/13. During field control, enabled exit 19 alone names
  Summit. Its crossing goes to (208,0) at 0x2c27. Room 208 is
  `mtgz1500`. Its only exit 16 goes back to (207,1) at 0x24af.
  Entry 11:1 can request 11:6/7 directly. No further manual crossing
  to complete the mission is established.

### Proven field pages and countdown

CALL 0064 sets a field page (0x313a30, 0x326610) and 006a opens it
(0x314cc0). Existing reader sites include 0x396fc0 for text, 0x39b9f0
for readiness and 0x3926e0 for choices. Keep this single page owner.

- The arrival uses slot 0, messages 10 through 16, PCs 0x102c5 through
  0x1077b. The three tutorials above use slot 1. Action Command Tutorial
  is a separate message 32 at 0x10fea, bank +0x7c4.
- The two round 19 gaps just before Jumping Tutorial 2 (11:55:28.551 and
  11:55:31.554) match 34:12 requesting 1:31 then 2:30. These request
  40:42/54 and slot 0 messages 38/47 at 0x1149a/0x11b36. The elevator
  gap at 12:09:01.330 matches 34:15 requesting 40:45 at 0xdcd9,
  message 41 at 0x1169b. All three English records are exactly 03 00,
  one line break and a terminator. No printable text or binding exists.
  The timestamp mapping is inferred from sequence. No new utterance is
  warranted. The request for 40:29 at 0xdf81 is on a different elevator
  branch from the Brother dialogue.
- Later locals 47 and 48 place message 9, bank +0x410, in slot 4 at
  0x158e5 and 0x15946. This is the contextual action icon and “Jump”.
  Elevator Controls uses message 6 at 0xff5d, 0x100d4 and 0x101ca.
  Choice 7 follows through CALL 013b. Message 8 at 0x1022c is the
  inactive response. The interior switch uses the same page/choice path
  (messages 0 through 2, PCs 0xf22, 0xf4c and 0x123a). Summit dialogue
  uses slot 0, messages 0 through 4 at PCs 0x19fc through 0x1ca8.
- The objective uses slot 1, message 4 at 0xeb79, bank +0x2ff.
  CALL 0262(360,0) initializes six minutes at 0xfb69. The ruins set
  slot 3, message 5 at 0xfb8a/0xfbea, bank +0x3b5. CALL 0264(4) starts
  at 0xfbb4/0xfc02. The interior restores saved values at 0x1388, sets
  slot 3, message 3 at 0x13a9, bank +0x7f and starts at 0x13c1.
  Both banks contain exactly `03 09 30 03 0a 88 12 e2 00`.
- The global time token dispatch at 0x399fd0, 0x39a033, 0x395d00 and
  0x39b6fa/0x39b714 uses the seconds getter at 0x32d6c0. Field save
  lookup uses 0x34a6f0 and 0x20c810. CALL 0262 uses 0x314fc0/0x32da50.
  CALL 0264 uses 0x315230/0x32dbe0 and stores 4 OR 2, mode 6.
  RVAs 0x3271fc through 0x3272df gate updates and decrement the whole
  seconds on fractional underflow. Zero requires both fields to reach
  zero. CALL 0265 uses 0x315340/0x32dc40. Ruins local 67 closes slot 3
  before the stop at 0x162f3. Expiry alone conveys no result.

The field-text experiment samples bounded values on the existing native input
owner (PInput RVA 0x6b50a0). The field worker formats an owned notice.
A changed epoch, scene or presentation kind retires queued notices. Automatic
marks are a mod choice at opening, resumption, 300, 240, 180, 120, 60, 30,
10, 5 and observed zero. A missed mark uses the current value. Plain T
requests the current value only in the qualifying field. Battle retains T.

### Proven mission graphics

The US effect asset is `magicFiles/FFX-2/magic_0718_us.dll`, SHA-256
`6CC6146DD9D661BC0CBE90C87789194EFDFD2234641DEF537E8DBCAD74DD4FAB`.
The ruins request effect 718 with CALL 00db at 0xeb37 and set bit 6
with 017a at 0xeb4c. PC 0xeba6 sets bit 8. The two summit paths request
718 at 0x14d6/0x18b8, set bit 5 at 0x14eb/0x18cd, then bit 8 at
0x14f7/0x18d9. The EXE's 0x319e10 and 0x32a4b0 set the indexed flag.
0x457200 returns the active effect ID or -1. The graphic path at
0x4072c1 through 0x40733c uses the getter at 0x325750. 0x4578da supplies
the function table with that getter at +0x420.

The following are **DLL RVAs**. 0x2390 through 0x23b7 copy indexed
flags to 0x9eebc + 4*i. 0x124e selects track 0 for bit 5 and 0x12d3
selects track 7 for bit 6. Bit 8 begins dismissal at 0x1558. The model
block at 0x6990 has its track table at +0xd0. Track offsets +0x100 and
+0x43d00 select glyphs through frame property 0x50, index +4. Matching
UV records at +0x53d50 + 0x20*index against the alpha channel of VBF
`ffx-2_data/gamedata/ps3data/magic/magic_0718/tex_us/d3d11/15360_19_0_0_512_256.dds.phyre`
identifies “Mission Complete” and “Mission Time”. The respective letter
runs in reading order are `0 1 2 2 1 3 4 7 3 8 9 10 11 5 11` and
`0 1 2 2 1 3 4 23 1 8 11`. No separate result rows were established.

### Inferred behavior and pending live reads

These checks describe future authorized observation. The addresses and
offsets above are static evidence. Their simultaneous values, game timing
and audible output need gameplay confirmation. Use 32-bit pointers.

- During field control expect bytes at 0x9c5570 and 0x9f68a0 and dword
  0x12ef654 all zero. Check u16 0x9f8510 for room 179 at the original
  start and Base, 210 inside, 207 on the summit path and 208 at the
  summit. At controller 0xd924d8 expect byte +0 masked by
  3 equal to 3 and u16 +0x1a zero while walking. Read player index +0xa,
  total +0xc, group counts +0x14/+0x16/+0x18 and worker pointer +0x1c.
  First worker local u16 +0x2e should be 0, header [worker] kind 1,
  chunk [worker+4]. Compare chunk +0 length, +0xc name offset,
  +0x34 u16 count and +0x38 first header offset with the script above.
- Before a page, on dismissal and on landing compare [0xd6e260] with
  [worker+0x9c], read actor s16 +0x838 and floats +0xc/+0x10/+0x14.
  At [controller+0x2c] read u16 +0xa00 and bytes +0x99..+0x9b.
  Record floor count (s32 0xd6e5b8), scale (float 0xd6e5c0) and vertex
  count (s16 [0xd6e5c4]+0xa). Expected count, vertices and scale are
  1492/1264/39.060284, 3031/1828/35.572144 and 204/157/43.984036
  respectively for ruins, interior and summit path. Compare the face
  to the [terrace table](../src/native/ffx2_gagazet_route.hpp). Record
  camera XYZ triples at [0x16ccd78]+0x7ac (eye) and +0x60 (look-at).
- The four group counts are total minus the three tails, then the u16s
  at +0x16, +0x14 and +0x18. Use strides 0xb98, 0x558, 0x5b8 and
  0x2e8 respectively. Find lines by local ID, not by array index. Check
  local 56/58/60 header kind 5, +0x34 bit 0x80, +0xab bit 0x10,
  monitor +0x2ac equal to 0xffff or the player and channel 4 entry 2
  (override pointer +0x44). Compare float endpoints +0x284/+0x2b4 and
  height +0x2a0. Expect bit 0x80 cleared after use (0x31144a through
  0x311459). A scan need not contain all three at once.
  Check the same fields on 61, 62 and 64 through 69. For exits 49/52,
  20/22 and 19 use kind 2, callback 4 and geometry at +0x558/+0x588,
  height +0x574. Record which remain enabled as control returns.
- Compare idle, held action and release around movement 0x2df700. Sample
  dword 0x18c664c after 0x2df5f0, expected mask 0 / 0x40 / 0. Read
  [0xd6e260] actor floats +0xc/+0x10/+0x14 and floor s16 +0x838.
  For the candidate collision path at 0x2ec400 inspect its actual second
  argument face. Read ([0xd6e5b4] + 16*face + 0xc) dword masked by 0x7f,
  remapping 0x30 through 0x3f via dword 0xd6e508 + 4*group. The branch
  calling 0x2ec470 requires group 15, actor byte +0x18c unequal to 1,
  dword +0x1a4 bit 0x4000 and input mask 0x40. These predicates are
  proven for the branch. Its relationship to the first chasm is inferred.
  At the passage compare float 0xd6e638, dword 0xd6e63c and actor bytes
  +0x18c/+0x18e across the Z 192.20 takeoff and Z 207.30 landing. Note
  any alternate landing or scripted move. Never force these values.
  Later lines 91/92 check input 6 at 0x16acf/0x16b61 (getter 0x30f4e0)
  and can request actor entries 83/84. No first-jump window is established.
- For a visible page read [0x18ceb20 + 4*slot] after 0x39b9f0. Expect
  byte +0 equal to 1, +1 equal to slot and pointer +0xf4 to the current
  encoded text. Compare slot 3 against the exact token above. At 0x9f8510
  read signed dwords +0x12c (360 down to 0), +0x130 (fractional frames
  0 through 89) and +0x134 (6). Compare at start, threshold, interruption,
  interior resume and close. At each banner check dword 0x96e400 for
  718, signed 0x96e404 unequal to -1, dword 0xd934a4 masked by 0x1ff
  equal to 0x40 in the ruins or 0x20 on the summit, then bit 0x100 on
  dismissal. Overlap with an input sample is inferred.
  For the three silent slot-zero candidates compare the first two bytes
  at the text pointer with 03 00, and the active 0064 message ID with
  38, 47 or 41 before assuming a missing caption.
- No CALL 026e like the movie script's occurs in these four scripts.
  This does not rule out a movie. Compare any silent caption with the
  eight field slots at appearance, change and dismissal. If none match,
  record whether 0x137b93 called 0x3959b0 beforehand. That call proves
  initialization only. There is no proven separate caption or result-row
  pointer, index or visibility boundary. Do not announce them speculatively.

## November 27 battle Garment Grid

The Leblanc encounter in the November 26 notes separates two silent events. The tutorial asks the player to press S. Pressing S opens First Steps and shows the current job and node. The second event has a confirmed producer in the main-story executable.

- 0x35087c enters 0x1f4800. This is the battle Garment Grid despite the internal English name "Battle Result Plate Start". 0x1f48b6..0x1f48e1 store the acting character, equipped grid and original dressphere at 0x9f5d80, 0x9f5d78 and 0x9f5d84. The original dressphere is a 0x5xxx ID. Cancel restores it at 0x1f52a0.
- 0x1f4bb1..0x1f4c07 initializes the battle panel at 0x16c9ac0. Its signed node index is at +8 and its grid ID at +0xe. The grid title call returns to 0x1f5c18 from 0x1e4ca0. The reader accepts only this caller, the matching panel ID, active flag 0x9f6000 and interactive phase 1 at 0x9f6008. 0x1f4460 observes panel exit. The field-menu editor has a separate panel at 0x16c9a60.
- 0x21df60 gets the grid title from 0x9f818c. 0x1eb2a0 follows the indexed resource at 0x9f5c3c, its +0x24 relative offset and the resulting pointer. A bounded 32-byte row starts after the count. A nonzero signed type takes the refusal path around 0x1f57a4..0x1f58b2 during ordinary selection. 0x1eb9e0 reads the focused dressphere byte at 0x9f4fc0's pointee plus 32 times grid ID plus node. Zero means empty. 0x21deb5 uses the acting character and 0x948288 to select a dressphere name from 0x9f8188.
- On opening, speech gives the title, original dressphere and current node. Moving gives the focused node only. Node numbers start at one in speech. Nonzero node type gives "Locked". Special-change flags at 0x9f5ea9 and 0x9f5eab bypass this interpretation. Only the heading is supported there. Missing node data permits the heading and a later retry. The current job is sampled at entry. Only a changed job at the [battle commit](#main-story-battle-events-and-rewards) gives a separate confirmation.
- The localized tutorial loader at 0x34aab0 and the general battle text setter at 0x35da00 are candidate paths for the pre-S prompt. Neither proves when the Leblanc overlay becomes visible, which text belongs to it or when it closes. In a subsequent authorized gameplay run, distinguish tutorial appearance, its dismissal, S, node movement, cancel and ordinary command return by timestamp. If instrumenting in a separately authorized session, compare the caller, visible owner and bounded finalized text of each event before adding prompt speech. Check later random encounters after the first Gagazet chasm if available.

## November 27 Celsius Cabin auto walk

The supplied session notes give this replay case for main story. The target stays selected as Person n166, the Cabin Barkeep.

1. From the elevator, request the 29 south, 1 southwest route. At 18:01:33 speech reports "The destination or floor changed."
2. Walk for two seconds by hand and retry. At 18:02:42 it reports the same stop.
3. Start eight steps away. At 18:03:20 the route reports arrival at the counter end. A further one-northwest approach reports arrival and Enter starts the conversation.

The two raw logs span 15:32:15.609 through 15:39:45.578 and 18:47:36.743 through 18:54:33.318. Neither contains a stop from that interval. The speech line comes from one combined guard in `sampleWalkAxis`. It can indicate changed epoch, room or controlled actor, mismatched floor or collision data, or a target that no longer matches the route sample. Collision flags and target displacement both independently invalidate a route. The recorded words cannot distinguish them. The later arrival establishes that a shorter route worked. Counter orientation and the first two stops remain separate observations.

The game accepts Enter only when the player also faces the talk center. 0x320ef0 tests range and height, then 0x3211e7 calls 0x349a10 with the player worker's facing at geometry +0x34, the talk angle at +0x3c and the controller position +0x218/+0x220. 0x349730 returns atan2 of the Z and X differences, and 0x349ce0 wraps the difference into one turn. The player worker index is controller +0xa. Its geometry is +0x284 for kinds 5 and 6 and +0x558 otherwise. Auto walk keeps steering toward the talk center while a readable facing fails that test, and ends the route once it passes. A route requested inside the zone uses the captured Talk view for the bearing and facing response described above.

Each stop logs `FFX-2 auto walk stop:` with the first failed comparison: epoch, room, actor, floor, collision groups, actor flags, target worker, talk shape, target actor, target line or target position. The compared values are the room/actor, floor root 0xd6e5c4, triangles 0xd6e5b4, count 0xd6e5b8, vertices 0xd6e5bc, scale 0xd6e5c0, the 16 remaps at 0xd6e508 + 48 DWORDs and the actor's group-13 bit at +0x1a4. For the target compare worker and actor identity, model, position and talk center (XZ or vertical difference above 0.1), range, height and angle. Route age, manual input and loss of field control have different messages. Earlier logs carry no stop reason, so no tolerance changed.

The stop line additionally records `field`, `old`, `new`, `destination-worker`
(zero-based), `destination-id` (local script worker) and `floor-id=old->new`.
Floor ID is the controlled actor's signed word at +0x838, recorded when the
route was offered and when it stopped. Changing that ID alone does not stop
the walk. Availability fields use 1/0; XZ displacement fields compare zero
with the measured distance from the captured position. Other fields contain
the actual captured/current scalar values. Pointer values are decimal and
exact for this x86 build. The existing bounded logger copies these values on
the native owner and formats/writes on its worker; there is one line per stop.

## November 27 shared field pages and menu speech

The captured Creature Creator choice uses 07 31 before each row marker and 07 e8 at its end. The Jumping Tutorial uses 0a 43 and 0a 41 around emphasized text and 0b 36 for the action button. Codes 07 and 0a each consume one operand. The field reader speaks the surrounding text and resolves recognized button icons against the active X-2 HD configuration. Native glyph source 0x3a77cb, initialization 0x10ceb0, icon dispatch 0x10dab0, device selection 0x10dc54, key layout 0x10cdd4 and pad action indexing 0x10cbd1 establish that path. The active device DWORD is at 0x9c59ec, layout byte at 0x9c5570, and the input settings pointer at 0x16bbec0. Bounded keys and controller buttons use label tables 0x9c0600 and 0x9c00a0 through 0x5b40 and 0x5b60. The worker receives owned label bytes. Unknown artwork or a missing binding cannot provide a button name. Menu help uses the same tokens: the Trigger Happy help in command.bin at 0x134ee is `3a 0b 33 3a` "repeatedly", where 0b 33 is action 10. The list reader copies those labels with the help bytes.

The result and question signatures at 0x12b290 and 0x12b2f0 contain a push opcode at +3 and its relocated address at +4. A populated file numbered zero is Autosave. New Save has its own source. In English the top menu texture at draw 0x3760d9 shows Creature and Party Members for IDs 7 and 8. Records 0x104f and 0x1050 use different wording. The help remains the game's current line.

## November 27 remaining menu gaps

These are captured replay cases and investigation estimates for the main-story build. Each estimate includes offline binding, fixtures and focused verification. Progression and gameplay confirmation add separate time.

1. **Top menu first focus.** On V, Items is silent. Down speaks White Magic. Returning from Config is silent again. 0x375900 builds the active IDs at 0x12befe0 with count 0x12bf040 and cursor 0x12bef0c. The 0x373170 reader requires an eligible prior phase and a changed cursor. Bind the first visible input-ready state, including resume, and check one announcement per visit. Estimate 0.5 to 1 engineering day.
2. **Items Use/Sort/Key bar.** The labels are silent when the displayed help changes between "Use an item." and "Sort items." Inventory focus already works. 0x37e100 reads mode +0x46. 0x37eb30 handles row help and has separate odd-mode cases. These are downstream leads. Trace the bar's own selected action, label and help on entry, move and return. Estimate 1 to 2 days.
3. **Character select.** White Magic and Abilities omit Yuna, Rikku, Paine and unavailable Brother on open and movement. 0x12bf266 identifies the chosen Abilities character. Windows 0x12bf268 and 0x12bf26c read subsequent panes. White Magic constructor 0x37caf1 opens mode 4 at 0x12bf514. Identify the parent selector, focus and disabled-row policy for both callers. Estimate 1 to 2 days.
4. **Garment Grids list and rearrange question.** First Steps with "Grid with six nodes." is silent, followed by the unspoken Yes/No question naming Yuna, Rikku and Paine. 0x37b586 calls 0x1f2b50, and 0x37b59c updates via 0x1f28e0. 0x1f30d0 handles a later dressphere/action list. Trace the grid-list title/help draw and the assembled question plus current choice, including cancel. Estimate 2 to 3 days.
5. **Celsius elevator.** The experimental field reader observes the room script's sprite-show handler. See [Celsius elevator bindings](#celsius-elevator-bindings).
6. **Shop bars.** The initial Buy/Sell/Done bar and Sell items/accessories sub-bar are silent. Buy rows and amounts already speak. Shop module slot 9 is selected by 0x365280. Calls at 0x383d76, 0x383d89 and 0x383d93 fetch 0x10d9..0x10db. Sell categories have call sites at 0x382d87 and 0x382d91. Existing list callbacks at 0x383070 and 0x384270 run after these choices. Bind both bar cursors and the displayed help. Estimate 1 to 2 days.
7. **Battle results.** After Leblanc the observed EXP/gil/items page, Level up and Exit were silent. The `Resultpage.dds.phyre` name at 0x84cd60 is referenced from the texture descriptor at 0x964688. This identifies an asset. Trace the battle-end transition through the award reveal, level-up and exit input phases. The battle grid entry at 0x1f4800 is unrelated to the award screen. Estimate 3 to 5 days.
8. **Title rows.** The experimental [title reader](#title-menu-reader) observes the confirmed magic DLL cursor. Initial focus, movement, title restart and restored Load focus have offline fixtures. The optional third selectable sprite stays silent and logs once because its label is unresolved.

### Shared command bar

Items 2 and 6 use one horizontal bar object. These offsets come from static code only.

- Constructor 0x38b430 takes the confirm callback, a label pointer array, a help pointer array, the count and the width. It stores the callback at +0x1c and the count as a word at +0x30. Entry i starts at +0x5c+12*i: label pointer, help pointer, then drawn X. 0x392ca0 measures each label.
- Input callback 0x38ab20 keeps the state at +0x28 and the signed cursor word at +0x4c. Left and right at 0x38ac43 and 0x38ac7e step the cursor and wrap it against +0x30. Each move pushes the help pointer at +0x60+12*cursor to 0x365a50, which stores `HelpText` 0x12bd97c and then tail-calls 0x35fcd0 with 0x1a. Confirm calls +0x1c with the bar, the cursor and byte +0x48.
- Users: the Items Use/Sort/Key bar from 0x37c039..0x37c091 (help IDs 0x1055..0x1057, wrapper 0x38b2a0, callback 0x37fe80), a second two-entry bar at 0x37c4e3, the shop Buy/Sell/Done bar from 0x383d40 (IDs 0x10d9..0x10db), and the Sell sub-bar from 0x382d87 (IDs 0x10de/0x10df, wrapper 0x38b390).
- The list reader hooks 0x38ab20 and speaks "label. help" when the bar enters state 5 or its cursor changes in state 5. It reads the bar from the callback argument, so no global bar pointer is needed. 0x38b2a0 stores the Items bar at VA 0x1cce804, 0x38b2f0 stores its bar at VA 0x1cce800, and 0x38ad20 sets state 6 on the Items bar so the list keeps focus on open. The 0x37bbc6 caller of 0x38b2f0 belongs to an unidentified menu.

## Silent-menu focus bindings

These bindings extend the existing menu/list readers and remain unverified for
audible gameplay. All addresses below are RVAs unless explicitly marked VA.

- Top menu input 0x373170 reaches phase 5 at 0x3731d8. First observation,
  entry, return and resume capture the focused row even without a cursor move.
  Leaving the input phase clears the visit. Rejected captures can retry on
  the next active tick. The native callback never waits for a receipt.
- White Magic uses the top menu. With 0x392ee0 returning zero, 0x375a1e
  sets the member-selection flag for ID 1. At 0x37323d confirm enters phase
  6. Code at 0x37324a sets the cursor flag (0x12beef0), chooses the first
  occupied slot and enters phase 7. Up/Down at 0x3733f0 and 0x373430 wrap
  the dword at 0x12bef10 over three slots, skipping 0xff via 0x362ca0.
  Rendering checks the flag and cursor at 0x374db3. The name comes from
  0x373c81 calling 0x362cd0 (byte array 0x12bdb54, populated at 0x3633e3)
  and 0x373d54 calling 0x20c470. The list experiment copies the displayed
  slot's name only, rejecting empty 0xff, hidden 0xfe and all other IDs
  outside 0..0x16 (0x210470). No roster order or spell eligibility is inferred.
- Items and shop bars share 0x38ab20. The shop constructor calls 0x38a6a0
  at 0x383dd6 for three entries or 0x383e13 for two (Buy and Done).
  Both it and the Items wrapper publish the primary bar at 0x18ce804.
  Sell calls 0x38b390 at 0x382dc7 and publishes the secondary at 0x18ce800.
  The two bars keep separate focus histories. Positive +0x48 hands control
  to a child (0x38ac99, 0x38af5f, 0x38b18a). 0x38b5b0 and 0x38b5d0 clear
  it on return. 0x38aae0 and 0x38ab00 mark +0x41 and detach retiring bars.
  Labels and help always come from the native entry, including two-entry shops.
- Abilities character selection: 0x3768c9 constructs selector mode 2 through
  0x388190, installing input 0x385f50. The window pointer is 0x12d5e48;
  phase +0x28 is 6 while interactive, +0x90 is the visible flag, +0x48 is
  the focused selector column, and +0x60 holds its roster index. Mode 2 uses
  one column and row type zero. Getter 0x362c70 follows the roster pointer
  array at 0x12bdac0, bounded by count 0x12bdaf8, then reads the character
  byte. Rendering 0x3869db..0x386a0e uses that ID and name getter 0x20c470.
  The reader copies that name with the existing character-name helper. It
  excludes other selector modes, hidden states and invalid roster indices.
  The mode 2 confirm branch at 0x38647b and 0x3864b4 accepts character
  IDs below 3. Higher valid IDs reach the refusal at 0x3864c4, so their
  names take the same unavailable suffix as FFX field items.
- Abilities dressphere chooser: initializer 0x75a8a0 installs callback
  0x75c630 at VA 0x1ac9b80 +0x3c. It reads the sorted dressphere ID through
  0x1ea7a0 and refreshes help through 0x1e59b0. This is separate from the
  already hooked wide ability panes named Dresspheres/Abilities in source.
- Garment Grids chooser: initializer 0x1f2b50 installs callback 0x1f1c10 at
  VA 0x1ac9ac0 +0x3c. Getter 0x1eb2d0 indexes bytes at 0x9f4fd8;
  population 0x1eb2e0 visits at most 64 grid IDs. Name/help use KernelGridText;
  0x1e5a60 selects help field +4. The existing PanelUpdate hook captures
  activation, cursor changes and return for both choosers, qualifying each
  reused panel by callback identity. 0x7509e0 is an identity wrapper.
- Both panel readers require active +4 == 0, activated +5 != 0, and a cursor
  inside the native count. They copy one bounded name/help/charset snapshot;
  decoding and speech stay on the existing preparation worker. No new timer,
  native scan, wait, allocation, lock, I/O or native getter call was introduced.

The title binding is now in the magic DLL; see [the title reader](#title-menu-reader).
The old texture descriptor 0x964650 and Load selector 0x12acb0 are not cursor data. The supplied Load log
reaches PRISM with accepted=1, mode=2 and zero queue delay for both rows; this
does not prove audible output or identify a backend failure. No speculative
speech-path change was made. Closing a menu onto a field without new displayed
text adds no narration. Returning to the top menu reads its restored focus.

### Title menu reader

The dword cursor is at `magic_0353.dll+0xc504`:
0 is New Game and 1 is Load Game. Load then Backspace retained 1. The DLL copied
from `magicFiles/FFX-2/magic_0353.dll` has 1,515,008 file bytes, image size
`0xb81000`, and SHA-256
`d6e0566b07f80290a627a5c1706662150a23d3f4b41e944795931976bc21948c`.
`FFX2_EXPERIMENTAL_TITLE` defaults to `FFX2_SUPPORT`. Both X-2 builds
enable title focus. The FFX-only build installs no title hook or domain.

- `FFX-2.exe+0x2214e0` dispatches the active magic overlay. Its phase at
  `+0xa11f5c` must be 5 or 6; argument 1 calls table `+0xa11f58`, slot `+0x10`.
  The indirect call returns at `+0x22153f`, matching the live stack.
  `ffx2_title_reader.cpp` observes entry/return through the existing hook owner.
  It adds no timer, polling thread, late hook installation or game mutation.
- The title export returns table `magic+0xc248`; slot `+0x10` is `magic+0x6800`.
  That callback calls `+0x7c90` at `+0x6c80` when its native phase is 2.
  `loadedImageBase` resolves the callback table's owner on a table change,
  reusing the existing magic-reader helper without a Windows loader lock.
- Bootstrap checks the executable entry, relocated phase operand and indirect
  call signature before installing its hook. The DLL is qualified before any
  title capture: x86 PE, image size, table/callback relation, both relocated
  cursor-store operands at `+0x8473` and `+0x84f9`, following calls and the
  `+0x6c7b` route. Writer/route checks continue on dispatch to reject changed
  memory. A mismatch stays silent and captures one diagnostic for worker logging.
  This is signature qualification, not a runtime whole-file hash comparison.
- Interactive capture requires `+0x170640 == 1` (row phase), `+0x170608 == 1`
  (rows have been drawn) and `+0xc664 == -1` (no fade). When
  `+0x170634 != 0`, capture also requires `+0x970690 == 0` and completed
  transition stage `+0x17062c == 2`. Native `+0x7fa7` skips the busy check
  at `+0x7fad` when `+0x170634 == 0`; ordinary input starts at `+0x8401`.
  Main-story and native dispatch identity must still match after the call.
- `+0xc514` contains 0x18-byte row animation records. `+0x7ab0` selects sprite
  resources using the array at `+0xc56c`; it does not fetch encoded row strings.
  The normal layout has two rows. `+0x1705f0 == 1` enables four records, but
  drawing and input explicitly skip index 2. Index 3 is therefore the third
  selectable option. Its `+0xc584/+0xc588` resource IDs are `0x4c/0x4d`.
  Interface slot `+0xb20` maps to executable `+0x27c6a0`; category 4 indexes
  the resource array, not encoded text. No name is proven for row 3. It stays
  silent and captures one diagnostic. Rows 0/1 use fixed English `New Game`
  and `Load Game`; no localized text source is claimed.
- Native capture copies a 12-byte cursor/count/ticket packet into the existing
  speech domain queue. Preparation rejects stale generations, superseded tickets
  and malformed packets. Its lock-free completion receipt settles every attempted
  emission, including emitOwned refusal when speech is off or a modal menu is
  open. Native capture rearms unacknowledged old generations without waiting;
  capture queue rejection also retries. Superseded tickets cannot settle newer
  focus. A process-lifetime mod atomic ticket accompanies owned speech through
  queue and final backend validation, rejecting same-generation supersession.
  This cannot retract speech already handed to the backend. A settled receipt
  is not proof of audible backend output.
- A zero row phase `+0x170640` marks title initialization; `+0x826a` sets it
  to 1. Observing zero before or after dispatch resets focus history, including
  DLL reload at the same base. A null or different dispatch table also resets it.
  Pending packets from the old visit are invalidated.
- Confirming Load selects cursor+1 at DLL `+0x859b` and starts a 14-frame
  fade at `+0x85ee`. Its `+0x7a90` callback calls interface `+0x360`, mapped
  to executable `+0x216810`. The overlay handle's high byte `0x80` selects
  `+0x2168a8`, requesting dispatch phase 7. Teardown `+0x2215f0` clears the
  table at `+0x221697`. Load cancellation can therefore return through DLL
  initialization, even at the same base; cursor equality alone cannot identify
  the visit. The SWF close helper `+0x11f050` merely clears its own UI flag.
- Losing interactivity invalidates pending output and ends the focus visit.
  The first valid row on return speaks once even when Load remains selected.
  No native pointer goes to preparation.

Synthetic fixtures cover entry, idle, Up/Down, Load return, pressure, stale
packets, rapid changes, noninteractive phases, Last Mission exclusion, optional
rows, malformed state, changed signatures and one-shot identity diagnostics.
They do not prove actual audio, transition timing or the optional sprite's name.
The [single gameplay procedure](ffx2-ingame-checklist.md#title-and-load-evidence-gate)
covers audible output, timing, title restart and Load cancellation.

### Title focus static boundary

Historical investigation, superseded by the title-menu binding above.

The pinned executable's SHA-256 remains
`6ea7f142f129a43bdaea7eaabda4477a9057e60d12fdae367530c63e9a14cd69`.
The earlier investigation recorded the following static observations; these
path-table leads did not become `Ffx2Only` bindings. All addresses
are RVAs; add the actual module base when observing a later authorized session.

- `0x964650` is entry 10 of the shared path-pointer table at `0x964628`.
  Its preferred-base pointer is VA `0xc4c938`, the `menu_title.dds.phyre` path.
  It is not a title object or selection field.
- For example, renderer `0x39d300` reads the texture index from its first
  stack argument. At `0x39d373` it multiplies that index by `0x400`. The path
  cache begins at `0x12efb00`; byte `0x12efeff + index*0x400` gates its initial
  preparation. At `0x39d396` it reads the table entry and calls path preparer
  `0x3a0950`. Similar indexed reads exist in `0x39cb10`, `0x39d520`,
  `0x39d7a0`, `0x39e050`, `0x39e330` and `0x3a0570`. These shared render/path
  routines do not establish a title input callback, visible row or selected row.
- The Load route `0x88540 -> 0x11e8f0 -> 0x11d850 -> 0x12acb0` reaches
  the known SWF selector. Callback `0x11e8f0` checks its object's `+4` field
  and forwards `+0x34c` and `+0x350`. No title cursor meaning is established
  for those fields. The selector branches on the existing Last Mission flag
  and language result; it does not supply the title's row-label mapping.

At that earlier checkpoint, initial focus, input-driven movement, visible labels
and restored focus after Load were unproven. That static investigation stopped
without a title hook, profile entries or a fixture containing guessed rows.
This is a limit of the collected evidence, not proof that static recovery is
impossible. Existing menu/list owners and their worker-only speech remain intact.

The single [nonvisual checklist](ffx2-ingame-checklist.md#title-and-load-evidence-gate)
records verification of the implemented reader.

## Offline gap bindings and retest

Shinra's bound `n063` Talk entry 2 at PC `0x6699` in `hiku2900.ebp` is
`D8 5E 00 AE 01 00 AE 0D 00 AE 06 00 36 25 3C`.
The zero-argument call precedes the literal priority 1, local 13, entry 6
subroutine call: opcode `0x36` is at byte 12, not byte 9.
That helper starts at PC `0x96cc`, opens message 4 and supplies speaker token
`19 62 03`. Its direct message/open pair takes precedence over its nested call.
The open call ends at helper offset `0x4c`, so the fixture needs `0x4d` bytes,
not `0x4a`. Entry and helper bytes were checked against the archive.
Heading capture scans the direct message/open pair first, then literal `0x36`
calls at instruction boundaries before the first return. It follows at most
four levels within the same chunk, copying at most 512 bytes per entry, with
16 delegated entry visits per target to bound sibling traversal too. It rejects
revisited local/entry pairs, invalid locals, entry indexes, PCs and pool indexes.
The helper's header supplies its literal pool; the original actor retains its
identity. No delegated shop inference or arbitrary control-flow traversal occurs.
Fixtures retain the real script prefixes with synthetic message text and cover
direct precedence, later helper calls, pooled headings, loops and depth bounds.
An offline survey of 23,046 type-1 entry-2 records found 1,104 message selectors
with the prefix-only rule and 1,141 with bounded body traversal: 37 additions,
no changed or lost selectors, including Bridge worker 6 message 4. This measures
script selection, not decoded speaker text or live name capture.
Barkeep's direct heading `19 7f 03` is already supported and was observed spoken.

The bound Bridge save sphere is model key `f001`; its Talk override selects
entry 6, message 206. The message begins `09 30 03`, then the game's title
"Save Sphere Tutorial". Its control-only heading cannot name the object.
The exact observed model key now supplies name and category `Save Sphere`, as
FFX's independently verified models do in `navigation_labels.cpp`. FFX numeric
model IDs are not assumed valid in X-2. No worker-number identity or tutorial-body
name parsing is used. Other props retain existing authored-heading/fallback rules
except for the [verified chest scripts](#celsius-and-upper-tier-bindings).
The corridor sphere still needs a model-key check if its category remains empty.

The rearrange question is **not** a field-page question. In the pinned executable
(SHA-256 `6ea7f142f129a43bdaea7eaabda4477a9057e60d12fdae367530c63e9a14cd69`),
RVA `0x1f3420` marks the three party users of the selected grid at `0x9f5fb4`.
If any use it, `0x1f348e` opens panel RVA `0x16c9c40`. Initialization at
`0x1f2f63..0x1f2f85` installs draw callback `0x1f1eb0` at panel +0x30 and
confirmation callback `0x1f3800` at +0x34. The latter tests the signed word
cursor at +8: zero accepts, nonzero declines. The draw sets character-name
substitutions through `0x396200`/`0x396230`, then gets text record
`0x108a + numberOfUsers` from space 1 at `0x1f1fe0..0x1f1feb`. Its final text
draw calls `0x3a3910` at `0x1f20a4`, with return RVA `0x1f20a9`.
Yes/No constructor text comes from space 1 records `0x1092`/`0x1093`.
Observed question-panel +4/+5 values are 0/1 while open; +8 is 0 Yes or 1 No.
Backspace moves to No without closing. The list experiment copies the question
and focused label during panel update. Getter RVA `0x362ca0` checks the slot
against the count at `0x12bdb48`, then reads the character ID from byte zero
of the record in the pointer array at `0x12bdb10`. For each flagged slot the
reader captures that localized name in slot order. The preparation worker
expands value tokens 0 through 2 with the field reader's bounded token copier.
Panel `0x16c9ca0` uses draw callback `0x1f2150` and record `0x108e` for the
disconnected-layout warning. Both panels use the same two choice records.
Closing phase +6 == 5 retires the visit and its pending speech. Removal
at `0x1edc4c` sets +6 to 6 and can leave +4/+5 and the cursor unchanged.
Both phases exclude the question, chooser, node and equipment readers.
The prompt lasts for the visit. A cursor move retires only the preceding
choice. An unknown cursor keeps the grid covered and produces a diagnostic
without a spoken guess. Missing party names defer the question until ready.

Grid readers already exist in `ffx2_list_reader.cpp`: `nodeBefore`/`nodeAfter`
wrap `PanelUpdate` RVA `0x1f0870` for panel `0x16c9a60`; `panelAfter` handles
`GridListSelect` `0x1f30d0` on panel `0x16c9b80`. Node capture requires +4 == 0,
+5 != 0, panel kind +0x18 == 2 and a 32-node bound. Node cursor is signed +8;
grid ID is +0xe; values come from `[0x9f4fc0] + grid*32 + node`. Zero is empty.
The list/action cursor is +8 in its own panel. Existing synthetic fixtures
cover activation, node moves, empty/locked nodes and dressphere/action rows.
Observed node moves match the grid bytes and remain silent while idle; cancel
retires the panel speech. Edit request 3 at `0x9f5fb0` sets `HelpText`
at `0x12bd97c`. This is a pointer. The dispatcher promotes the panel at
`0x1f2997`, sets mode 4 at `0x1f29a4` and then calls the panel loop.
In mode 4 the reader checks confirm callback `0x1f34f0` at +0x34 and
reads the panel word at +0x1a. Zero selects space 1 help record `0x1095`
for placing and one selects `0x1096` for switching (`0x1f33aa`, `0x1f32c1`).
Button labels come from the active bindings.
If a binding is unavailable, the node can still speak. The reader retries
the help on subsequent updates. Leaving edit mode or changing the action
retires queued instructions for the previous selection.
FFX command-bar `planEncoded`/`OwnedTextMode::First` trims whitespace, preserving
decorative dashes. X-2 `menuLine` matches that behavior; action dashes remain.

Both games retain the category across grave-key rescans and room changes.

Moving NPC routes follow FFX's `nav_cues.cpp::updateNavTarget` pattern: retain
destination identity, copy current position and replan on the preparation worker.
X-2 accepts horizontal drift of at most two navigation steps (22.26 units) from
the current plan for c/n actors; other objects/lines retain the 0.1-unit guard.
Vertical displacement above 0.1 still stops assistance, including c/n talk actors.
This can reject an NPC walking on a slope; retained evidence does not establish
that actor/talk-center Y changes represent same-floor walking. A broader Y
tolerance needs paired actor/talk-center/floor observations before adoption.
Actor/model/worker/callback, room and collision-allocation/flag guards remain.
Two steps is a conservative mod policy, not a measured native tolerance.
Each update copies one owned target/pose packet and reuses the worker's owned
floor snapshot. Native steering may follow the existing validated route while
refresh is pending. Arrival requires freshly validated native range/height and
current facing on the final leg. Inside that range, steering homes toward the live
talk center until either the strict inner margin (`distance < talkRange - 11.13`)
passes or one of FFX's homing bounds is reached: 11.13 units from the homing
origin, 1500 ms elapsed, or 300 ms without more than 0.1-unit player movement.
A 40-unit range aims for less than 28.87 units (about 2.6 steps), but a blocked
inner margin can still arrive in native range and facing. Ranges at or below
11.13 units, including five-unit ranges, use the same bounded fallback; they do
not require an impossible negative inner margin. The shared arrival owner measures each continuous homing episode from its
own origin. Leaving the live zone ends the episode. Re-entry starts fresh
displacement, elapsed and stillness bounds. A new request or adopted route
requires the player to be within two units of the selected static endpoint
before homing. Moving targets and pending updates use the live zone.
Once admitted, the walker can follow the center beyond the endpoint tolerance.

At the inner margin or a homing bound, the walker releases assisted input for
300 ms and samples range, height and facing through the final tick. Losing
range or facing interrupts settlement. An in-zone refresh that still qualifies
preserves both the homing and settlement clocks. A collision-held player can
therefore arrive while facing the target. Facing away keeps steering active.
An outstanding replan can finish during settlement. The 250-ms update deadline
still applies before the walker can steer again.

The shared progress owner initializes the 1500-ms movement deadline on the
request and credits gains only after more than 0.1 units of player movement.
Target drift, homing re-entry and adoption alone cannot renew it. Adopted
routes skip already reached nonfinal points without delaying steering. The
shared octant hysteresis feeds X-2's existing analog axes. X-2 retains its
native facing reader, including its fallback when facing is unreadable.
Updates must arrive within 250 ms and two units of their captured player position.
Both bounds apply: at 18 units/second the displacement bound allows about 111 ms,
not a guaranteed 250 ms. The two-unit bound prevents adopting a route whose
captured start the player has already passed. Failed capture followed by a return
within 0.1 clears the update deadline when no update remains pending.
Cancellation retires pending offers; older same-request serials cannot replace
newer offers. No native wait, mesh decode, route computation or allocation is
added. Actual input/audio responsiveness and Cabin collision geometry still
require gameplay; synthetic timings cannot establish a gameplay budget.

Live retest, in priority order (use `send-game-keys.ps1`):

1. Bridge: grave, then ] through every destination. Record spoken names and
   worker/model IDs for Shinra and the save sphere. Cabin: repeat for Barkeep.
   Expect Shinra, Save Sphere and Barkeep; Shift+] three times from All selects
   Save Sphere. Check Bridge and corridor. If still generic, capture only each
   active Talk entry's first 512 bytes and its bounded local handoffs,
   worker header +4/+0x18/+0x20, referenced pool words, selected message ID,
   primary bank `[controller +0x34]`, encoded heading and its dictionary entry.
   Controller is RVA `0xd924d8`; header/record come from the selected target.
   Barkeep's previously documented first message is 104, token 19/7f uses
   dictionary bank `[ [base+0x12d6200] +0x18 ]`, index 79. Do not substitute
   that heading for other workers. Confirm room changes remove stale names.
2. Cabin: enable Auto walk, select Barkeep, press backslash from the elevator.
   Expect ordinary wandering to refresh the route without the old 0.8-unit stop.
   Repeat after a short manual approach, then cancel during motion. Expect no
   steering after cancel and no late worker restart. On any early stop retain
   its diagnostic and elapsed request time; a destination/floor change must
   still stop. "Destination update unavailable" means no usable refresh within
   250 ms, or within the stricter two-unit displacement bound. Test sustained
   wandering near a corner and arrival while Barkeep is still moving inside talk
   range. Failure: repeated wandering stops, walking toward an obsolete endpoint,
   movement after cancellation, or repeated blocked stops despite player progress.
3. Approach Barkeep from beyond talk range using backslash. Expect continued
   movement at the outer edge, then Arrived inside the one-step margin, or at
   a homing bound while still in range, while facing him. Press Enter promptly after Arrived; repeat while he wanders.
   Separately check the existing within-reach response, which is unchanged.
   Record whether talk opens and the player/talk-center positions,
   native range/height/angle and facing. Spoken steps measure model distance
   divided by 11.13, not interaction-center distance. X-2 leg arrival uses
   <=2 units for route waypoints; talk arrival uses the refreshed native
   range/height and readable facing on the final leg, after the inner margin
   (`talkRange - 11.13`) or an FFX homing bound described above. Static homing starts within <=2 units of the route endpoint, then
   continues inward; moving targets and pending replans use the live zone.
   Range is worker +0x558+0x40 plus controller +0x1f0. Negative talk height
   means 3D distance. FFX also uses a 2-unit legacy close threshold, but its
   ordinary interaction path also checks its modeled zone and minimum drain frames.
   X-2 releases steering for 300 ms and rechecks the live talk target before Arrived.
   Bridge: select seated Brother from the elevator and press backslash to walk
   onto the pilot pad. A temporary missing pose in the same room and epoch
   should leave native input untouched without a stop message. Expect walking to resume
   when the same actor returns within 600 ms of the last valid field tick.
   At the pilot pad expect one "Arrived." and one enabled chime even if
   the script still holds control at expiry. Outside the pad expect "Auto walk stopped: player control disabled"
   unless the Bridge elevator recovery above applies.
   The movement, pad and input callbacks use this deadline. Manual input,
   room or actor changes and battle or focus loss still stop assistance.
   The stop log's `pose-test` names the failed check (controller, null or
   inactive actor, position, yaw, room or field control transition). Record
   the pilot pad arrival or decline, any stop log and the next P distance.
4. Press V, open Garment Grids, select First Steps (or another equipped grid)
   and press Enter. Expect the question to name each user, followed by Yes.
   Press Down, Up, then Backspace. Expect No, Yes, No. Press Enter on No.
   Expect the restored grid with help once, without another question or No.
   With a disposable layout, finish editing
   disconnected dresspheres to hear the second question and its focused choice.
5. Reopen the grid, choose Yes, select Rearrange and enter the node editor.
   Expect the current node and the bound buttons for Switch dresspheres,
   Remove dressphere and Done. In placement mode expect Place dressphere.
   Pause and move between nodes. Only node changes should speak while the
   same instructions remain visible. Cancel without saving.

Executable addresses in this section are RVAs; add the actual FFX-2 module base.
ATEL PCs are relative to the script chunk's code section, not the module base.

### Celsius and Upper Tier bindings

These are offline readings of `FFX2_Data.vbf`. PCs are relative to the ATEL
code in `ffx_ps2/ffx2/master/jppc/event/obj/<group>/<script>/<script>.ebp`.
English message offsets are relative to the corresponding
`new_uspc/event/obj_ps3/<group>/<script>/<script>.bin`.

Only active type 1 actors with Talk entry 2 and matching script, local and
model qualify for the following chest labels. The preparation worker uses
the FFX name and category “Treasure Chest”. It never speaks the reward or
adds a missing actor. The numbers in “Object N” were runtime slots.

- `hi/hiku3100` (Engine Room, 49680 code bytes, 65 locals, code at
  `0x1ca8`). Locals 15 through 18 bind model `0x5006` (`f006`) at init PCs
  `0x2b84`, `0x2df4`, `0x3064`, `0x32d4`. Talk PCs `0x2cc8`, `0x2f38`,
  `0x31a8`, `0x3418` play the opening motion and call `0x015b` with
  chapter-dependent IDs 187–191, 192–196, 197–201 and 202–206.
- `mt/mtgz1200` (Floating Ruins, 96297 code bytes, 107 locals, code at
  `0x3a98`). Locals 18 through 23 bind `0x5002` (`f002`) at init PCs
  `0x7478`, `0x7782`, `0x7ad8`, `0x7de2`, `0x813a`, `0x8444`. Talk PCs
  `0x769f`, `0x79a9`, `0x7cff`, `0x8057`, `0x8361`, `0x866b` use the
  same motion and call with IDs 153 through 158. Area 220 names Upper Tier.
- `jppc/battle/kernel/takara.ath` identifies the two groups as Hiku
  treasures 01–04 (five variants each) and Mtgz treasures 01–06.
  `takara.bin` records start at `0x20` with stride four. No reward lookup
  runs in the mod. Actual live key strings and Talk overrides need checking.

In Celsius scripts the formatting pair `09 30` can precede the complete
speaker token `19 xx 03`. Examples in `hiku2901` are Buddy message 133
at `0x203d` and Shinra 146 at `0x238e`. Cabin message 110 at `0x166b`
names Barkeep. Capture accepts that prefix only for a person and requires
the separator immediately after the token. Empty headings, including
`hiku2903` and `hiku3400` locals 10 and 11, supply no individual names.

In `hiku3000` and `hiku3500`, local 8 binds `0x2095` (`n149`) at init
PC `0x3a3d`. Talk entry 2 at `0x3ab3` opens debt panel 122 before
messages 123 and 124 identify O’aka (`19 31 03`). Local 6 binds `0x20a6`
(`n166`) at `0x1f00`. Entry 21 at `0x2eba` opens joint heading 113,
“Barkeep & Darling”. These two exact bindings supply fallback actor names
on preparation. They never override a party name or an existing speaker.
English `new_uspc/menu/macrodic.dcp` bank +0x18 holds O’aka at `0x38f`,
Buddy at `0x4f1`, Shinra at `0x4f7` and Barkeep at `0x5b8`.

Shinra and Barkeep use ordinary field choices. In `hiku2900` call
`0x013b` at PCs `0x998c` and `0x99da` selects messages 6 and 7. The
Cabin uses the same call at `0x23ee`, `0x2f7c` and `0x2f97` for
messages 106, 114 and 106. Rest is row 1 in both menus. The response
uses message 108 or 116. The field reader follows the displayed cursor
and page. It does not infer that resting completed. Live callback timing,
chapter-dependent visits and the screens opened by a choice are separate
checks. FFX and experimental X-2 both format target rows and P distance
through `nav::Browser::rowLine`.

### Celsius elevator bindings

The field-text experiment observes ATEL call 0x800f at handler RVA 0x3350a0. The dispatcher passes its worker as argument 1 and the operand stack as argument 3 (RVAs 0x31f196 and 0x332812). The native integer pop at 0x3288e0 reads the last value and its tag. The reader copies it before the pop. Worker kind, chunk, exact name, length, worker count, local and header-table entry qualify the caller. The twelve accepted script identities live in `src/native/ffx2_celsius_lift.inc`.

In each of the ten menu workers, open entry 2 shows background sprite 0. Entry 4 first shows Deck (0x0b). Entry 5 first shows the first available non-Deck destination. Marker identities are Deck 0x0b, Bridge 0x0e, Cabin 0x0d and Engine Room 0x0c. The current floor's marker selects Cancel. In hiku2900, four-row entry 0x130d6 starts with 0x0b and three-row entry 0x1337e starts with 0x0d. Subsequent cursor stores confirm their logical row numbers. The reader uses this sequence on open and move, without polling story progress or reading the cursor for speech.

The worker decodes the focused macrodic area name (210 through 213) captured by the same language-selected reader as room arrival. The mod supplies Cancel. Menu indexing uses the FFX setting, off by default. The navigation experiment uses the existing enabled type-5 player-line scan and lists the exact elevator local under Exit in all twelve scripts. Deck scripts have a direct transition.

The room-ID mapping, the private cursor address and the three-row destination order outside Bridge still require gameplay confirmation. Only the destination order affects speech. A single opening log records the worker identity, room, area, marker, row count and cursor address/value before the script stores its new cursor. [Nonvisual elevator checks](ffx2-ingame-checklist.md#celsius-elevator)

## Celsius Mission Select

P2.6, December 15. Main story, experimental lists only. All executable addresses
below are RVAs in the pinned Steam FFX-2 image. Script offsets are relative to
the start of the ATEL code. Proven here means static evidence or an offline
replay. No live observations.

### Installed evidence

**Proven.** In `data/FFX2_Data.vbf`, under `ffx_ps2/ffx2/master/`, the event is
`jppc/event/obj/mi/missionsel/missionsel.ebp`. The corresponding English text is
`new_uspc/event/obj_ps3/mi/missionsel/missionsel.bin` (267 pages). The executable
selects `hiku21` at 0x3a03f1. The English images are in
`ffx-2_data/gamedata/ps3data/map_2d_ui_us/2d/hiku/hiku21/tex/d3d11/`.
The row and popup labels are images. Reading only the field text misses them.

- Worker 22 shows layer 4 and applies the chapter at 0x108b. The reader
  announces "Mission Select Menu. Chapter N. Completed N %." once here. The
  CHAPTER and COMPLETED panel values follow save header builder 0x769370:
  story word save+0xbec (below 2000 is chapter 1, otherwise /1000), and
  percent = (dword save+0x138 minus the set bits in the 0x4000-byte field at
  save+0x21ec) * 100 / 500, clamped to 100 (100 when +0x138 <= 0). Save base
  0xdf8510 (getter 0x60c810). Frida matched the screen: story 1200, 525, 496
  bits, 5 %. Worker 29 then shows layer 50, LOCATION, whose variant is the
  destination row; the reader says "Location: <row name>." Live: Mt. Gagazet
  and Besaid Island matched the screen. At 0xe23 + 36*i the worker
  assigns variant i to layer 11+i. The 15 English DDS rows
  `0_{11+i}_152_16_{i}.dds.phyre` give the order in the
  [checklist](ffx2-ingame-checklist.md#celsius-mission-select).
- Worker 30 initializes v75 to 0, maximum 14, at 0x25c79. Down at 0x26690
  and Up at 0x270b8 wrap. Layer 26 follows Y = 114 + 17*i. Layer 10 gets
  v75 immediately before 0x25ccc, 0x26712 and 0x2713a. Confirm at 0x27d16
  copies v75 to v71 for worker 23. The fixed Mt. Gagazet path at 0x27d1e
  draws row 13. Worker 31 can draw a preview without accepting list input.
- Worker 27 animates new hotspot strips 30+i. For example, 0x2238b..0x223e1
  slides layer 43 to (0,335) and stores 13 in v86. The following animation
  shows layer 51, "Hotspot!". Only the final show at X=0 and the row's Y
  qualifies for the separate announcement. Worker 22 can restore existing
  strips (e.g. 0x93f6). A row reads the visible strip even without animation.
  No further independent "new mission" flag was established.
- Worker 26 displays the layer 45 meter, variants 0..4 for one through five
  stars (e.g. 0x1da13..0x1da73). Worker 28 draws the focused choice on layer
  29. Variants 0/1 are Go!/Cancel, 2/3 Mission/Cancel, 5/6/7 Mission 1,
  Mission 2 and Cancel. Worker 23 alone sets variant 4, Go! without Cancel
  (0xa239). These variants come from `0_29_160_64_*.dds.phyre`.
- Field text retains page 162 (hotspot analysis), 177 (select), 163 (data),
  mission details such as 97, 161 (choose again), 164/165 (faction choice)
  and 265/266 (return to bridge and Yes/No). Worker 30 issues 0x13b at
  0x27ba3. No restores page 177 at 0x27cdf without redrawing the cursor.
  The list reader uses that event to repeat the still-visible row.

### Native reads and live checks

**Proven.** The dispatcher at 0x3327b0..0x332812 passes worker, context and
stack. Handler 0x335340 (0x801e) consumes the layer after 0x801d sets the
variant. 0x3350a0 (0x800f) shows a layer. 0x313a30 (0x64) sets a message.
The shared elevator operand reader follows 0x3288e0. For stack count n
in 1..20, top is the dword at +4*n with byte tag 1 at +0x54+n-1. For a
message the preceding operand is slot 1. Worker +0x2e is the local word,
+4 the chunk pointer and +0 the header pointer. Require chunk length 185430,
34 workers at +0x34, code offset 0xd84 at +0x30 and "missionsel" at the name
offset 0x7d4 from +0xc. The worker header must match the relative entry at
+0x38+4*local, kind 4 for script workers or 1 for actor 0.

**Proven.** Read root from 0x135427c, graphic from [root], table from
[graphic+8], count from [table+4] and layer base from [table+8]. Layer i
starts at base + 0xc0*i. Show/hide at 0x3ce450/0x3ce390 clear/set bit 0 of
the first dword. Position uses signed dwords +0xc/+0x10 (0x3cea4a).
0x3ce580 writes the variant word +0x96 before 0x3cdb40 applies it.
Only scalar copies go to the list worker. Changed focus invalidates queued
rows and difficulty. The FFX airship formatter supplies optional positions.

**Proven.** Worker 23 executes 0x010b for travel. Its dispatch at
0xb8a5..0xb91a and branches through 0xde25 tie rows to literal room numbers,
including 126/4 for Besaid. Worker 30 instead uses 0x0011 for bridge rooms
259, 251, 241, 211 or 182 at entrance 2. At map request 0x32a970 the two
return RVAs are 0x3143d1 and 0x314075 respectively. Check the source script
using worker 0 from [0xd924d8+0x1c] before the call. 0x32a995 calls
0x34c5b0. Its stores at 0x34c63e, 0x34c65c and 0x34c666 update the save
block at 0x9f8510. On return require the requested room at +0, prior room
at +2 (both words), changed rooms and matching entrance byte +0xc. No old
controller or layer pointer is read after the call. "Traveling to ..." means
the request was accepted. The existing location reader owns arrival.

**Inferred and pending live confirmation.** Check that the interactive script
has the above identity on the Bridge route. Room 176 is a candidate from
`hiku2900`, never a speech condition. At the three handlers above, compare
the worker, layer count (reader accepts 52..128), visible bits, cursor Y,
photo, label, hotspot and popup variants against the stated values on open,
move, cancel and re-entry. Check star timing relative to the active row.
For an explicitly approved trip only, compare the map-request caller,
arguments, source worker and save fields above. Check whether departure
speech survives the next load generation. Confirm field prompt ordering,
English wording, talk-over and input-to-speech delay in game. The replay
cannot establish these or coverage in other languages.

`src/native/tests/ffx2_celsius_map_replay.py` uses the repository VBF and
event parsers, checks the executable and bytecode hashes, selected calls
and 44 inspected textures, then supplies native prologues, the script header,
charset and nine text pages to the list fixture. Missing inputs fail the run.
Native pointers and draw order in that fixture are simulated.

## X-2 battle sites (December 12 static evidence)

Addresses below are RVAs in the pinned Steam `FFX-2.exe` (12,281,600 bytes, SHA-256 above). The experimental battle reader checks these six function starts before registering callbacks. A failed attachment leaves every battle callback inactive. The patterns below show whole instructions. `??` marks an address operand. The tick load must point at the queue and both relative calls at results update must match the pinned image.

Here, **proven** means directly present in the disassembly; **inferred** means
interpretation from code shape. Neither word means live-confirmed.

- Message tick `0x354da0`: `8A 15 ?? ?? ?? ?? 84 D2 74 1F`. **Proven:** it walks all eight queue slots, tests byte +0 (active), decrements the frame word at +0xc, and clears +0 when the countdown expires. Tick code does not inspect slot +1; draw code builds actor totals by testing +0 and reading actor word +2. Queue `0xdb7be0` has eight 0x10-byte slots: +0 active, +1 flag, +2 actor, +4 text pointer, +0xc frames. Window N uses the pointer at `0x12ef5b0 + 4*N`, with N equal to slot + 8. Variable records are 0x10 bytes each. Type byte +1 selects string pointer (0) or number (1) at +4. **Open:** whether +1 affects a separate draw path remains untraced.
- Popup `0x35d3c0`: `55 8B EC 83 EC 2C A1 ?? ?? ?? ??`. **Proven:** static callers are action result `0x2428e0` and regen `0x20b670`; the 0x14-byte popup holds target byte +0, label byte +1, hit count +2, command word +4, display flags word +6 (bit 0 HP, bit 1 MP), signed HP at +8 and signed MP at +0xc. Negative amounts restore. Labels 1 and 2 draw sprites 0x28 and 0x29. [Round 25](#december-16-x-2-round-25) identifies label 1 as Miss. Label 2 remains open. Status transitions have a separate owner below.
- Death `0x2424b0`: `55 8B EC 83 EC 10 53 56 57 FF 75 08 33 DB`. **Proven:** it checks actor-used state, sets latch at actor +0x1787, and writes KO flags when HP is zero. **Open:** caller scenario behavior is not live-checked.
- Battle start `0x2076c0`: `55 8B EC 83 EC 08 53 8B 5D 08 56 57 85 DB 75 0E`. **Proven:** it loads an encounter, sets loading state, clears encounter bytes and calls message/HUD reset. **Open:** actual intro and formation behavior is unverified.
- Results open `0x3712c0`: `55 8B EC 83 EC 14 C6 05 ?? ?? ?? ?? 00`. **Proven:** it initializes result text and state at `0x12bed90`; battle source is 2. Reward data at `0x16cca20` spans 0x1c8 bytes. Dwords +0 and +4 are EXP and gil. Dressphere and grid count/ID word pairs start at +0x182 and +0x1a4 respectively. The reader copies opening totals before their countdown.
- Results update `0x370390`: `53 56 57 E8 ?? ?? ?? ?? E8 ?? ?? ?? ??`. **Proven:** it dispatches states 0..0x18 through a function table. The normal rewards path moves from state 0 to 6, then 0xd when no more total EXP remains; the per-character path reaches state 9, increments three per-character counters, then sets 0xd after all three are complete. State 0xd then selects 0xe or 0xa according to whether either reward-list count is nonzero. State 0x18 clears RVA `0x12beda0`, sets byte RVA `0x962d08`, calls RVA `0x326300`, and optionally calls RVA `0x2d4530(15)`, then returns with state still 0x18. Update returns no lifecycle value. **Inferred:** state 0x18 is terminal-looking from its effect and stable state value, but UI departure has not been established. Do not use the function return as a close signal.
- Results naming: `0x359ef0(id)` calls `0x225130(id,&base)`, loads word `[record+0]`, and returns `base + offset`. `0x225130` dispatches on `id >> 12`; category 2 uses item text, category 3 ability text, category 4 RVA `0x21df00` / pointer RVA `0x9f8168`, category 5 RVA `0x21de90` / dressphere text pointer RVA `0x9f8188` with character remap through RVA `0x20c250` and words RVA `0x948288`, and category 6 RVA `0x21df60` / grid text pointer RVA `0x9f818c`. Results builder RVA `0x372710` passes the raw category-5 word at reward +0x184 for dressphere (`0x4003`) and raw category-6 word at +0x1a6 for Garment Grid (`0x4004`); if both counts sum to 2 it emits the combined row (`0x4005`). The results caller passes character -1 to the dressphere getter, so its class test bypasses the remap. Both getters use the low 12 bits for their table row. See [reward list order](#main-story-battle-events-and-rewards).

### Main-story battle party review

All numbers here are RVAs or field offsets in hex for the same pinned image.
The three HUD sites share the command and event reader's installation gate.
The profile and prologues must match before the review keys bind.

**Proven by disassembly**

- Phase getter `207e40` loads `0f be 05 a0 68 df 00` (byte at `9f68a0`).
  `35e13e` calls it and compares EAX with 1. `35e151` reads the command
  actor (`66 8b 0d 8c e2 cc 01`, word at `18ce28c`), then checks for FF.
  `35e4bf` stores the selection. Command open reads it at `350fee`.
- `21142b..211436` checks index below 1F, then executes
  `69 c0 e0 17 00 00 03 05 ac eb e0 00`. The base pointer is at `a0ebac`,
  stride `17e0`. `2103cc` loads word +E and shifts right 12. Zero selects
  allies. `225c04` adds `358` for the encoded name. Dword loads at
  `225af0/225b10/225b50/225b70` give HP +3B4, max HP +384, MP +3B8 and
  max MP +388. H reads current values only. Ally targets use HP and max HP
  after target mask publication at `360614..36061d` (dword `db64b8`).
  `2425a4` tests HP against zero before `2425ad` sets KO
  (`83 8e 50 04 00 00 01`, dword +450 bit 0).
- The HUD frame starts at `35e990` (`55 8b ec 83 ec 08 83 3d`).
  Calls at `35eb4e` and `35ebf4` reach party draw `358990`. Initialization
  at `35ae38..35ae44` sets three actor words to FF. `35c3d8/35c402` give
  the row base `db7860` and stride `11c`. The first word is the actor index.
  `35b11d..35b197` initializes the vitals from the getters.
- Row function `3564c0` (`55 8b ec 83 ec 14 53 56 8b 75 08`) multiplies
  its slot argument by `11c`. Return RVA `358dbd` identifies current HP and
  MP (`358e49/358edd` push +14/+40). Returns `359063/359293` identify
  HP-only and MP-only. `3590b1..3590b4` and `3592e1..3592e4` push the
  +18/+14 and +44/+40 pairs for `%6d/%6d` at `84a98c`. The status page
  has no numeric row call. Shift+H preserves these values and slot order.
- `3564e1` calls `234900` for remaining and maximum (+9D8/+9DC).
  `3565e7` subtracts remaining from maximum (`2b fb`). The scaled fill
  and limit reach `3ae110` (`55 8b ec ff 75 1c d9 45 18 83 ec 08`) from
  `356657` (`e8 b4 7a 05 00`, return `35665c`). Zero-based arguments
  0, 3, 4 and 5 supply slot, float fill, float limit and mode. `3a0d0c`
  masks the low byte. `3a1153..3a11bc` computes the ratio. Low byte 1
  selects the other gauge (`3564f4` calls `234940`, branch at `35654d..356581`).
  The `100` highlight bit at `356637` does not change the gauge.

**Inferred and pending gameplay checks**

Command focus and frame timing, final visibility after clipping and the ATB
versus charge labels still need gameplay confirmation. O and Shift+O use the
first gauge's drawn ratio rounded to a whole percent. The second gauge is
excluded. Shift+T reports no displayed order. The internal ready queue,
other statuses, enemy vitals, Scan and Last Mission stay outside this reader.

### Experimental battle speech and review

- The tick observes the displayed line, including action names. A changed text pointer, actor, variable type or raw value starts a new line. A renewed countdown also starts a line. Inactive slots and encounter starts clear the history. The next tick can retry a refused capture. Changes that leave no observable difference between ticks cannot be distinguished.
- Popup and KO packets retain the target name. The worker uses the shared FFX damage, healing and KO wording. It says Miss for label 1 and logs unknown labels. A new encounter invalidates old messages, menu observations, KO transitions and result announcements.
- Only source 2 opens battle review. EXP and gil retain their opening values through countdown and capture retries. A single category-6 grid or category-5 dressphere can add a named row. An unresolved row stays silent and logs the ID and count. End-kind meanings remain unbound. See [battle events](#main-story-battle-events-and-rewards) for AP, items, status and ready evidence.
- F7 toggles Autodetail for optional rewards. The same setting appears under Miscellaneous in F8. Earned totals always accompany the heading. Use arrows or comma and period to review. I on the heading reads the full page. Fast Confirm keeps accepted totals, as in FFX. State 0x18 releases review keys, pending live confirmation of departure.

Gameplay, NVDA delivery and timing remain unverified.

### Main-story battle events and rewards

Static analysis of the same pinned image. All addresses are RVAs.
`FFX2_EXPERIMENTAL_BATTLE` and the main-story check apply throughout.
All 21 battle sites must pass signature checks and attach before any
callback acts. The five additional sites use the existing event worker and
shared results review. Native callbacks keep only bounded samples. The
preparation worker owns decoding, status comparisons, diagnostics and speech.

**Proven by disassembly**

- Party ready. The ATB step at `0x2343a0` sets actor +0xe68 to 4 at
  `0x23465f` and calls `0x35d000` at `0x234666`. The latter calls the phase
  getter, requires 1, then scans 31 four-byte slots at `0xdb63c0`. EAX
  retains the selected slot index or 31 when full. At `0x35d025` and
  `0x35d02c` the selected bytes become actor index and 1. Require a free
  0xff slot on entry, this exact write on return and a player-side ID.
  The command menu still owns focus. No turn prediction or enemy cue.
- Applied action. At `0x2428e0` arguments 0/1 and 2/3 give attacker and
  target index/pointer pairs. `0x242770` resolves both through `0x211420`
  before calling it at `0x24279d`. The target receives the attacker's
  index at +0x872 and the result at +0x15b0. Argument 6 goes to
  `0x225130` at `0x24298b` and popup +4 at `0x242a12`. Both index/pointer
  pairs must match the current array. This names the applied target even
  if the menu cursor moved. ID 0xff covers periodic effects. Category 5
  belongs to the job change below. The name offset is word zero, using
  category 2/3/4 getters `0x21de70`, `0x21dfc0`, `0x21df00` and tables
  `0x9f8170`, `0x9f8164`, `0x9f8168`. The native banner at `0x35bc10`
  separately checks record +0x14 bit 0x04 before it queues text.
- Effective status. `0x242ae4` calls `0x236c70` following application.
  Expiry calls it at `0x237168`. It combines +0x570, +0x550, +0x4fc and
  +0x450 into +0x434, then resolves 24 signed bytes at +0x438, including
  speed exclusions at `0x236d36..0x236d50`. Read both sides of that call
  for present party actors. A duration refresh alone stays silent. KO
  belongs to the existing latch. A falling effective bit 0 means revival.
- The debug argument order at `0x274b4e..0x274bce` identifies DE and PS
  at bits 0 and 5. `0x274c73..0x274ce5` maps SH, PR, RF, RG, HS, SL and ST
  to +0x438 through +0x43e. Independent effects establish the meanings.
  Shell and Protect halve separate damage classes at `0x21781e/0x217842`.
  Reflect changes targeting at `0x219e8b` and `0x248d79`. Poison and Regen
  drive periodic positive and negative HP amounts at `0x2370bc..0x23714d`.
  Haste and Slow change the tick rate at `0x2349f8/0x234a1d`. Stop
  suppresses both and stops advancement at `0x232232`. Other transitions
  log their changed masks without guessing a name. No enemy status scan.
- Spherechange. Ordinary selection stores a category-5 request at
  `0x1f5869`. The close callback `0x359920` passes a request back to the
  menu, which writes it into a command at `0x3507ae`. Cancel restores
  the original via `0x1f52e6`. The category-5 path at `0x2408c2` applies
  the character remap through `0x21ddc0` and stages actor +0x86e.
  `0x231607` calls `0x221ed0`, which copies +0x86e into current job
  +0x86a. Getter `0x2250d0` reads this word. Speak only a changed
  0x5000..0x5021 job and index `0x9f8188` directly after that remap.
- AP. Calls at `0x22d20d` and `0x2245bd` reach `0x235590`. It applies
  modifiers, clamps against +0x674 and writes the actor counter +0x670
  at `0x235649`. Only the positive delta reaches `0x235510` and the
  learning loop at `0x235430`. The debug AP format at `0x841e30` receives
  this counter from `0x27498c`. Review sums observed deltas per ally
  for slots 0..8, excluding resets and discontinuities. This is a mod
  summary of battle gains. No visible AP field was found on the EXP page.
- Rewards. The high-nibble dispatch at `0x2249ac` in `0x224890` proves
  list order in `0x16cca20`. Items (2), accessories (9), key items (7),
  dresspheres (5) and grids (6) start at +0x11c, +0x13e, +0x160, +0x182
  and +0x1a4. Each 0x22-byte list has a count word, eight ID words at +2
  and eight quantity words at +0x12. `0x224934` bounds the count at eight.
  Draw `0x371940` uses `0x359ef0` at `0x3723ec/0x372519/0x372646` and
  quantity words at `0x372473/0x3725a0/0x3726cd`. Accessory and key
  getters `0x21de50/0x22a740` use `0x9f8190/0xa12044`. Single special
  awards use the category checks above. `0x3727f4` selects dressphere
  text 0x4003 and `0x372819` selects grid text 0x4004. This corrects the
  former transposition of these two lists.

**Inferred and pending gameplay checks**

The ready queue transition is the cue point. Its cadence relative to menu
interrupts is untested. The action site is per application. Repeated hits
can produce several lines, and a separately displayed banner can precede
them. The job write proves a changed battle job, without fixing its timing
relative to the animation. Special dresspheres, other status labels,
multi-award grid or dressphere pages, and results dismissal timing need
further evidence. See [the encounter procedure](ffx2-ingame-checklist.md#battle-events-and-results).

## Last Mission dungeon readers

The experimental build uses the pinned executable and the relocated image base. The following bindings come from static analysis. Spoken output and dungeon visibility still need gameplay verification. See [Last Mission evidence, confidence and live procedure](ffx2-last-mission.md).

- Save and Load reuse the X-2 Flash frontend. The help setter at VA `0x52aff0` (RVA `0x12aff0`) formats its integer argument with a limit of 100 in Last Mission and 200 in the main story. The counter and the focused slot are separate values. VA `0x51d25e` selects 100 list entries for Last Mission and 200 for the main story. The mode branch at VA `0x51ddfa` selects the dungeon row builder at VA `0x52b190` (RVA `0x12b190`). Arguments 1, 2, 5 and 7 carry the displayed slot, floor, localized level line and play time. VA `0x51dd44` selects the dungeon new-save builder at VA `0x52aeb0` (RVA `0x12aeb0`), which fills the label at VA `0xdef888` (RVA `0x9ef888`). Focus and popup hooks are shared. The three additional signatures form an optional group so a mismatch cannot disable main-story saves. The counter queues without interrupting a focused row. Only the main story has a verified Autosave label for slot zero. The Last Mission reader omits that label and logs the uncertainty on preparation.
- VA `0x603969` indexes the table-pointer array at VA `0xdf6388` (RVA `0x9f6388`). The high ID nibble selects player, monster, item, command, monster magic, dress, accessory, trap, floor name, message or warehouse in that order. The low 12 bits select the record. Command +0 indexes the name. The ability callback reads +8 as secondary text. All 109 US +0x10 fields resolved to empty strings.
- The floor writer at VA `0x5b85f0` (RVA `0x1b85f0`) copies emulated a0 at VA `0xe49740` (RVA `0xa49740`) into dungeon +0x1048c. The getter result used at VA `0x5f7254` is multiplied at `0x5f726b` by the double 0.5. The provisional mapping takes even values 2 through 160 to `lm_floorname` records 1 through 80. Confirm on the ordinary floor n to n+1 elevator route in probe state B. Odd and out-of-range writes retire the previous selection without naming a floor.
- The dungeon pointer at VA `0xdf2638` (RVA `0x9f2638`) owns 128 slots with stride 0x40 at +0x7770. Slot 0 supplies player X, Z and rotation at +0x20, +0x24 and +0x28. M reads position and facing. Shift+M reviews eight neighbors and identifies the forward square. These are grid axes. Camera bearings and passability remain unbound.
- Player discovery uses bit X in the 64-bit row at +0x72e0 + 8 * Z. The +0x50e0 byte grid is temporary targeting range. Map rendering at VA `0x5e0980` also gates each marker on slot +0x36. Require both discovery and map-on. Slot +0x26 holds the ID. The underfoot draw and help functions map 0x8001 and 0x8002 to elevator and teleporter messages 0x900a and 0x900b. Both are exits. Type 7 stays silent pending the hidden and revealed slot comparison in probe step 4. Enemies use NPC. Pickups use Object. Unknown exit IDs and warehouse objects stay silent.
- Grave, brackets, Shift+bracket and P use the shared destination browser. One horizontal or vertical cell measures one step. Distances are Euclidean. The shared unknown-bearing fallback applies until the dungeon basis is verified. Object selection runs on preparation. The next native input tick rechecks the slot ID, exploration and both positions, then copies the selected name. Missing names stay silent and log on preparation. Every accepted key advances selection. Newer commands and floor changes invalidate older output. Worker timing records the key request through queued row speech and the age of the rechecked positions. It excludes backend and audible delay.
- Rules-side list head VA `0x1acaa48` (RVA `0x16caa48`) links nodes at +0 with UID at +4 and ID at +8. Player lookup at VA `0x6006b0` accepts low-word IDs 0 through 2. Level, HP and maximum HP are dwords at +0x10, +0x14 and +0x18. The reader compares owned entry and return values at battle VA `0x5fb010` (RVA `0x1fb010`) and change-level VA `0x5feac0` (RVA `0x1feac0`). Only the same UID, player ID, generation and dungeon visit qualify. The shared formatter speaks changed level and current/maximum HP. The result unpacker follows the native printer. Damage roles, visible misses, criticals and target identity still need gameplay comparisons.
- Script-driven field dialogue and tutorials retain their field text and choice readers. The dungeon top menu, Config, Items and bar use separate native code. Experimental lists use the shared panel update at VA `0x5f0870`, LM selection callbacks and bounded reads from loaded tables. Optional listeners at `0x562cf0`, `0x563bb0` and `0x603960` require known callers and matching returned focus. Dynamic selectors can resolve before or after the cursor write within one update. Navigation observes action messages at `0x5de7b0` and checks the committed pointer at `0x1ac9ce8` (RVA `0x16c9ce8`). Redraws of the same pointer stay silent within a visit until the pointer changes or clears. No persistent combat log or distinct floor-clear transition was established.

## Experimental equipment and menu focus

### Equip and item previews

**Proven statically on the pinned EXE.** Top ID 2 selects module 7 at
`0x37625e` (`6a 07`). Its mode 1 roster call at `0x380aae`
(`6a 01 e8 db 76 00 00`) uses the same phase 6, visible, single-column
selector as Abilities. Only mode 2 rejects a character ID of 3 or higher
(`0x386481`, `83 e8 02 74 2e`, and `0x3864bf`, `83 f8 03`).
All Equip captures use the existing experimental PanelUpdate hook. Match
the panel and its +0x3c selection callback together. Signed cursor +8,
count +0x1e, +4 zero, +5 set and +6 below 5 qualify focus.

- Slots panel `0x16c9b20` has seven rows (`0x75b87c`,
  `c7 05 3c 9b ac 01 07 00 07 00`). The constructor supplies `0x75c420`
  at `0x75b919` (`68 20 c4 b5 00`) and stores it at `0x75b92a`
  (`a3 5c 9b ac 01`). The selector reads +8 (`0x75c426`, `0f bf 40 08`).
  Rows 1, 3, 5 and 6 pass dwords to grid, dressphere and accessory help.
  The pushes are at `0x75c43d` (`ff 35 18 5b a6 01`),
  `0x75c452` (`ff 35 84 5d df 00`), `0x75c467` (`ff 35 ac 5e df 00`)
  and `0x75c47c` (`ff 35 b0 5e df 00`). The draw at `0x75ceb0` uses
  the same fields. Rows 0, 2 and 4 are headings. Zero accessory uses
  menu record `0x106d` (`0x1e37cb`, `68 6d 10 00 00`).
- Grid picker `0x16c9be0` selects through `0x75aef0` (`0x75bb3e`,
  `68 f0 ae b5 00`, `0x75bb52`, `a3 1c 9c ac 01`). It calls the same sorted
  ID getter as Garment Grids (`0x75af05`, `e8 c6 03 a9 ff`).
- Dressphere picker `0x16c9c40` selects through `0x75c490` (`0x75a67e`,
  `68 90 c4 b5 00`, `0x75a692`, `a3 7c 9c ac 01`). For a type-zero node
  it passes current grid `0x9f5d78` and cursor to the node getter
  (`0x75c4bf`, `ff 35 78 5d df 00 e8 16 f5 a8 ff`). Require matching
  panel grid and resource. The Equip and Abilities help remap extends
  the owner list by `03 00 01 02` at `0x1e5a54`.
- Accessory picker `0x16c9ca0` selects through `0x75c520` (`0x75bc11`,
  `68 20 c5 b5 00`, `0x75bc25`, `a3 dc 9c ac 01`). The builder uses up
  to 128 IDs (`0x21db4a`, `c7 00 80 00 00 00`) plus one final row
  (`0x1e52ed`, `8d 78 01`). The selector compares cursor against word
  +0xe minus one at `0x75c52b` (`0f bf 40 0e 48 3b c8`). That last row
  draws menu record `0x1071` at `0x1e344e` (`68 71 10 00 00`). Its selector
  passes -1 at `0x75c59d` to `0x1e5890`, which selects the same record's
  help at `0x1e58f7`. Other
  rows read byte IDs at `0x9f5030` (`0x1ea5d6`, `0f b6 80 30 50 df 00`)
  and add family 9 (`0x75c5b7`, `81 cf 00 90 00 00`).

**Inferred and unverified live.** English slot terms, transitions and
audible timing need a native menu check. Creature previews keep names
only because grid, dressphere and accessory help can use alternate fields.
The stat display at `0x75d200` calls `0x20cc40` at `0x75d26b`
(`e8 d0 f9 aa ff`), reads bytes +0x2d, +0x2e, +0x31, +0x33, +0x2f,
+0x30, +0x32, +0x34 in display order, then compares with
`0x1665b48 + 4*esi` (`0x75d55b`, `8b 04 b5 48 5b a6 01`). This establishes
a preview panel. Top-level dispatch bounds IDs at 9 (`0x3761fe`, `83 fe 09`)
and jumps at `0x376207` (`ff 24 b5 38 63 77 00`). The [Status evidence](ffx2-status-screen.md)
traces the character, picker and Creature ability cursors to their draw paths.
The list experiment adds their visible status details to F11 and Autodetail.
No separate Status command or independent stat tab was found.

### Accessories inventory focus

**Proven statically.** Top ID 5 selects module 16 (`0x3762ba`, `6a 10`).
The constructor sets Items input at `0x37c439` (`c7 46 0c 00 e1 77 00`),
mode 2 at `0x37c454` (`66 c7 46 45 01 02`) and publishes the window
at `0x37c498` (`89 35 14 f5 6b 01`). Phase 4 begins at `0x37e792`
(`c7 46 28 04 00 00 00`). The existing reader follows the native index
at `0x37eb50` (`0f bf 4e 4c 8b 44 96 5c 8d 0c 48`), accessory ID
at `0x37ebbb` (`0f b7 04 8d 00 94 1b 01`) and stock at `0x37f80a`
(`0f b6 44 b0 03`). A first observation already in phase 4 now speaks
and an intervening move or close cancels the delayed row. Whether a
missed phase edge caused the original silence remains unverified.

The constructor copies slot capacity from RVA `0x12bf4f4` to +0x98 at
`0x37c47a`. The inventory getters at `0x21db20` and `0x21db40` both set
128 slots, including unused ones. The builder clears the occupied count at
RVA `0x12bf504` at `0x37d36f`, skips ID `0x00ff` at `0x37d58b` and increments
that count at `0x37d5aa` even for a populated row with zero stock.
In the active primary mode 2 list, phase 4 with no occupied rows speaks
“No accessories.” once. A blank slot in a populated inventory stays silent.
Cancel at `0x37e6c5` enters phase 0x15. Examine and its help belong to
the command bar when it takes focus in phase 5.

### Garment Grid focus lifetime

**Proven statically.** The chooser reads the signed cursor at `0x1f1c16`
(`0f bf 40 08`) and calls the sorted grid getter at `0x1f1c20`
(`e8 ab 96 ff ff`). Activation sets +5 at `0x1f08a7` (`c6 43 05 01`).
Closing sets +6 to 5 at `0x1edc0c` (`c6 46 06 05`). The experimental reader
accepts an already active chooser, retries incomplete names and retires
stale rows on movement, cover or close. The existing edit and picker
bindings still require an audible return and rapid-move check.

### Abilities learning target

**Proven statically.** `0x378eb0` (`0f b6 0c 45 78 2e d6 00`) and
`0x378ecc` (`83 f8 20`) search 32 dressphere entries. The byte at
`0x12bf266` indexes this table, despite the historical AbilityCharacter
name. Each block starts at `0xdba200 + 0x110 * block` (`0x378843`,
`69 ff 10 01 00 00`). One header precedes 16 rows, not 17 selectable
entries (`0x378d57`, `c7 86 98 00 00 00 10 00 00 00`). The old 16-index
and 24-block limits excluded valid rows.

Confirm passes the row ID to `0x20e240` at `0x378e85` (`e8 b6 53 e9 ff`).
It writes the word at `0xa04de0` indexed by character and dressphere
(`0x20e27c`, `66 89 04 4d e0 4d e0 00`). The getter reads it at
`0x20ca78` (`0f b7 04 45 e0 4d e0 00`). The builder compares it to the
revealed ability and sets row +3 (`0x37890b`, `3b 06 75 04 c6 46 ff 01`).
Draw tests +3 at `0x3781d6` (`80 7c f7 03 01`), Master +2 at
`0x3782d3` (`80 7c f7 02 01`) and draws maximum/current AP at
`0x378341` (`ff 74 f7 0c`) and `0x378348` (`ff 74 f7 08`). **Inferred
wording.** "Learning" names the selected target. Verify the marker after
confirming, returning and changing dresspheres. At 0x377bd3 a clear
first byte suppresses the hidden ability's help. Only a focused learning
slot in this state speaks "Empty slot". Its ID and AP are discarded before
any name, help or progress lookup. Confirmation still requires a revealed row.

The learning confirmation uses template `0x107a` at `0x3775c1`. Its emphasized
placeholder is `0a 43 12 31 0a 41`. The game gets the selected ability at
`0x3775ac` and passes bank 0, slot 1 and the name to `0x396230` at
`0x3775bc`. The slot mask is 2. Phase 9 opens the popup and
sets phase 10 at `0x37767e`. The reader copies the displayed template at
window +0x24 and the revealed name only on the success path (+0x80 == 1).
The worker expands the name. Closing or replacing the row retires pending speech.

### Rearrange confirmation identity

**Proven statically.** The equipped-grid path marks affected users at
`0x1f346c` (`c7 04 bd b4 5f df 00 01 00 00 00`) and opens the panel at
`0x1f348e` (`68 40 9c ac 01`). The prompt uses record 0x108a plus the
count at `0x1f1fe2` (`8d 87 8a 10 00 00`). The first panel installs draw
and confirm callbacks at +0x30 and +0x34. See `0x1f2f63` (`68 b0 1e 5f 00`),
`0x1f2f6d` (`68 00 38 5f 00`), `0x1f2f72` (`a3 70 9c ac 01`) and
`0x1f2f85` (`a3 74 9c ac 01`). Confirm tests row zero at `0x1f3806`
(`66 83 78 08 00`). The layout panel uses `0x1f2ffa` (`68 50 21 5f 00`),
`0x1f3004` (`a3 d0 9c ac 01`), `0x1f3009` (`68 30 38 5f 00`) and
`0x1f3013` (`a3 d4 9c ac 01`). Both panels share storage with Equip.
Require both callbacks before covering grid speech or announcing a question.
**Unverified live.** Confirm actual party names, the default choice, repeat
visits and cancellation during rapid input.

## Chapter 4 field interactions

The [Chapter 4 tracker](ffx2-chapter4-gaps.md#evidence-and-limits) covers
Celsius, the network, Moonflow and the Thunder Plains. The experimental
actor table defaults to Talk entry 2. Both bridge scripts install specific
channel-zero overrides with opcode 79, including Buddy 32, Tobli 12 and
Shinra 38. Preparation matches the already captured callback. The Fiend
Haunt uses monitored box 18 for the battle and line 17 for the return.
The north tower viewpoint uses crossing entry 4 on type 3 local 46.

## Chapter 5 field navigation

The [Chapter 5 tracker](ffx2-chapter5-gaps.md) maps Bridge 18:4/5,
the five transfers into 221, the Abyss portal to 245, the keyboards at
`wegn0000` 202/209/217, the final passage to 246 and the ending.
The [archive replay](../src/native/tests/ffx2_chapter5_replay.py) checks
97 scripts, including delegated Via Infinito exits and scene-only props.
The experimental tables reuse the existing script signature, local,
channel and model checks. No new hook or address. Gameplay remains open.

### Required story displays

The [story bindings and replay](ffx2-minigames.md#required-story-bindings)
reuse the experimental field pages, numeric callback and input observer.
No new RVA. Field text and lists share the existing graphics root at
`0x135427c`. Resolve [[root]+8], then count +4 and layer array +8.
Layer stride is 0xc0, hidden mask 1, Y +0x10 and variant +0x96.
ATEL shared bank six uses chunk + [chunk+0x20]. Bank zero uses
[0xd924d8+0x2c]. These bindings need live confirmation in the pinned build.
