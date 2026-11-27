# Accessibility integration for side activities

The 2026-10-07 request activates Blitzball Auto/command-mode positioning and
the FFX Catcher Chocobo pickup cue. Frida spatial/event behavior was authored
first and offline-checked, then ported to one native producer using verified
archived native getters and extracted script declarations. The registered
`minigame_accessibility.js` switches to read-only diagnostics when the native
producer is present. The user runs launcher probes; none was executed here.
Implemented and offline-verified are separate from gameplay-confirmed.

## Blitzball

Implemented: context-owned F1 carrier/acting player, F2 own positions, F3 opposing
positions, F4 goalkeeper/goal directions, F5 score, native goal/turnover events.
All four extracted bltz0000 variants have checked declarations and checksums.
Manual A/B releases these keys. Native roster names and the additional menus/
events below remain planned; no full-match accessibility claim is made.

Recover its original team/formation, roster/stat/technique, match setup, action,
encounter and results menu input handlers. Read native selection labels and
stat deltas when transferring/equipping players. Map actual ball possession,
passes, shots, encounters, tackles, technique effects, score and half-end events.
Use copied field coordinates for optional player/goal bearings; control cues
follow native possession/movement commits. Clarify player control preferences
before adding assisted aiming or timing. Acceptance: roster preparation and an
entire match can be completed with speech/audio, including unsuccessful actions
and extra time. No frame polling or invented opponent positions.

## Chocobo training/races

Implemented for FFX Catcher Chocobo only: all twenty balloons' actual availability
bits, native touch radius/height, all four course legs, exact continuous stereo
centering, F1 pickup query, F5 counters, saved F6 cue toggle, native collection/
bird-hit events, running/finish guards and focus/menu/generation cancellation.
Both nagi0000 variants are checked. Embedded pickup.wav is replaceable at boot
through Sounds/pickup.wav. Gameplay collection at speed remains unconfirmed.
Other training stages, Remiem and FFX-2 are not implemented in this pass.

Identify start/countdown, lane/steering, balloon collection, bird collision,
finish and reward handlers. Derive course boundaries and moving hazards from
native collision actors. Offer distinct optional tones for hazards/collectibles
and preserve native steering through SDL. Announce actual timer changes and
penalties at events. Any automatic steering, hazard immunity or success shortcut
must be an explicit optional setting with documented behavior.

## Lightning dodging and butterfly catching

Thunder Plains warning and requested optional auto dodge are implemented and
offline-verified in the native input window; see [processor evidence](thunder_lightning_20261008.md).
Makalania Central/North butterfly cues, current red/blue targets, catch count,
native timer and manual hazard-aware routes are implemented/offline-verified;
see [butterfly evidence](butterfly_catching_20261008.md) and
[route geometry/limits](butterfly_paths_20261008.md). Current body/state deltas
drive availability and routes. Ordinary octant Auto walk cannot safely follow
these narrow detours, so butterfly movement remains manual. No automatic winning,
hazard immunity, synthetic timers or altered rewards. Actual course reachability,
timing and playability remain user-side acceptance.

## Optional field content

The field scanner uses the native Confirm interaction for the Macalania
family and shrine, Rusty Sword, Mushroom Rock statue, West Desert stone altar,
Remiem temple doors and the Thunder Plains North password inscription. Each
label requires a matching script checksum. The usual scan and Path controls
lead to the interaction. The game supplies its choices and results through
TK. The player can inspect acquired items in Key Items.

The Arena reader retains pending focus when an opening frame has drawn only
its title. On the captured list it pairs the focused name with the integer
submitted to the native number renderer, including zero. Right and Left read
the new page's displayed Next or Back instructions. I repeats the current
footer. Round 10 recorded the zero counts and both page footers. The worker
now collapses repeated spaces in the decoded footer before automatic speech
or I review. The spacing change, positive counts, wild capture notifications,
fees rendered separately from the row, reward quantities and training refusals
still need gameplay checks.

TK preserves spaces in converted Al Bhed words. On a numeric TK window the
existing draw callback captures the visible width, highlighted position and
value. Speech reads the focused digit first, followed by its position and the
full entry, including leading zeroes. A stationary cursor is quiet and closing
the window retires a pending edit. Home's arithmetic chest uses this editor.
Yojimbo's field offer uses a seven-digit TK marker. Its script calls Common
0139 with slot 3 and message 5, and the handler reads the same TK value. The
offer-to-bid transition needs a gameplay check. The password keyboard on
the airship retains its N readback.

The Cactuar altar supplies the current clue after Confirm. Timing the
move/freeze judge, checking false turns and verifying sphere grading remain
gameplay tasks. The existing Remiem race option remains under F8, Miscellaneous.

## FFX-2 and Last Mission

Create separate exact executable profiles and ownership diagrams before ports.
FFX-2 needs ATB, dressphere/garment-grid, chain, mission and battle-result readers;
Last Mission needs floor/tile/entity interactions, inventory and turn outcome
readers. After those foundations, prioritize Sphere Break, publicity/matchmaking,
Gunner's Gauntlet, chocobo expeditions and other requested optional activities.
The FFX offsets and event mappings provide architectural examples only.

## Delivery gates for each activity

Retain timestamped event traces and archived function/caller evidence. Verify
native text/getters, copied lifetime and stale-map cancellation; prototype first,
then port once. Add fixtures for meaningful event ordering/failure cases and a
blind gameplay acceptance checklist. Document unavailable timing/position data
instead of inferring it. Ship menu controls/descriptions and per-feature opt-ins
with persistent volume/binding settings. Gameplay validation stays under the
user's explicit authorization.
