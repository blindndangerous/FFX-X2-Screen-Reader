# FFX current memory — December 26

[Current hand-merges and FFX-2 development](Docs/plan.md#prs-49-through-73-and-ffx-2-development)
records the integrated FFX fixes and owner-approved Bevelle ride assistance
from #66. FFX settings open from the title, interactive field and supported
menus. #72 is closed. #75 adopts the mouse-only startup fix, with offline
startup checks passed and #69 desktop confirmation pending. FFX-2 main story
and Last Mission are full public release targets. The
separately staged #68 foundation supplies startup and mode identity for
mode-specific readers. [The #74 hand-merge](Docs/plan.md#december28-ffx-2-title-and-menu-hand-merge)
adds opt-in title and main-story menu speech with context-owned F11 repeat.
Local gameplay confirmation is pending.

The [keyboard follow-up to #75](Docs/features/runtime/index.md#startup-without-a-raw-keyboard)
uses the game's own window events when the local raw keyboard is absent.
It preserves short taps for PInput and clears them on focus loss and loads.
Real FFX and FFX-2 software-keyboard confirmation is pending.

[Field camera cues](Docs/features/navigation/index.md) use the cut's own
speech request outside a route. Movement can cancel an earlier observation
without silencing a subsequent camera change.

[Besaid destination filtering](Docs/plan.md#december17-besaid-destination-filter)
uses native progression gates only with Hide unreachable destinations enabled.
Retained scene, list and collision checks passed. The
[1.0.4 payload refresh](Docs/release.md#release-104-refresh--december-17-2026)
is published. The game is uninstalled and gameplay confirmation remains pending.

[Interaction walks](Docs/features/navigation/index.md#movement) count progress
per waypoint. A blocked talk route can be rebuilt once against the same owned
target. Arrival speech waits for native facing. Macalania sphere walks use the
scripted socket face and the live pedestal clearance. Control loss speaks its
reason. The guide projects socket faces through the camera and announces
bridge restoration from the observed flag change. A held push walks back
to the Macalania stand after an outward coast. The correction can reuse
the spoken arrival and hand control to the push without a cancellation.

[Auto walk](Docs/features/navigation/index.md#movement) starts from the approved
leg and withholds steering during overlapping updates. Macalania distinguishes
push input from native motion. Early release cancels assistance with retry
instructions. Release after launch preserves completion speech.

The fork uses upstream's [1.0.4 release numbering](Docs/release.md) and
reviewed FFX behavior. Its additional navigation and field input behavior
is documented in [Controls](Docs/controls.md). The fork keeps the target
filter and field digit reader outside upstream's accepted scope. A label
alone cannot establish reveal state. The active guide target stays listed.
The [navigation integration](Docs/features/navigation/index.md) preserves
in-flight reachability scans through idle contact motion and corrects late
coast before confirming arrival. Macalania and Djose walks accept a reached
push stand even if an earlier detour waypoint is still pending.
The guide owns F9 through F11 while the
first field snapshot is pending. Macalania's lower treasure recess uses the
socket value for insertion and a separate flag for the reveal. Esc retains
confirmed Resume focus across a load only if the same menu and movie survive.
The [FFX follow-ups](Docs/plan.md#ffx-follow-ups) cover password rejection,
Escape opening and closing, and the shared Auto walk and pedestal stop rules.
Successful transfers and destination changes release the walk silently.
Backslash still announces cancellation. Confirmed battle takes precedence
over simultaneous dialogue. Escape close and empty-password cue help now
cover English, French, Spanish and German.

Round 40 extended the [Escape and movement checks](Docs/plan.md#ffx-follow-ups)
to same-movie submenu closure, hidden Resume focus and ordinary exit crossings.
The [navigation worker](Docs/features/navigation/index.md) names both saved
keyboard bindings for held pushes. A stalled Kilika or Besaid approach
explains the failure and gives the manual push side. The reported Kilika
step 12 input stop remains unattributed. Keep manual cancellation intact
pending device evidence.

Round 41's [navigation follow-ups](Docs/plan.md#ffx-follow-ups) cover
exit callbacks before the map request, Kilika doorway aliases, movement
feedback after cancellation and contact, and Macalania launch directions.
A refused walk now releases armed pedestal consent. The original silent
start did not log the failed guard. Check the cold request in gameplay.

Rounds 44 to 47 left repeated Left presses silent at the Djose Temple
wall and courtyard ledge. The [movement cue](Docs/features/navigation/index.md)
now uses player slide calls at Installed RVA `43E180` inside `43D3B0`.
Round 48c recorded successful re-presses and quick rolls. A new vertex
pair on the same wall repeated the cue. Native contact now follows
adjacent bends through 45 degrees and confirms a long diagonal lift on
the next input sample. A lingering push bit needs a displacement change
before actor fallback applies. The [live checks](Docs/plan.md#ffx-follow-ups)
still need the curved holds, release skew and a genuine four-hit corner.

Round 47 also gave three navigation findings. An Auto walk start now
waits up to eight native input updates when its leg read overlaps a
publication or observation, and logs the guard that held or refused it.
The resume after a stray pedestal touch starts or stops at once instead.
A plain route steps back to a leg it overran at a turn sharper than 90
degrees, which is the Macalania ramp foot stall. It does so only when
the last movement went against the new leg. The Bevelle entrance
launch retires the route to its pedestal. Round 48c recorded Kilika and
Macalania arrivals and a Bevelle launch on the second request. The first
request hit a pending observation after arming. The matching automatic
entrance now waits within the same bound without another approach request.
The [navigation notes](Docs/features/navigation/index.md) hold the rules.

The [Bevelle entrance walk](Docs/features/navigation/index.md) crosses
W39 without a held push key. Rotating rail arrows no longer cancel it.
Offline checks cover phase changes and a real node change. Verify the
entrance from step 1 separately from the optional call at step 13.
The same navigation checks cover a held Macalania correction after
arrival. Listen for a single stand announcement before the east push.
Both Kilika recess 1 approaches now use precision steering around the
live pedestal. The two-resume limit is unchanged. Verify the walks
after taking the Glyph Sphere and after inserting the Kilika Sphere.

The round 48 development proxy and launcher built without warnings.
Its full offline x86 suite passed with 323 PASS lines and no failures
or skips. The synthetic native slide case and both displacement reader
profiles passed. Both profiles used the 371-byte Steam battle HP replay.
The 263-byte reference replay was unavailable. Gameplay verification is pending.

Kilika keeps automatic walk retries and the native push handoff quiet.
The [approach fixture](src/native/tests/pedestal_walk_fixture.cpp) checks
stop speech separately for deliberate cancellation and player input.

[Title menu inactivity](Docs/features/menus/index.md#escape-and-title)
resets through the native idle counter while F8 owns the title menu.
Closing F8 allows the demo to start after normal inactivity.

## Upstream review and release history

[PRs #34 through #47 and 1.0.4](Docs/plan.md#december15-hand-merges-and-version-104)
record the hand-merges, including the partial #43 and #45 adoptions. PR #44
passed exact-route and timing comparisons on two retained large floors.
[Release 1.0.4](Docs/release.md#release-104--december-16-2026) is published
as GitHub Latest. The ZIP passed exact-package scans, synthetic installs and
public download verification. The game is uninstalled and the integrated
build awaits gameplay confirmation.

[Pull request review hold](Docs/plan.md#november24-pull-request-review-hold).
Review each PR with the user, record the decision, and close it when work on
it is complete. The game is uninstalled and deployment is on hold for this
review session. The approved
[clean-checkout build and Windows CI](Docs/release.md#developer-build-and-ci)
is integrated. PR #3 closed after successful CI. The review hold still applies
outside specific approvals.
The approved [PR #4 hand-merge](Docs/plan.md#november24-pull-request-review-hold)
uses native Items opening and cancellation events. Blank cells, popup focus
and optional field indexing pass offline. PRs #1 through #4 are closed.
[PR #5](Docs/plan.md#november24-pull-request-review-hold) is integrated across
settings, Windows messages, Japanese punctuation, keyboard release ownership,
stale controller frames, hooks, reset retry and guarded reads. Reset retry is
event-driven and page checks preserve memory protections. The focused offline
suites pass. The owner requires accepted PRs to finish their fixes before
verified landing and closure.
[PR #6](Docs/plan.md#november24-pull-request-review-hold) integrates only the
setup keyboard shortcut and dialog text fixes. The owner retained the existing
[installer cleanup policy](Docs/windows_installer_20261007.md#current-migration-behavior).
The subsequent [mod safe list](Docs/windows_installer_20261007.md#mod-safe-list)
lets players keep selected DLL and ASI paths across setup runs. Cleanup still
applies by default.
[GitHub-only setup](Docs/windows_installer_20261007.md#github-updates) uses
the stable release payload ZIP and the selected folder's safe list. The
reusable setup EXE carries stock inventories only. Fresh installs fetch the
full payload and README. An installed version that matches GitHub checks
metadata only. Synthetic install, upgrade and repeat checks passed.
[Release 1.0.3](Docs/release.md#release-103--november-30-2026) published the
reusable setup and first online ZIP. GitHub Windows checks, exact-file scans,
public download verification and the production updater probe passed.
[PR #7](Docs/plan.md#november24-pull-request-review-hold) hand-merges Auto walk
feedback, destination browsing and field cues. Control and route updates use
native events, a one-update facing handoff and complete observations. Future PR
timing fixes follow the native-event requirement in AGENTS.md. Focused offline
checks pass. Gameplay remains pending.
[PR #8](Docs/plan.md#november24-pull-request-review-hold) adapts verified sphere
undo cues for Besaid and the Kilika and Djose entrances. All six manual trial
guides have offline regression coverage. Other sphere transfers still require
exact script evidence before they can drive automatic guide rollback.
[PR #9](Docs/plan.md#november24-pull-request-review-hold) uses the accepted
native targeting command for party HP and MP previews, including across
equipment, Change and new-turn transitions. Gameplay remains pending.
[PR #10](Docs/plan.md#november24-pull-request-review-hold) scopes the temporary
developer warp flag to the native action. Checked reads and active-controller
ownership protect unrelated bits. Offline checks pass. Gameplay remains pending.
[PR #11](Docs/plan.md#november24-pull-request-review-hold) adds localized
greyed-out field labels and a saved, default-Off Unavailable cue for verified
menu rejections. The follow-up reads greyed-out battle rows from the existing
native draw result.
[PR #12](Docs/plan.md#november24-pull-request-review-hold) retires the old
Frida runtime and 0.5 setup scripts. The native build shortcut, retained
offline tools and full debugging record remain available. The
[contributor guide](CONTRIBUTING.md) links the current build and setup decisions.
[PR #13](Docs/plan.md#november24-pull-request-review-hold) adds localized Sphere
Grid movement costs and inline unavailable speech, skips empty-node Autodetail
and adds an independent node-number setting. F6 guidance keeps the required
number. Local gameplay remains pending.
[PR #14](Docs/plan.md#november24-pull-request-review-hold) adds localized
Shift+Slash help for the frontmost screen and an F8 Help row. The shortcut
respects the keyboard layout and native bindings. Local gameplay remains pending.
[PR #15](Docs/plan.md#november24-pull-request-review-hold) adds localized,
visibility-qualified battle target ailments and the drawn Doom counter. The
native party HUD uses a separate status page from its HP and MP numbers.
[PR #16](Docs/plan.md#november24-pull-request-review-hold) adds a binding-safe
plain L repeat shortcut, including in open mod menus. Localized Help advertises
it when available.
[PR #17](Docs/plan.md#november24-pull-request-review-hold) extends native-state
Cloister progress and integrates the Djose approach, Bevelle and Zanarkand
sphere target, and F8 guide fixes. The guide and navigation list share type-only
chest labels and avoid announcing future socket uses in the destination list.
[PR #19](Docs/plan.md#november24-pull-request-review-hold) rearms the Thunder
Plains warning and Auto dodge at the next native tick-zero opening. A
same-count miss replay passes in both retained maps.
[PRs #21 through #30](Docs/plan.md#november30-approved-hand-merges) were
approved for hand-merge with the existing native-event and visible-information
rules. The review record links the landing commits and each acceptance decision.
[PRs #31 through #33](Docs/plan.md#november30-additional-hand-merges) stage
puzzle generator output, preserve Escape's Resume speech on native opening,
and name the two verified Via Purifico exits. PR #21's separate Steam HP
artifact remains an offline replay input only.

[Airship Proceed? choices](Docs/plan.md#november24-airship-proceed-confirmation)
are fixed in [PR #20](https://github.com/bladestorm360/FFX-X2-Screen-Reader/pull/20).
Merge `71caf7b` is verified on `master`. The former overlay case fails on the
baseline and 487 focused offline checks pass with the fix. The contributor
reported gameplay success. The game is absent locally. Free Search list reports
are separate.

The FFX workspace now lives under the shared C-drive development tree. The
[path migration](Docs/plan.md#november24-workspace-path-migration) covers current
checked-in paths, installer tests, offline extraction tools and the Frida
launcher. See [path configuration](Docs/features/repository_content_20261020.md#configuration-and-guard-behavior)
for overrides. Historical artifacts and their recorded paths remain as evidence.

The [navigation catalog rebuild](Docs/gameArchitecture.md#rebuilding-the-navigation-catalog)
uses `FFX_EVIDENCE_ROOT` and `FFX_DATA_PARSER`. Regenerate the 3,192 static
targets and model catalog together. Offline discovery compares their bytes
and checks the external audit. Live actor names still take precedence.

November 17, step 4. Zanarkand guide Path can submit a requested walk around
qualified active floor rectangles. A changed or unavailable panel observation
stops steering. Touching only the chosen panel counts as arrival. From rest,
steering checks clearance for a two-frame pulse. For ffx-s4, unchanged W38 and
W57–W83 script runs preserve the captured panel revision. Native movement stays
fenced during each run. Diagnostics count W38 and each panel separately and group
other callers. The first-visit walk remains pending. See the
[cloister record](Docs/features/puzzles/index.md#cloisters).

November 17 r28 follow-up. Guide Path describes the Bevelle entrance. Backslash
with Auto walk enabled starts the cued crossing. A repeat reports progress.
Only a completed direct collection in the same epoch and script allocation
can skip the W16:8 reward at W54:6's original request.

November 17 r27 review. Bevelle direct collection respects field control and
the physical W54 caller's progression. W38 boarding tracks the verified stop
and input band. W43 and rail-message speech use qualified, fresh observations.
Besaid Path refreshes after dialogue closes. Macalania manual pushes use motion
and destination phases. Zanarkand floor Path gives manual directions. The
build and native suite exited 0 with 155 PASS lines and four evidence skips.
Strict replay passed 724 checks across 49 events with zero XFAIL. Python
discovery passed 15 tests with one archive class skipped. See the
[cloister record](Docs/features/puzzles/index.md#cloisters) for offline limits
and the nonvisual gameplay procedure.

November17 Bevelle G and Besaid message repair. Chest collection records the
reward. The guide waits for native ascent evidence before offering the final
platform. At earlier stops, Expected and Path use the entrance pedestal, the
current boarding position or the rail Confirm prompt. Besaid's visible result
message owns the guide until it closes. Strict replay passes 620 checks across
45 events with no XFAIL. The full native suite and no-deploy build both exited 0.
The suite recorded 123 PASS lines plus proxy forwarding and four evidence skips.
Collision traversal, input and audible speech still
require gameplay confirmation. See the [cloister record](Docs/features/puzzles/index.md#cloisters).

November17 sequence replay tests link the unchanged production guide and owned
observation helpers. Six streams cover entrance/on-rail collection, W70/W69 reset
and seven-panel recovery, one-message close, coalescing/late activation and missed
rail departure/new room epoch. Narrow XFAILs retain Bevelle G (including its
upper-rail variant) and expose existing Besaid message action/path conflicts.
Geometry checks establish coarse level prerequisites only; native rewards,
input consumption, physical traversal and audible output remain unverified.
See [the puzzle record](Docs/features/puzzles/index.md#cloisters) and
`.local/sequence-replay-verification.json`. Existing uncommitted fixes remain;
no production edit, commit, deployment, game input or scratchpad script edit.
Final native suite and no-deploy build exit exactly 0: 123 PASS records plus
proxy forwarding, five XFAIL assertions and four retained-evidence skips.
The new host checks 38 events with 543 assertions; strict mode exits 1 on the
five known failures. All 25 other pre-existing changed files are byte-identical.

November17 puzzle generator protection: the user confirmed the original design
archives, ATEL tables and FFXDataParser inputs are no longer retained. Existing
native data is the maintained authority. All three puzzle generators now refuse
differing in-place headers/includes unless `--overwrite-maintained` is explicit;
`--output-dir` allows separate output. Eight evidence-free guard tests run in the
full native suite. Regenerate-and-diff is intentionally skipped. Prior Bevelle
and Zanarkand changes remain intact; data-file changes are banner comments only.
See [the puzzle record](Docs/features/puzzles/index.md#cloisters) and
`.local/regen-guard-verification.json` for the verification receipt. No commit,
deployment or game interaction in this task.

November17 r25 Zanarkand floor-guide repair: native pattern 2 needs seven
successes, not all ten alternative panel rows. The generator blocked its two-slot
70/74/79 group after one; pattern 4 had the same defect in both groups. Corrected
conjunctive guards capture second slots 0x26/28 (18/32 guide bindings). Current
interaction facts replace visited receipts; reset entries, equal-count resets,
stale completed steps and first-pedestal prerequisites have focused coverage.
F2 is warning-only: auto walk still crosses active panels and can reset patterns;
no-progress stops and safe avoidance remain unverified. Owned diagnostics report
completion observations, count drops, quotas, channels and data age, not lossless
event history. Existing Bevelle/Macalania changes are preserved. No commit,
deployment, game interaction or Tester Logs access. Eleven fail-before/pass-after
groups and a 1,197-case retained-script audit support the repair. Full native
suite exits 0: 121 PASS records plus proxy forwarding, four unchanged evidence
skips and no failures. No-deploy build exits 0; no new warning category. Source
hashes are unchanged through both final gates. Full-suite/build receipt: `.local/zanarkand-r25-verification.json`. See the maintained
[guide record](Docs/features/puzzles/index.md#cloisters) for rules, offline limits
and the prioritized later nonvisual procedure. Live audio/timing remain unverified.

November17 r25 Bevelle repair: direct W16:8 collection omitted its normal
W54:6 caller's Common005D control restore. Only that utility contract now opts
into native restoration at its exact final RET, before next-signal dispatch,
with controller/entry/signal/chunk/epoch/allocation/native-owner guards. The
other five retained chest continuations already restore control themselves.
Bevelle entrance wording describes automatic crossing; Macalania manual push
and Besaid/Kilika walk-consent advice remain. Exact armed W39:6 entrance launch
retires its stale walking route before the ride. Junction cue design/timing
and all earlier guide changes are preserved.
Final full native suite exits 0: 110 PASS records plus proxy forwarding, four
unchanged evidence skips, no failures. No-deploy build exits 0; warning categories
match r24. The new production-hook fixture passes 34 checks; A/B/C each failed
before repair. An initial full run is superseded because the new test stub
crashed on a null signal and its runner missed a negative exit code; both test
defects were corrected before the final full rerun. Production/build inputs
were unchanged. Receipts: `.local/bevelle-r25-{full-tests,build,script-audit}.log`,
`.local/bevelle-r25-verification.json`. No commit, deployment, game interaction
or Tester Logs access. Actual native restoration during rail motion and audible
recovery remain unverified. See the [maintained guide record](Docs/features/puzzles/index.md#cloisters)
for the repair contract and prioritized entrance/on-rail collection procedure.

November17 r24 Bevelle/Macalania follow-up: preserved the uncommitted entrance,
treasure and rail-stop fixes. Rail Confirm now names the copied inverse-remap
binding (default C, distinct from push X); step/path and proactive speech agree.
The existing GuideCompleted refresh announces active Bevelle window openings
and arrow changes once per observed phase, rejecting timing snapshots older
than 100 ms. Removed the old post-acceptance variable-write cue. W22's added
phase keeps the combined bounded capture at 30/32 rows. Original script phases
last 12 ticks (nominal 0.4 s at 30 ticks/s); spatial junction windows have no fixed
countdown. W43 accepts held Confirm in either phase; the reported delayed miss
cannot be assigned an exact cause offline. Native input/timing is unchanged.
Shared pedestal hints require push key plus direction for non-assisted controls;
the active Macalania guide observes manual phase-99 motion and destination/control
return for start/completion speech, excluding reset motion and armed assistance.
Final full native suite: exit 0, 109 PASS records plus proxy forwarding, four
unchanged evidence skips, zero failures. Final no-deploy build: exit 0, warning
categories unchanged. Receipts: `.local/bevelle-r24-final-{full-tests,build}.log`,
`.local/bevelle-r24-verification.json`; final source hashes unchanged through both.
No commit, deployment, game interaction or Tester Logs access. Live audible
timing remains unverified. See the [maintained guide record](Docs/features/puzzles/index.md#cloisters)
for timing evidence, limitations and the consolidated nonvisual test procedure.

November17 live rail-stop follow-up: the user reports the entrance-completion
fix passes, but visible prompt wording and later junction waits fail. Current
source now recognizes nearby enabled W40-W51 rail regions with clear accepted-
input latches, handles the rail-owned message, and names Confirm/arrow timing.
The upper second junction reads its copied phase to distinguish left/source
from right/power recess. Query-only diagnostics include W40/W39 and are capped
at one line/second. Both reported fixtures fail before and pass after; all
original entrance/treasure fixes remain. Native capture/live timing are still
unverified. See the [maintained guide record](Docs/features/puzzles/index.md#cloisters)
and `.local/bevelle-rail-*.log`; the previous repair record below is historical.
Final full suite: 107 PASS records, four retained-evidence skips, exit 0.
Final no-deploy build: exit 0; existing warning categories only.
No commit, deployment, PR or game interaction in this follow-up.

November17 Bevelle entrance-guide repair: route-specific `done()` accepts any
nonzero rail node after the entrance push, preserving fresh node 0. The actual
owned-guide fixture fails before the fix on 0-to-19 without observing 1 and
passes afterward; optional chest checkpoint recovery needs no logic change.
Later same-task rail-stop follow-up: W39 keeps control disabled while W15 waits
for W40's direction-confirm input. Its copied enabled callback now permits guide
progress and configured-input speech at that prompt, preserving real settling
guards. A newly observed treasure bit also recognizes console collection without
the normal route's 0x26 flag; an old saved bit alone still cannot skip the room.
The production fixture reproduces the disabled-control failure and passes after
the correction, including repeat queries, path advice and chest recovery.
Full native suite exits 0: 103 PASS records, 4 retained-evidence skips and no
failures. No-deploy build exits 0; existing suite/build warning codes match the
prior merge runs. Initial receipts: `.local/bevelle-{red,green,full-tests,build}.log`;
latest follow-up: `.local/bevelle-stop-{red,green,full-tests,build}.log`.
See the [puzzle guide record](Docs/features/puzzles/index.md#cloisters) for
script evidence and the later gameplay procedure. No deployment or commit;
gameplay/speech remains unverified.

November16 mergecheck integration: working files resolve all six conflicts between
detached `3e7aa54` and `feat/mod-toggle` `31844f4`. Both guide fallback and pending
guide requests remain; navigation keeps pressure-episode suppression and worker
failure/recovery packets. The controlled message-mode callback retains the raw
`0x46C840` guard. Kilika diagnostics and the `4245b9d` load-popup revision fix remain.
New toggle fixtures include pre-main dialog suppression. The runner has one
evidence-gated navigation-service block with the swimming implementation linked.
Navigation query/capture entry points reject Off before speech or native reads;
a focused regression failed before the guard and passes in the final suite.
No-deploy build exits 0. Full native suite exits 0: 101 PASS records plus proxy
forwarding, 4 evidence SKIPs, 0 failures. Separate ATEL run exits 0 with 2 PASS
records. Missing evidence: archived reader body, collision replay body, Kilika
floor inputs and utility maps. Actual game speech/timing remains unverified.
Receipts: `.local/merge-build.log`, `.local/merge-tests.log`,
`.local/merge-atel-tests.log`, `.local/merge-verification.json`.
Merge committed as `ff72657` (Codex's sandbox could not write the worktree's
Git metadata, so Claude staged and committed it). No push. Luna performed a read-only fixture/runner path audit; the parent
reviewed its findings, made all edits and ran verification. No delegated issues
remain. See the [runtime integration record](Docs/features/runtime/index.md#mergecheck-integration--november16).

November16 current-area toggle repair is offline verified, uncommitted on
`feat/mod-toggle` at base `41cef74`. The user reports Load-dialog Off/On now
works, but field helpers fail after enabling in Besaid Great Hall. The supplied
log had restarted at 18:56:44 when read; the earlier reported sequence was absent.
No deployment, commit, game control/probe or Tester Logs access.

Cause: toggles advanced the allocation lifetime floor, Off hid native ATEL
receipts, and resource-worker cleanup could reclaim still-live prepared banks.
All hooks previously skipped allocation/free observation while Off. Native
capture failure then latched its one waiting message; F9/F11 context gates also
rejected requests without a ready trial identity. Resource lifetime observers
and native load scopes now stay active while Off, with bounded native capture
and worker decoding. Frees/replacements still retire exact serials. Speech,
commands, movement and navigation snapshots retain generation cancellation;
current-area field/puzzle state is recaptured after enable without another load.
Worker failure packets report each waiting command, then one readiness notice.
Pending navigation admits keyboard guide requests; ordinary ready-field key
handback and supported-guide-only controller availability remain intact.

Focused fixtures reproduced receipt loss, skipped Off lifetime/load callbacks,
the silent second query and blocked F9. Current-area navigation/guide, area load
while Off, address reuse, cache pressure, worker cleanup and readiness recovery
have targeted coverage. No-deploy build exits 0; full native suite exits 0 with
91 PASS records / 3 SKIP / 0 failures (prior 86/3). Separate ATEL resource fixture
passes, including zero native heap operations and zero worker engine reads. Resume fixture 17
checks and hook ABI 11000 mixed calls pass. Warm same-area toggle through first
navigation output measured 19.004 ms in controlled fixture scheduling; cold
copied pipeline 15.794 ms. Actual game timing and audible NVDA remain unverified.
Warnings: C4244 conversion, C4459 shadow declarations and suite D9026 remain.
Skips: archived reader body, collision replay body and utility maps evidence
are absent. Receipts use
`build/field-toggle-*.log`. Follow the updated
[runtime contract and prioritized test procedure](Docs/features/runtime/index.md#whole-mod-toggle--november16).
The earlier fresh-area-load limitation below is superseded by this repair.

November16 toggle speech follow-up is offline verified, uncommitted on
`feat/mod-toggle` at `43bd042`. Claude's injected-key allowance in
`src/native/mod_toggle.cpp:19` is preserved. The user's supplied 18:29 session
log was read; no deployment, commit, game launch/control or Tester Logs access.
Toggle feedback used a reserved path that discarded `interrupt=true` and
logged neither its text nor its backend result. Generation/Off gates did not
reject that path in the real speech-worker fixture; the exact original live
Off loss remains unproven. Both confirmations now interrupt and log backend
acceptance. Automatic resume lines queue until the next input, fixing the
one-line protection that let Yes interrupt On. Resume requires a valid field
before announcing its map; navigation capture excludes title/save-load room23.
Fresh Yes/No callbacks read unchanged focus or focus changed while Off.

Requested no-deploy build exits0. Full `src/native/tests/run_tests.bat` exits0:
86 PASS records /3 SKIP /0 failures (prior84/3). Menu fixture414 checks;
new native-owner resume fixture15 checks. Speech fixtures cover exact feedback
interruption, multiple resume lines, input restoring interruption, Off capture/API
rejection, delayed Off-generation results, full queues and cleared repeat history.
Red fixtures reproduced feedback interruption, false map arrival and false
title navigation failure before their fixes. Existing Kilika C4244, fixture
shadow and D9026 warnings remain. Skips: archived reader body, collision replay
body and utility maps evidence are absent. Receipts: `build/toggle-build.log`,
`build/toggle-suite.log`, `build/toggle-*-red.log`; final runtime sequence in
`build/toggle-tests/runtime_test.log`. Real NVDA audio remains unverified;
ATEL helpers still need a fresh observed resource load after enable.
See the updated [runtime contract and prioritized dialog test](Docs/features/runtime/index.md#whole-mod-toggle--november16).

Earlier implementation checkpoint:

November16 whole-mod toggle is implemented, uncommitted in `feat/mod-toggle`
(`ffx-wt-modtoggle`; base `0d7166e`). Ctrl+Shift+F12 toggles the default-On mod
using one flag, persistent hooks, native-owner cancellation/key handback and
fresh state arrival. FFX-2 gets the shared toggle listener, not screen reading.
The standard native suite exits0:84 PASS /3 SKIP (baseline81/3); separate ATEL
and hook-threading fixtures pass, including full stale receipt recovery and
controller/speech-pressure replay prevention. Final no-deploy build exits0;
the final three input fixtures pass after the held-key rearm repair. Existing
Kilika C4244 and fixture shadow warnings remain. Full changed-file/gate locations
and receipts: `build/modtoggle-report.txt` (local artifact).
ATEL-dependent helpers need a fresh observed resource load after re-enable;
live gameplay, physical key/audio response and FFX-2 remain unverified. No
commit, deployment, game/probe or Tester Logs access. See the
[architecture, exact recovery limit and prioritized gameplay procedure](Docs/features/runtime/index.md#whole-mod-toggle--november16).

November16 late-session floor/guide/fixture follow-up on detached `0ba4a49`.
The user confirms that this deployed revision's homing and one-cue push speech
work. Exact read-only extraction of `klyt/klyt10/bin/mapout.vpa` reproduces the
273.708-unit stair route and 0.129274 first-gap fraction. The native completion
opens group 53 and blocks group 55; no supported floor joins Y -10 to Y +10 at
the pedestal. The user clarified that nobody crossed directly. Routing and
all drop checks remain unchanged. The retained diagnostic classifies these
long approaches as informational height changes, retaining the full gap data.
Shift+F11 outside trials now says "No puzzle guide for this area." Manual
navigation requests before observation startup also explain unavailable data.
All 92 fixture entry sources embed pre-main process-local error-mode, CRT-abort
and WER no-UI suppression. The service fixture's unmapped message-mode getter
jumped to raw 0x46C840; the old adapter reproduces an access violation there.
Its controlled callback/window adapters and current semantic endpoints are
repaired; the default suite now includes it. Five deliberate hidden failures
verify suppression independently of runner inheritance, including CRT assertions.
Final no-deploy build and full native suite both exit 0: 96 PASS groups plus
proxy forwarding; three missing-evidence skips (readers, reachability, utilities).
The Windows `small` macro collision was also repaired. Full receipts are in
`.local/three-verification.json` and the linked record. No deployment, commit,
game control, probe, packaging or Tester Logs access. See the [root causes, final verification,
changed locations and prioritized nonvisual procedure](Docs/features/navigation/kilika_floor_guide_fixtures_20261116.md).

November16 Kilika detour/speech follow-up on detached `b3d6d9d`, using the user's
19:38–19:40 live log from `4245b9d`: the long step-16 route remains unexplained.
Retained event data lacks the actual collision floor; the synthetic inactive-
pedestal/reset-obstacle retirement fixtures pass. No speculative route change.
Requested routes now emit bounded owned-worker diagnostics when length exceeds
twice direct distance or direct distance plus six units: request/data age,
start/destination/waypoints, floor components, effective/copied obstacle and
live/inactive/reset sources, endpoint eligibility and straight-line blockers.
Automatic push arrival and turn-help producers caused redundant speech. Matching
owned automatic sessions now suppress arrival/camera prose, speak direction
once per leg and retain the existing completion. Interrupted-plan renumbering
also preserves the spoken-leg state; manual help remains. Final no-deploy build
and full native suite exit 0: 90 PASS groups plus proxy forwarding, three existing
missing-evidence SKIPs (readers, reachability, utilities). All 384 arrival-ramp
and 96 pedestal-ramp cases pass. Existing C4244/C4456/D9026 warnings remain.
Diagnostic-only maximum measured cost: 47.445 ms on a synthetic 32,767-triangle
floor; short-route maximum 0.001 ms. Full live latency/audio remain unverified.
Receipts: `.local/detour-verification.json`, `.local/detour-build-final.log`,
`.local/detour-tests-final.log`, `.local/detour-benchmark.log`. Luna supplied one
read-only retained-data locator; Sol owns all edits/review/verification.
No deployment, commit, game control/probe or Tester Logs access. See the
[cause, changed locations, limits and prioritized nonvisual procedure](Docs/features/navigation/index.md#kilika-detour-diagnostics-and-automatic-push-speech--november16).

November16 late-run arrival follow-up on detached `4245b9d`: the user's supplied
Entry door/Fire chamber log confirms failure after the 300–333ms settling phase;
it does not reveal the preceding homing duration or exit branch. The original
walker fails a corrected cold native-ramp fixture starting 4.5 units outside:
33ms frames, 10 units/second, one-frame input latency, Z=16.996 at 3333ms where
the zone begins at Z=17. Its fixed 3000ms cutoff and original-endpoint steering
are replaced by a cached worker correction to the nearest reachable zone point,
actual-membership settling, a 3000ms no-progress deadline and a 15000ms safety
cap. Outside-zone failures now capture geometry, nearest-point validity,
distance, homing/total/no-progress timing and exit reason through owned logging.
The 384-case ramp matrix and disconnected-floor failure case pass; longest
synthetic success 4059ms. Final no-deploy build and full native suite exit 0:
90 PASS groups plus proxy forwarding, 3 existing missing-evidence SKIPs
(readers, reachability, utilities). Existing C4244/C4456/D9026 warnings remain.
Receipts: `.local/homing-verification.json`, `.local/homing-build-final.log`,
`.local/homing-tests-final.log`, `.local/homing-baseline-result.log`. Gameplay and
audible output remain unverified. No deployment, commit, game control/probe or
Tester Logs access. See the [cause, limits and prioritized nonvisual procedure](Docs/features/navigation/index.md#kilika-arrival-homing-follow-up--november16).

November16 evening-run repair on `e79200a`: step22 now names the actual worker37
row, `Exit 1 to Kilika - Antechamber`. Step21 requires both the retained0x63=3
milestone and an empty0x62 recess, and returns after reinsertion. Ordinary
arrival requires actual zone membership, permits safe correction past a distant
pedestal keep-out, and allows3000ms correction plus final settling. Popup revisions
reject obsolete Yes/No returns and their duplicate loading Autodetail. No-deploy
build/full native suite exit0:90 PASS groups plus proxy forwarding,3 existing
missing-evidence SKIPs (readers, reachability, utilities). All96 arrival cases
and407 menu checks pass; longest synthetic success2970ms, blocked recovery3366ms.
Existing C4244/C4456/D9026 warnings remain. Receipts: `.local/kilika-build-final.log`,
`.local/kilika-tests-final.log`, `.local/kilika-verification.json`. Gameplay and
audible speech remain unverified.
Step19's initial long detour remains unresolved: inactive-pedestal retirement
passes, and the later `9 southwest` was camera-cut speech, not a replan. Missing
live floor/route geometry prevents proving whether the original detour was needed.
The supplied log rotated during work; its matching archive was recovered and
preserved under `%TEMP%/ffx-kilika-e79200a/original-session.log`. No deployment,
commit, game control/probe or Tester Logs access. See the
[causes, limits, verification and prioritized gameplay procedure](Docs/features/navigation/index.md#kilika-evening-run-repairs--november16).

November16 visible-message hint repair on `4dc7d1d` separates native message mode
from an open TK window with a nonempty text source. Guide close-message hints
and Auto walk's message-open refusal now require that copied visible-text fact;
script/control holds without text use scene/push wait wording. Movement guards
and the existing speech producer remain unchanged. The fixture runner suppresses
Windows crash dialogs in child processes; external evidence loads also set the
error mode before possible pre-main exceptions. No-deploy build and full native
suite exit 0: 89 PASS groups plus proxy forwarding, 3 existing missing-evidence
SKIPs (readers, reachability, utilities). Regression coverage includes 192 TK
visibility cases and 32 production guide cases; the old guide branch fails.
Installer tests pass 667 assertions and UI compilation; PRISM-dependent cases
remain skipped. Existing C4244/C4456/D9026 warnings remain. Receipts:
`.local/message-build.log`, `.local/message-tests.log`,
`.local/message-installer-tests.log`, `.local/message-verification.json`.
Gameplay/rendered visibility/audible speech remain unverified. No deployment,
commit, game access or Tester Logs access occurred. See the
[cause, offline limits and prioritized procedure](Docs/features/navigation/index.md#visible-message-hints--november16).

November16 steps16–17 repair follows the user's live confirmation that `19cca78`
completes all three step15 legs and says “Pedestal push complete.” Inactive
contact pedestals no longer propagate or retain ordinary-target keep-outs.
Ordinary assisted talk routes defer arrival speech until native settling
confirms the current interaction zone. Their bounded correction uses completed
pulse/coast calibration and a 2000ms home budget; step15 retains its existing
input, timing and speech. A synthetic32-case native-ramp matrix passes with one
outcome per case, longest simulated recovery2376ms; this is not gameplay proof.
Busy notices remain latched through intermittent captures until full drain or
observation revision change. Explicit failed routes log player/native floor IDs,
components, target-zone polygons and obstacle sources on the owned worker.
Final no-deploy build and full native suite exit0:87 PASS groups,3 existing
missing-evidence SKIPs (readers, reachability, utilities). The192-case step15
route/input matrix and96-case step15 ramp matrix remain green. Final receipts:
`.local/r18-build-final.log`, `.local/r18-tests-final.log` and
`.local/r18-verification.json`. Existing C4244/C4456/D9026 warnings remain.
No commit, deployment, packaging, game or Tester Logs access occurred. See the
[cause, changed files, offline limits and prioritized procedure](Docs/features/navigation/index.md#kilika-steps-16-17-after-the-completed-push--november16).

November16 step-15 input-path investigation supersedes the prior live-success
assumptions. Retained native Installed82D180 has four 0–256 directional ramps,
32/frame with deadzone48; the old instantaneous plant missed movement retained
after reversals. Axial staging/contact now brakes and pulses through those ramps;
detours, push legs and speech remain unchanged. A bounded emission trace records
actual keys/axes, timing and both navigation/native camera-vector yaws. Camera
agreement, local walls and live consumption timing remain unverified; staging
has no facing-angle gate. The corrected fixture fails against HEAD376a236 and
passes96 cold/warm ramp cases plus camera-change/cancel/restart/trace checks.
The existing192-case route/input matrix passes. Final full native suite exits0:
85 PASS groups,3 existing missing-evidence SKIPs; no-deploy build exits0.
Receipts: `.local/r17-tests-final.log`, `.local/r17-build-final.log`. Existing
C4244/C4456/D9026 warnings remain. Independent Sol review findings are repaired
and tested; no further runtime defect was found. No commit, deployment or game
access occurred or is authorized. See the
[input-path evidence, limits and prioritized procedure](Docs/features/navigation/index.md#kilika-step-15-native-input-ramp-repair--november16).

November16 step-15 redesign supersedes the failed live waypoint-hold repair.
The radial entry now leads into an axial staging suffix; the per-frame walker
owns staging/contact handoff and releases movement in the transition tick.
Missed intermediate holds and stopped approaches request bounded silent replans.
Progress and diagnostics use the effective steering target. Both supplied live
traces pass the combined real-session/walker fixture with a frozen worker leg,
17 ms native ticks and a 10-units/second synthetic plant. The final no-deploy
build and full native suite exit 0: 85 PASS groups and 3 existing missing-evidence
SKIP groups. The 192-case production route/input matrix and moving-target
progress regression pass. Receipts: `.local/r16-build-final.log` and
`.local/r16-tests-final.log`. Existing C4244 compiler and C4456/D9026 harness
warnings remain. Gameplay and audible speech remain unverified.
No commit, deployment, packaging or game access is authorized. See the
[current cause, design and prioritized procedure](Docs/features/navigation/index.md#kilika-step-15-native-staging-handoff--november16).

The following step-15 entries retain historical offline results; their live
failures and superseding implementation are recorded above.

Latest November16 step-15 live-staging follow-up reproduces skipped intermediate
waypoint observations and digital-stride reversals at the supplied reset/loop
coordinates. Native input now holds reached intermediate push waypoints, while
outside staging and final correction share a one-unit alignment and a wider
outside radial band. Native contact claims, push legs and speech are unchanged.
The 192-case route/input matrix and final full native suite pass: 84 PASS groups,
3 missing-evidence SKIP groups, exit 0. The documented installer suite passes
667 assertions and UI compilation, with PRISM-dependent cases skipped. The final
no-deploy build exits 0; existing compiler/harness warnings remain. Receipts:
`.local/r15-tests-final.log`, `.local/r15-installer-tests.log` and
`.local/r15-build-final.log`. Sol review found no actionable defect. Gameplay,
actual native movement timing and audible output remain unverified.
No commit, deployment or game access occurred or is authorized. See the
[cause, evidence and current gameplay procedure](Docs/features/navigation/index.md#kilika-step-15-staging-convergence--november16).

Latest November16 orbit/south-contact follow-up adds a 30-second whole-approach
deadline, a 15-second final-contact improvement check, live-centre pairing and
rejection of delayed staging shapes after contact entry. One-second bounded
diagnostics record timing, live geometry, alignment and radius. Orbit, shifted
reset-centre and delayed-shape regressions reproduced before repair; focused
pedestal fixtures pass. Full native suite exited 0: 84 PASS groups / 3 SKIP groups;
no-deploy build exited 0. Receipts: `.contact-tests-final.log` and
`.contact-build-final.log`. Existing compiler/harness warnings remain. Actual
gameplay/contact timing and audible speech are unverified. No commit, deployment
or game access occurred or is authorized. See the [current record and prioritized gameplay
procedure](Docs/features/navigation/index.md#kilika-approach-deadline-and-live-contact-follow-up--november16).

Earlier November16 follow-up addresses the user's step-15 stall report on `0d7166e`
in the `ffx-wt-mergecheck` worktree. Final push-side steering centres before
inward contact; progress follows waypoints; the pedestal session owns silent
stall retries and one final reason. Ordinary live-pedestal clearance remains.
No commit, deployment or game access is authorized. See the
[follow-up record and prioritized gameplay procedure](Docs/features/navigation/index.md#kilika-step-15-stall-follow-up--november16).
Requested no-deploy build exited 0; full native suite exited 0: 82 PASS / 3 SKIP
(one additional PASS group over baseline). Receipts: `.kilika-build-final.log`
and `.kilika-tests-final.log`. Existing compiler warnings remain. Gameplay
completion and audible speech remain unverified.

[Release1.0.2](Docs/release.md#release102--november4) is built, guarded-deployed,
packaged and [published Latest](https://github.com/bladestorm360/FFX-X2-Screen-Reader/releases/tag/v1.0.2).
807 installer/130 final-EXE dependency/20 scan-gate
checks, actual short/long install/reinstall, final launcher/startup,26 resources,
all7 installed hashes and unchanged INI pass. Exact EXE/ZIP/embedded DLL scans
report no detection; unsigned status and unresolved old download report remain
explicit. Source7387db8/tagv1.0.2 are pushed; draft and anonymous public downloads
match local SHA2566e43b43b…e015. User explicitly approved publication with the
documented limitations. [Single ledger](Docs/plan.md#november4-release102--scope-ledger)
is complete / Closed; receipts install/release-1.0.2-20261104, especially
publication-verification.json. Prior packages/releases/Closed work are preserved.

[November4 controller puzzle guidance](Docs/features/runtime/index.md#input-and-settings)
is complete / Closed, offline verified and guarded-deployed. View/Select, release,
then L1/LB reads selected guidance like F11 in supported field puzzles. An active
saved LB mod binding keeps priority; F8 Home, ordinary native/Grid controls,
one-shot hold/drain and stale/pressure handback are preserved. Real SDL/both
native decoders, seven SDL-owner cases, actual menu predicates and input/COM
checks pass; warning-free release build, exact-payload Defender and all7 installed
hashes pass, INI unchanged. No navigation/bake changes or new UI strings/INI IDs.
Actual hardware/audio pending; previous Closed systems/source remain intact.
[Single ledger](Docs/plan.md#november4-controller-puzzle-guidance--scope-ledger);
evidence Analysis/FFX/ControllerPuzzle_20261104/verification.json. No game/probe,
Tester Logs, saves, installer/publication, remote write or delegation.

[November3 Blitzball setup/possession repair](Docs/features/puzzles/minigame_completion_20261020.md)
and [equipment capacity menu](Docs/features/menus/equipment_overflow_20261103.md)
are complete / Closed, offline verified and guarded-deployed. Blitz visibility
recognizes all24
retained setup/match variants across loaded workers. Exact match completion uses
the live W23 clock regardless of possession/current worker; PR1's foreground fix
is adapted with attribution and existing membership/lifetime guards. Capacity
reads native window7 prompts/name substitutions, effective Keep/Discard focus,
equipment and I/Autodetail. Both173-hook profiles, profile/menu/settings/shared
utility checks and warning-free release build pass; all7 scanned/staged/installed
hashes match, INI unchanged, Defender reports no detection.144 native units/38
settings have current indexed coverage. Actual gameplay/audio remains pending.
No game/probe, Tester Logs, saves, remote write, installer/publication or delegation.
[Single ledger](Docs/plan.md#november3-blitzball-setup-and-equipment-overflow--scope-ledger);
evidence Analysis/FFX/SetupOverflow_20261103. Existing Closed work is preserved.

[November2 shop description/extra-info repair](Docs/features/menus/shop_details_20261102.md)
is Closed, offline verified and guarded-deployed. I/Autodetail read selected
modifiers first, then the visible compared character. U reads only the visible
comparison pane; independent default-Off Automatically read extra info is directly
below Autodetail in F8 → Miscellaneous. Both keys still repeat in every toggle
combination. Both173-hook profiles, menu/settings/input, warning-free release
build, exact-payload Defender scan and all7 installed hashes pass; existing INI
unchanged.38 settings preserve previous37 IDs/keys. Actual gameplay/audio pending;
no game/probe, Tester Logs, personal saves, installer/publication or delegation.
[Single ledger](Docs/plan.md#november2-shop-descriptions-and-extra-information--scope-ledger);
final523-input evidence `Analysis/FFX/ShopDetails_20261102/verification.json`.

[November1 Mushroom Rock/shared route repair](Docs/features/navigation/mushroom_rock_lag_20261101.md)
is Closed, offline verified and guarded-deployed.433 map assets/327 floors,
20928 original/current visibility/654 route comparisons and both173-hook reader
profiles pass. Sampled Mushroom routes54–390ms→5–22ms; same Sea/City long medians
79–301ms→5–14ms. Warning-free release-flavor build/exact-payload Defender scan,
all7 installed/staged/scanned hashes and unchanged INI pass. Native hooks/settings
and reachability pose-cache behavior retained; actual game/frame/audible response
pending. No game/probe, personal/tester save read, Tester Logs, installer/package,
publication or delegation. [Single ledger](Docs/plan.md#november1-mushroom-rock-lag-investigation--scope-ledger);
final evidence `Analysis/FFX/MushroomRockFix_20261101/verification.json`.

[Installer security follow-up](Docs/features/distribution/security_20261024.md)
is implemented and offline verified: system-folder native DLL lookup, real
publisher metadata and mandatory exact-artifact Defender packaging gate.
Original/rebuilt EXE/ZIP/all6 embedded DLLs report no detection;807 source,
130 dependency,20 gate checks and actual89/307-character install/reinstall pass.
All26 resources/424 native inputs match deployed1.0.1; no game deployment/launch.
The reported Edge download detection remains unresolved; no threat/file name
was supplied, Edge is unavailable and trusted signing is not configured.
The1.0.1 replacement candidate stayed local; the user later explicitly approved
the hardening's distribution in1.0.2 with the report unresolved. No external
vendor-submission authorization is inferred. Original1.0.1 preserved;
candidate ZIP SHA25689efe9c345b5845803fd517c8e0015b1bbee064ced2ef26d3e62830d088336f0.
Evidence/review request: `install/defender-20261024`. No protections changed,
Tester Logs, sample uploads or publication occurred in that October24 task;
no delegation. The October23 receipt below is historical; its asset is unchanged.

[Release1.0.1](Docs/release.md#release101--october23) is built, guarded-deployed
and [published](https://github.com/bladestorm360/FFX-X2-Screen-Reader/releases/tag/v1.0.1).
Source5dc8cf6/tagv1.0.1; final installer/ZIP, draft and anonymous public downloads
match SHA256d38fdcd355f52f0de1891f765c66f24a51353aedc3b5e69d023ba54201218f52.
It includes destruction-sphere flag retention and all-eight-language launcher
navigation/settings restoration. Besaid collection is gameplay-confirmed; remote
Baaj Ruins unlock without warps and actual launcher/audio remain pending.
Zanarkand was already present in the supplied save despite a missing-sphere
report. Release excludes the console and supersedes the earlier delivery holds
below. All7 hashes/26 resources/5 ZIP files, source805/dependency130 installer
assertions and actual short/long installs pass; INI/published1.0 ZIP unchanged.
[Receipt](install/release-1.0.1-20261023/verification.json).
Luna player docs reviewed/corrected by Sol; all technical work retained by Sol.

[Launcher language/settings repair](Docs/features/distribution/launcher_languages_20261023.md)
is complete/offline verified and staged. The old English-only attachment gate
reproduces Japanese failure; all eight startup locales/seven actions and64
settings transitions pass the real-adapter/PRISM surrogate after repair.
Warning-free dev build retains console,419 prior inputs unchanged plus new label
header. Installed seven-file console payload/config/settings/1.0 ZIP unchanged;
deployment held while user tests. Real launcher confirmation pending. Approved
read-only MetaMenu.vbf evidence remains outside Git; no game launch/probe or
Tester Logs. [Receipt](install/launcher-languages-20261023/verification.json).
Exit direction behavior is left unchanged at the user's October23 request.

[Current developer console](Docs/features/runtime/console_f1_20261020.md#october23-current-development-console-delivery)
is enabled and guarded-deployed at the user's request. Default development build
is warning-free; isolated console host, both preflights and all7 installed hashes
pass. All420 prior verified source/test inputs unchanged; October22 flag repair
retained. [Receipt](install/dev-console-20261023/verification.json).
Shift+F1, `warp besaid` or `warp zanarkand`, Enter: ordinary entrance0 transitions,
no forced story/sphere setup; native destination entry scripts run normally.
Settings/1.0 ZIP unchanged; no agent game launch/probe/warp or installer rebuild.

[October22 sphere-flag follow-up](Docs/features/puzzles/destruction_flags_20261022.md)
checks Besaid first, Zanarkand second. Named Summon save still0x3E: only Besaid
missing. Auto now verifies an exact owned final chest RET and retains its Baaj
bit before completion, preserving other flags. Original1536 bytecode cases,
both native384-case matrices, both173-hook readers, warning-free build and
guarded deployment pass. All7 installed hashes verified; INI/save/1.0 ZIP
unchanged. [Receipt](install/destruction-flags-20261022/verification.json).
Historic missing-flag cause is not proven by the save. No save edits, game
launch/probe, Tester Logs or installer/publication work. Gameplay pending.

[Release1.0/current procedure](Docs/release.md): user superseded deployment and
installer holds, requests final1.0/public repo/GitHub ZIP publication following
FFPR Core. Warning-free1.0 native build guarded-deployed; all7 hashes, both image
profiles,1.0.0.0 metadata, installer source/actual dependency and short/long
install/reinstall,26 resources and exact five-file ZIP pass. Current evidence:
`install/release-1.0-20261021`. ZIP SHA256
`768c49042b3c73966a97656ed0f22973402860c908614b0b90d17ddd49a2963d`.
Settings/prior releases preserved; gameplay pending; no game launch/probe.
Publication is complete: [public Latest1.0](https://github.com/bladestorm360/FFX-X2-Screen-Reader/releases/tag/v1.0),
source625af61/tagv1.0; verified draft and anonymous downloads match the ZIP hash.
After CLI DELETE403 the user manually deleted old private ID1191559099.
Authenticated404 preceded new private ID1428963798, clean master/three tags,
all32 known removed objects404, then public visibility/publication. Physical
GitHub backup erasure is not claimed. Recovery remains outside Git in
Analysis/FFX/RepositoryCleanup_20261021. The user chose unchanged replacement
permissions; no collaborator invitations. [Evidence](Docs/features/remote_cleanup_handoff_20261020.md).
GitHub README formatting was corrected in71ac394 with short paragraphs/semantic
lists; actual published HTML verified. Packaged README/installer/ZIP/tag unchanged.
Future release
requests include commit/push/tag/draft download verification/publication; Dropbox
is historical. Luna supplied bounded1.0 player docs; Sol reviewed, corrected
wording/format and owns implementation/deployment/verification. No Astra.

Earlier implementation checkpoints below retain their initial holds; the1.0
request and deployed/package state above supersede those holds.

[HP/MP follow-up](Docs/features/battle/hp_sources_20261021.md): H and targets now
read committed native totals, replacing stale/uncapped action scratch values.
Percentages and maximum preferences preserved. Switch's effective maximum is
verified against original getters, renderer and native capacity doubling
(4618 base→9236 effective; genuine6116 current). Both173-hook profiles, real
owned status worker, warning-free release build and both image preflights pass.
Current source/payload receipt: `install/battle-hp-20261021/verification.json`.
The user's deployment hold persists; installed modules/settings/releases remain
unchanged. Installer held; fresh gameplay pending. HP work retained by Sol.

[Current speech repairs](Docs/features/battle/seymour_amount_prompts_20261021.md):
Mortiphasm elements/turning mechanics, Spare Change/Yojimbo amounts/decimal step,
native parameter prompt/Yes/No, Formation active/reserve and both learned-mode
name substitutions are implemented and offline verified in both173-hook profiles.
Warning-free release build and installed-image preflight pass. The user explicitly
holds deployment while playing; staged payload is ready, no modules replaced.
Installer remains held. [Prior repair receipt](install/battle-prompts-20261021/verification.json).
Own current log beside FFX.exe works; sandbox showed a stale empty view.
Use real host view for log/process checks. Seymour asset read was approved.
Luna gpt-6-luna supplied bounded popup/Formation edits; Sol corrected ABI/fixture
errors, integrated/reviewed and ran original-data/native/worker checks. No Astra.

Active source: `src/native`, x86 dinput8 proxy and PRISM. Start with the
**[complete feature index](Docs/features/index.md)** and
[design/status register](Docs/features/status.md). They link source/data flow,
thread/lifetime ownership, controls/settings, native evidence, safe extension and
verification limits. [Source map](Docs/features/source-map.md) covers144 native
units; [settings](Docs/features/runtime/settings.md) covers38 persisted options.

Packaged release: **0.5.9**, requested after the minigame investigation to unblock
testers. Warning-free release build, guarded deployment, single installer/ZIP,
805 source/130 actual installer assertions and short/long install/reinstall pass.
[Refreshed release receipt](install/nucleus-prearm-20261020/release-verification.json).
Dropbox replaced; its link was sent to Dylan through native desktop Discord,
verified in message history. Attachment picker closed; no browser login.
Previous releases/settings/saves preserved; console excluded; no publication.
Current local **0.6** adds all four documented completion assists: all Calm Lands
training/perfect Catcher, Remiem first-win/next unearned chest tier, both butterfly
courses/current phase, and Blitzball win after a confirmed live Action Commands
choice. Independent saved default-Off F8 → Miscellaneous options appear before
starting. [Implementation, native mechanisms and limits](Docs/features/puzzles/minigame_completion_20261020.md).
All9 original variants/64 Remiem flags/score-choice-story bounds, settings/menu,
both171-hook readers and native regressions pass. Warning-free release-flavor
build (console excluded) guarded-deployed; all7 hashes and329 source inputs
verified, INI/package hashes unchanged. [Delivery](install/minigame-verification-20261020/verification.json).
Gameplay pending; **HOLD installer rebuild/package**. Prior0.5.9 package preserved.
Prioritized [accessible checks](Docs/features/verification.md#optional-minigame-completion-06).
Luna supplied bounded settings/menu/tests/player docs; Sol reviewed, corrected
fixture indexing and wording, validated/integrated/deployed; no Astra.
Sea of Sorrow is now user gameplay-confirmed; later Sin testing is left to a tester.

Earlier Cid repair and Baaj diagnostics were guarded-deployed from warning-free
developer source: [receipt](install/dev-console-20261020/cid-baaj-verification.json).
Both171-hook reader profiles pass all64 treasure-flag combinations in both
callback proofs and540 original native endpoint comparisons each. Six labels
match original temple treasure writes. Macalania's qualified cleanup-only
unavailable branch is now recognized. [Baaj mechanics, evidence and current-save correction](Docs/features/navigation/baaj_seals_20261020.md).
The installed Baaj slot0 was read directly and exactly matches the named
Summon file. Earlier older/different-save wording was wrong. Latest user gameplay
confirms Besaid starts/remains inactive because its treasure is missing, and all
eligible seals work. User accepts the result: Baaj report CLOSED. Final door
opening with all six treasures was not tested. No further capture requested;
bounded native flag/counter diagnostics remain deployed for a future recurrence.

Development-flavor builds provide Shift+F1, `warp 196 0`, Enter. The current
installed0.6 uses the release flavor and excludes the development console.
Exclusive key ownership prevents native turbo leakage, including queue pressure,
focus/console transitions and held repeats. Plain F1 passes through.
[Console/input](Docs/features/runtime/console_f1_20261020.md).
[Free Search audio lifetime repair](Docs/features/puzzles/airship_audio_20261020.md)
and [Shift+M/F-key/Password controls](Docs/features/puzzles/airship_keys_20261020.md)
remain deployed. Exact audible producer and fresh gameplay remain unconfirmed.

[Repository/source boundary](Docs/features/repository_content_20261020.md): original
archives,32 replay bodies and pre-cleanup history are outside every Git tree.
Guarded tools/tests use `FFX_EVIDENCE_ROOT`; mod adapters retain no original
bodies. Sanitized history and current mod source are public in the replacement;
all32 known removed objects404. [Documentation audit and delegation review](Docs/features/documentation_audit_20261020.md).

INI, named saves and0.5.7/0.5.8 ZIPs preserved. The preserved0.5.9 package remains verified; local0.6 gameplay testing is pending.
No game launch/control/probe, Tester Logs or registry repair.
Heartbeat PAUSED;2% remaining stop retained. Free Search Y investigation remains
deferred. Full mod UI localization/HRTF and
other unimplemented scope stay explicit in the register. User-side prioritized
checks: [verification](Docs/features/verification.md).

[Cid/Wakka repair](Docs/features/navigation/airship_cid_20261020.md) is implemented,
offline verified and guarded-deployed: actual actor identity, story-independent
presence, current pose and selection transfer. Both171-hook profiles cover four
original variants and actual command selection across movement/worker transfer.
Gameplay confirmation remains pending; no running-session replacement occurred.

[Sea of Sorrow repair](Docs/features/navigation/sin_sorrow_routes_20261020.md): implemented, offline verified
and guarded-deployed. Original floor/callback replay now detours around reverse
ledge crossings; spoken paths preserve bends. Both171-hook profiles, six critical
routes/all16 event states, reachability, beacons, Auto walk and native actions
pass. Receipt: `install/sin-route-20261020/verification.json`. User confirms the
Sea of Sorrow repair works in gameplay on October20.
[Nucleus optional collection](Docs/features/puzzles/sin_collection_20261020.md) is implemented, offline verified and guarded-deployed: F8 →
Miscellaneous → Sin object collection → Collect objects automatically. Default
Off, saved across entry/battles/restarts; menu visible only on all Sin maps,
actual assistance only in the exact Nucleus resource/both room aliases. Original
native control/reward/count10 progression is preserved. The missing-menu/lifetime
follow-up passes fresh component/menu/settings/both171-hook reader profiles,
warning-free build, guarded deployment and installer/ZIP verification.
[Delivery](install/nucleus-prearm-20261020/release-verification.json).
[Later Sin gates](Docs/features/navigation/sin_late_obstacles_20261020.md): stale retained routes and queued movement repaired/deployed; native
remaps immediately pause input while a fresh route replans. Both171-hook reader
profiles, original/native component hosts and warning-free build pass. Gameplay
pending. User-approved exact City/Nucleus floors pass56210 original-native
predicate comparisons,192 City routes/all64 gate states and all40401 Nucleus
candidate positions. Four missing City platform boarding stops are now listed
when natively enabled; both reader profiles and warning-free build pass.
[Latest guarded delivery](install/sin-maps-20261020/verification.json): all7
hashes match, settings/named saves/ZIPs unchanged. Full ride/gameplay pending.
Originals remain outside Git. These changes are included in verified0.5.9;
no game launch/control/probe.
