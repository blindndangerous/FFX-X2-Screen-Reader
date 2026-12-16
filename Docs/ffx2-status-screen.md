# X-2 main menu status

## Scope

The pinned main-story menu exposes status on character, equipment, dressphere and
Creature panels. Its dispatch has no independent Status command. The reader
follows those panels' input owners. It adds no command, tab or navigation key.
Use [the nonvisual checks](ffx2-ingame-checklist.md#main-menu-status) for the
gameplay pass. Screen contents and speech timing still need live confirmation.

All addresses below are hexadecimal RVAs in the Steam HD `FFX-2.exe`, image base
`0x400000`, 12,281,600 bytes, SHA-256
`6ea7f142f129a43bdaea7eaabda4477a9057e60d12fdae367530c63e9a14cd69`.
Evidence comes from offline PE and x86 disassembly with pefile and Capstone.
Fahrenheit contributors' FFX-2 `plysave.cs` and `ids/MenuTxtId.cs`
(LGPL-3.0-or-later) corroborate member and label names. No game data or
Fahrenheit code is distributed here.

## Open, selection and close

- Top input `373170` reads phase at object +1c. In phase 5, `3731ec..37323d`
  reads cursor `12bef0c` and the eight-byte entry at `12befe0` (ID, availability
  at +4, member-selection flag at +6). `3734be` calls `3761f0`. The bound at
  `3761fe` and jump at `376207` select ten entries at `376338`. IDs 0 through 9
  open module numbers 5, 3, 7, 6, 4, 16, 17, 19, 20 and 8 respectively
  (module numbers decimal). `364ab0` uses the module table at `12bc590`.
  Registration sites `365400`, `3653ca`, `3654d8` and `36550e` bind Equip,
  Abilities, Creature and Party Members through `9633d4`, `962eb8`, `962cd0`
  and `9636f4` to `380a40`, `376870`, `36b7b0` and `3857a0`.
- White Magic (ID 1, `375a1e`) has its own member step. Phase 6 at `37324a`
  sets `12beef0` and initializes the dword cursor `12bef10` at `37326b`.
  Phase 7 Up and Down write it at `3733f0` and `373430`, skipping FF slots.
  `373c81` resolves the slot through `362cd0` and the byte array `12bdb54`
  populated at `3633e3`. See the name draw at `373d54` and focus flag at
  `374db3`. Confirm leaves for phase 15 at `373290` and Cancel leaves for
  phase 8 at `3733a7`. The reader retires the member ticket on exit.
- Constructor `388190` runs at `385935` for Party Members (mode 0), `380ab0`
  for Equip (1), `3768cb` for Abilities (2) and `36ba9b` or `36bbb4` for
  Creature (3). `38819d` publishes `12d5e48`. The window owns input `385f50`
  at +c and draw `3866d0` at +10. Mode is at +84. Phase 4 selects phase 5
  for mode 0 and phase 6 otherwise at `386012..386035`. Require visible
  +90, two or one columns at +45 and a valid current column byte +48.
- Each column has a 12-byte cursor starting at +5c. Left and Right change
  the side at `3863ca..3863ee`. Roster index +60 moves at `3862dd`, `386393`,
  `386536` and `3865ac`. Party index +64 moves at `38632b` and `38639c`,
  wrapping at `38634e` and `3863b3`. `362d10` reads the visible party bound
  `12bdb64`. In mode 0, Confirm advances +48 at `386189` and copies the
  prior selection at `386224..386245`. Cancel backs up at `386262` or
  closes at `38627e`. Single-column confirm at `38640e..3864d1` rejects
  IDs above 2 in Abilities and below 3 in Creature. Accepted input or
  cancellation at `3864ed..386509` leaves phase 6 for phase 7.
- Draw at `38698e..3869ef` uses the same side and index. `362c70` reads the
  roster (count `12bdaf8`, pointers `12bdac0`). `362ca0` reads party slots
  (count `12bdb48`, pointers `12bdb10`). The first record byte identifies
  the player. `386a0e` and `386d9d` use name getter `20c470`. The reader
  bounds arrays at 14 and IDs at 22 decimal. Index equal to roster count
  in mode 0 selects menu text `1035` at `385fe8` and `3878d1`. If column
  one holds this action, `3869ae..3869bb` suppresses the second detail.
  Mode 3 branches at `3869a1` to use the separate Creature display.

## Vitals and dressphere

- `20cc10` and `210470` resolve `a006c0 + 0x80 * id`. The portrait paths
  at `373d9a` and `386c95` pass through `3b1100`, `3a9780`, `393010`
  and `20c920`. `20e230` writes the equipped word at +36, read at `20ca1f`.
  `21ddc0` masks the low 12 bits. `20c250` folds IDs 3 through 8 onto
  classes 0 through 2 using integer division of (ID minus 3) by 2. Those
  three classes use the word at `948288 + 2 * (3 * job + class)`. Other
  classes use the job directly. The loaded dressphere name table is at
  `9f8188`. At `3a97b4..3a97fb` the portrait draw can temporarily set
  `12efaa4` or `12efaa8` around the call to `393010`. The getter at
  `20c956..20ca1e` can then substitute a portrait. The reader names
  the equipped job and leaves these temporary portraits unspoken.
- `210410` selects alternate portraits for IDs 15 through 22 decimal.
  `373ff5` and `386f02` bypass the ordinary job check for them. Otherwise
  `374004` and `386f10` suppress numeric vitals for job `5000`. HP and MP
  use current dwords +1c and +20 and maxima +24 and +28 through `362920`,
  `362a40`, `362a60` and `362a80`. See `3740dd..3740e7`, `374227..374231`,
  `386ff4..386ffe`, `38714f..387159`, `3874f0..3874fa` and `387641..38764b`.
  The reader speaks settled values and omits invalid pairs.
- `373f42` and `386e66` call `3729c0`, which tails into `217120`. This reads
  class EXP at +14. `21715a` uses `21df80` and `21e3a0` to get growth
  bytes +5 and +6 from table `9f816c`. For levels L from 1 through 98,
  the next threshold is `floor(((L+1)*byte5 + byte6)*L*L/10)`. Stop at
  a nonpositive threshold or when EXP is lower, with a cap of 99.
  The worker computes the level from owned scalars. Calling `217120`
  would write +18 at `2171a9`. A cached byte at +35 can disagree.

## Equip and Abilities panels

- `380b54` calls `3880b0` for the Equip character at `12d5d58`. Setup
  `75b7c0` and `75a8a0` stores the menu character at `9f5d80` at `75b822`
  and `75a8f0`. `75b4a6..75b4d3` and `75a755..75a778` register the
  passive panels before the active slot or chooser. Existing input hook
  `1f0870` observes the active panel after `1f08d5` calls `1ee590`. The
  panel has +4 clear, +5 active, +6 below 5, signed cursor +8, count +1e
  and callback +3c. `1edc0c` and `1edc4c` close it in phases 5 and 6.
- Equip slots use `16c9b20` with `75c420`. Grid, dressphere and accessory
  pickers use `16c9be0` with `75aef0`, `16c9c40` with `75c490` and
  `16c9ca0` with `75c520`. Abilities uses `16c9b80` with `75c630`.
  The callbacks apply the preview at `75af5a..75af66`, `75c4d3..75c4de`,
  `75c542..75c54e` or `75c5ca..75c5d6`, and `75c650..75c65b`.
- Passive panel `16c9a00` installs draw `75d200` at +30 via `75a9a9..75a9cf`
  and `75b9c0..75b9e6`. Require steady phase +6 equal to 1 even when
  covered. `75d21f` checks `1ea370` for the dash case. `75d26b` calls
  `20cc40`, which uses `20c170`. For jobs `5010..5017` the part table at
  `20c1dc` contains 0, 1, 2, 0, 1, 2, 0, 1. For a heroine and part below
  2, `2113f0` selects record `3 + 2 * id + part`. Other cases retain the ID.
- `75d275..75d2aa` reads bytes +2d, +2e, +31, +33, +2f, +30, +32, +34.
  `75d48d` uses `21d840` and the parallel dwords at `9b62f8` for menu IDs
  `1060, 1061, 1064, 1066, 1062, 1063, 1067, 1065`. The corresponding
  labels are Strength, Defense, Agility, Evasion, Magic, Magic Defense,
  Accuracy and Luck. `75d51c..75d554` draws the current values. The
  comparison at `75d55b` uses baseline `1665b48` for color only.
- Companion panels `16c9a60` and `16c9ac0` require draw callbacks `75c6a0`
  and `75c9c0`. `1665b34` and `1665b38` hold word-array pointers with counts
  at `1665b3c` and `1665b40`. The first draw loop indexes them at
  `75c73f..75c8a4`. The second reserves row zero for a heading at `75ca07`
  and uses row minus one at `75cae2..75cb2c`. Text dispatch `225130` uses
  `225298`. Families 3, 4 and 8 resolve through `21dfc0`, `21df00` and
  `21de30` to `9f8164`, `9f8168` and `9f8174`. These panels draw names.
  The existing learning list owns AP and mastery.

## Creature display and ability focus

- `36ba94` calls `36fab0`, installing input `36ce10` and draw `36e260`
  on window `12bed04`. `36bace` uses `388120(0)` for the selected character.
  `36badf` calls `36fca0`, writing `962cf4` at `36fcc2`. `36fd1e` refreshes
  the arrays via `36fc00`. Command and auto-ability words start at
  `12bece0` and `12becf0`, with counts at `12bde24` and `12bed00`.
  Reject a mismatched character. `36ce81..36cf17` settles phase 2 and
  advances reveal counters +5c, +60 and +68 to 15. `36e4bb..36e537` draws
  the labels, `36e742..36e754` uses `362860` for the same eight stats.
  `36e882..36e8a3` and `36eb67..36eba0` check counts and FF before name
  lookup through `359ef0` and `225130`.
- `36bbf3` sets phase 3 and +94. At `36cf23..36cf3a`, input initializes
  word +4c, enables +42 and enters phase 4. Vertical writes in
  `36cfea..36d074` wrap in eight rows. Horizontal writes in `36d085..36d0dc`
  change the word by eight. `36ed37..36ed9c` draws the corresponding cursor,
  `370270` uses the slot for help and `36f910` uses it for confirmation.
  FF and out-of-count rows are empty. The confirm check at `36cf6d`
  requires a result of at least 2 from `36f860`. The match loop at
  `36f8e5..36f8fc` checks four words from `20c880` at
  `9f8538 + id * 0xe38`, plus eight bytes for auto-abilities. Limit this
  interaction to creature IDs 15 through 22 decimal. `36cf7a` and `36cfaf`
  clear the cursor and return to phase 2. `370364` clears the owner pointer.

## Ownership and limits

`FFX2_EXPERIMENTAL_LISTS` gates every new runtime path. Default and plain
`--ffx2` builds keep the reader off. The experimental list group checks the
new `36ce10` prologue before installing. No draw hook runs. Input callbacks
copy bounded current fields, up to eight stats and two banks of eight names
of at most 40 encoded bytes each. A missing table, unknown family or incomplete
name cannot supply a guessed label. The normal focus revision and generation
invalidate old work. Workers decode, format, combine with existing help and
call `emitFocus`. With Autodetail off the headline plays once. F11 repeats
the full line either way. Last Mission is outside scope.

The offline fixtures use synthetic records and a local preparation drain.
Target first usable output within one 60 Hz frame (16.7 ms) per isolated
request or last rapid input. Record capture, queued preparation through first
emission, total and data age. Compare cold entry, steady moves, full banks
and rapid changes. This excludes live render scheduling, backend latency
and screen-reader audio. Check real first-word delay separately.

## One-shot live probe

Only with separate authorization, use one English main-story menu visit.
Use a save with Party Members, Creature and an alternative accessory available.
Do not change equipment, swap members, remove abilities or save. Stop after
returning to the field. This is a trace specification. No probe is installed.

1. Record the first stable frame per transition, with a monotonic timestamp
   and frame number. At `373170` exit keep phase, top ID, `12beef0` and
   `12bef10`. At `364ab0` keep the dispatched module. Enter White Magic,
   move once and cancel. Enter Equip, move once and confirm. At `385f50`
   exit and corresponding `3866d0` draw compare mode, phase, +90, +48,
   active +5c/+60/+64, resolved ID and displayed name, dress, level and
   HP/MP. At `3a97db` record the two portrait flags for that ID.
2. In Equip open one accessory picker, move once and back out. Repeat
   the dressphere move in Abilities. For each input at `1f0870` exit
   keep panel RVA, +6/+8/+3c, `9f5d80`, the three passive phases and draw
   callbacks. Compare the first following `75d200` draw's record ID, eight
   bytes, label IDs and both ability counts and IDs with the spoken line.
   Include the first frame after Cancel to detect a stale preview.
3. In Party Members change sides once and cancel. In Creature select a
   creature, enter the ability grid if available, move Down then Right and
   cancel twice. Pair `36ce10` exit with `36e260` draw. Keep `962cf4`,
   +28/+42/+4c/+5c/+60/+94, the eight counters at +68, counts and
   focused ability ID. Compare
   cursor, visible names, availability, F11 and first-word delay.
4. If another Status page appears, record the exact key sequence and first
   module, input and draw callbacks on entry, one move, one tab change if
   available and exit. Keep the changed scalar and its draw use. Leave the
   path disabled until both ownership and visibility are established.
   Collect no memory dump, save data or continuous frame log.
