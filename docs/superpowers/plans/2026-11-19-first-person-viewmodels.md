# RE4 / RE5 First-Person Viewmodels Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans inline; independent native proof tasks may run in parallel. Steps use checkbox syntax for tracking.

**Goal:** Show stable native arms/current weapon at lower-right in both games, centered for aim/fire, with reload always lower-right.

**Architecture:** Separate shared CPU presentation/transform math from each exact game's qualified native mesh/draw adapter. Own per-view draw geometry/palettes and their GPU lifetime; preserve native gameplay poses, rays and projectile logic. Native proof is a prerequisite for the adapter that consumes it, never an excuse to guess offsets.

**Tech Stack:** C++20, libnx/exlaunch native hooks, Python original-image/asset verification, actual callback host fixtures, devkitA64.

**Spec:** `docs/superpowers/specs/2026-11-19-first-person-viewmodels-design.md` (approved; reload-corner amendment included).

## Global Constraints

- Work in the existing root checkout as CONTRIBUTING requires; use a local feature branch, no duplicate worktree.
- Preserve delivered/public0.28.32. First new delivered candidate0.28.33; change version only when integrating actual new code.
- Reload always owns the lower-right pose, including when aim is held. Aim/fire alone owns the centered pose; native reload/recoil animation remains visible.
- No writes to live gameplay bones, actor transforms, shared skin palette or gameplay emitters for presentation. No game archive/translation/save changes.
- No packaged game models/textures, keys, tokens or private reports. All extracted proof assets remain ignored locally.
- Prove every newly used native offset/format/caller on both supported RE5 images. Unsupported layouts/stale owners restore native output.
- Preserve existing third-person32 behavior, native scopes/zoom and working combat movement. RE5 owns independent player/view state.
- No new always-on telemetry/threads/journals. Monitor remains opt-in.

## Review Focus

1. Native reload overrides held aim and shot recovery from the very first rendered reload sample.
2. Weapon/actor/costume changes, stale prior-scene draws and frame-slot/GPU reuse cannot render another owner's arms or freed resources.
3. Mixed arm/torso primitives, strip/fan/material/UV data and per-vertex skin declarations must be positively qualified, not classified from bounds alone.
4. Main view versus shadows/reflections/partner views must use independent draw palettes and exact pass ownership.
5. Visible centered sights must agree with the real native hit/ray projection while projectile origins, damage and collision remain unchanged.

---

### Task 1: Shared first-person presentation and transform

**Files:** Create `include/re4/viewmodel.hpp`, `tests/viewmodel_tests.cpp`; modify `tools/test_catalog.py`.

**Interfaces:** Produces `re4::ViewmodelMode {Rest,Aim,Fire,Reload,Knife,Scope,Native}`, `ViewmodelKey`, `ViewmodelInput`, `ViewmodelSample`, `ViewmodelTransition::update/reset`, and `viewmodel_matrix(source_reference,camera_world,vertical_fov_radians,aspect,depth,aim,out)` using existing `ViewMatrix3x4`. Engine adapters provide authoritative identity/action/frame/clock and stable source reference; shared math does not authorize engine writes.

- [x] Write behavioral cases for180ms aim/rest transition at30/60Hz, aim/fire continuity, immediate reload-corner precedence, held-aim reload, identity reset, repeat/stale frames and two independent players. Use literal expected blend/projection values.
- [x] Run a standalone host fixture and watch missing/incorrect behavior fail before implementation.
- [x] Implement bounded finite state/math:19.2MHz ticks, smoothstep phase; Rest/Knife target0, Aim/Fire target1, Reload forces0; Scope/Native/disabled reset visibility. Invalid/stale samples do not publish a pose. A source gap above250ms reseeds rather than integrating across pause.
- [x] Implement camera-relative placement with screen anchor(0.8,0.85) resting and(0.5,0.5) aimed for the source sight reference, with depth supplied in the game's units. Preserve actual animation residuals via the engine's stable source reference. Reject invalid bases/FOV/aspect/depth; failure leaves output unchanged.
- [x] Verify projection in16:9 and split-view aspects, rotated/transformed bases, source scale, recoil residuals, NaN/singular input and immutable input bytes. Run the focused host fixture; register it in the actual catalog.
- [x] Commit the shared deliverable and record RED/GREEN evidence.

### Task 2: RE4 native arm geometry and pass contract

**Files:** Private proof under `.superpowers/sdd/2026-11-19-first-person33/re4-native-proof/`; planned production `include/re4/viewmodel_mesh.hpp`, `source/game/first_person.inc`; tests `tests/viewmodel_mesh_tests.cpp` and real game/appearance fixtures. New production interfaces are finalized only from the verified native contract.

**Interfaces:** Consumes Task1 types. Produces bounded validated native arm-only descriptor/geometry storage, stable source reference and main-view ownership; proof must define exact packed vertex/primitive/material streams and native lifetime consumers before any production mesh parser.

- [x] Prove original252100/252180/244A50 packed primitive consumers, strip/fan winding, material/UV/color associations, selector versus connectivity distinction, native Leon/Ada models and ordinary holster model availability. Record exact new main/shadow caller guards.
- [x] Write RED parser/ownership cases using hand-built valid packed streams and malformed bounds/weights/material/topology negatives, plus native model read-only roundtrip proof privately.
- [x] Implement owned arm subsets without modifying native descriptors/bones. Do not render hands alone as a completed forearm implementation. Qualify current costume/layout and preserve material/texture ownership.
- [x] Exercise actual Skin/ModelSubmit/CharacterDraw/frame-end callbacks: body skin remains available; only the local main draw uses arm subsets and transformed actual held geometry. Native/shadow/case/other actors stay original. Test queued prior-scene identity, three-frame slots, renderer teardown and GPU acknowledgement.
- [x] Run focused fixtures and original guard verification; commit only qualified source/tests, with private evidence outside Git.

### Task 3: RE5 native skin/mesh/held ownership and local-view draw

**Files:** Private proof `.superpowers/sdd/2026-11-19-first-person33/re5-native-proof/`; planned `include/re5/viewmodel_mesh.hpp`, `source/re5/first_person.inc`, profile guards/mappings; tests actual `tests/re5_module_tests.cpp` / legacy fixture plus `tests/re5_runtime_viewmodel_fixture.hpp`.

**Interfaces:** Consumes Task1 sample/transform. Produces exact-profile arm/weapon draw adapter with owned per-player palette/descriptor/index storage and qualified current view/actor/weapon/session.

- [x] Qualify actual MOD shader vertex declaration, skin weights/indices and shared Sheva arm/body primitive partition. Prove native draw palette/descriptor allocation, command/view ownership, completion/fence lifetime and weapon backlinks/hip visibility. Read original latest+legacy consumers; preserve shared actor+155C palette.
- [x] Write RED actual-native callback cases for wrong player/view, stale generations, arm/body mixed triangles, malformed shader/layout, native/shadow/partner draws and pending GPU storage.
- [x] Build owned arm subsets and view-specific palette/descriptor data from qualified resources; apply one consistent transform to arms and current held weapon. Preserve native source bones, shared palette, visibility masks, laser and emitters byte-for-byte.
- [x] Authenticate every new instruction/caller dependency independently per image. Update reader proof count and independent wire fixture only if profile proof changes; retain strict older-reader mismatch rejection.
- [x] Verify both players and both images through actual native callback fixtures and original-image proof; commit the adapter.

### Task 4: Camera, source/session staging and native actions

**Files:** `source/game/module.cpp`, `source/game/first_person.inc`, `source/re5/runtime.inc`, `source/re5/first_person.inc`, RE5 shoulder/locomotion qualification if proven necessary; existing camera/ballistic fixtures.

**Interfaces:** Consumes per-engine qualified viewmodel draw storage and Task1 state. Produces staged first-person camera/presentation snapshots matching the scene/command being rendered, with a stable anatomical eye height and authoritative action transitions.

- [x] Write RED installed-callback checks for stable eyes while walking/looking, centered actual sight/ray, native recoil, lower-right reload despite held aim, source frame vs displayed scene, disable/reenable, weapon/actor/costume changes and scope/native handoff.
- [x] Integrate the existing first-person toggle. Drive pose from authoritative native action; leave gameplay muzzle/ray, weapon timing, damage and collisions unchanged. Any needed visual flash/shell alignment requires a separate draw-only qualified route.
- [x] Qualify FPS ordinary strafe/body heading separately; do not remove32third-person protection gates. Preserve aim/knife/reload movement and independent player settings.
- [x] Run real callback, view/pose, ballistic/emitter, native ownership/GPU lifetime and third-person regression fixtures. No completion claim from geometry-only tests.
- [x] Commit integration with exact limitations documented.

### Task 5: Version, verification, independent review and delivery

**Files:** `include/re4/version.hpp`, compatible diagnostic allowlists/fixtures, concise release docs and current guides. Preserve earlier immutable release assets.

- [x] Bump to0.28.33 before the first new delivery; synchronize app/overlay/module and independent proof/version assertions. Keep in-progress work unshipped until both engine adapters meet the approved behavior.
- [x] Run complete `python build.py --test`, original guard proof, module/overlay/NRO builds, package validation and public source/history/archive audit. Review the entire implementation independently; reproduce material findings RED/GREEN and rerun affected/full checks as appropriate.
- [x] Prepare a frozen candidate and manually transfer through the user-enabled Local Update service only when available; no automatic restart or netloader probes.
- [ ] Have the user install full matching game modules/overlays and verify RE4 and RE5 independently: corner hold, aim/fire, reload corner, knife, movement/turning, close walls, native scopes, return to third person. Record actual accepted model/player/weapon scope without extending it to untested split-screen/costumes.
- [ ] Finish the requested functionality; report actual verification and remaining material limits. Public release remains a separate explicit action unless requested during this work.


## Implementation checkpoint (2026-11-20)

Both native adapters are implemented on the existing first-person switch. Reload
has immediate lower-right priority even with aim held. Displayed arms and weapon
use owned draw data; native gameplay bones, projectiles and emitters stay original.
Native scopes and unqualified layouts/actions retain their native presentation.
The original RE4 replay covers eight Leon/Ada body outfits and WEP01 geometry;
RE5 default Chris/Sheva primitives and both supported executable profiles have
callback and original-image checks. These are source/host qualifications, not
console acceptance of every model or weapon effect.

Independent per-engine and whole-branch reviews were completed. Reproduced
lifetime, queued-view, allocation, HUD and steady-aim direction findings were
fixed and regraded. Steady RE5 aim now passes a two-point barrel/physical-hit/FX
projection check at level and +/-15 degrees for both players and both profiles,
including a nonzero hand attachment offset and separate recoil.

RE5 identity ABI2 has exactly three modes: full core/effects (10545 verified
words, flags0), core with native effects (5636, flags2), and mandatory controls
without effective first-person rendering (3145, flags1). No failed optional hash
bypasses core authentication. Full image admission installs66 RE5 hooks within
an81-slot pool. The RE4 build uses70/81 slots. Source, profile readers, build
staging and engine changes are integrated in one atomic commit so intermediate
reader/adapter combinations are never delivered.

Version0.28.33 remains an unpublished candidate. The immutable0.28.32 release
continues to describe its actual third-person console acceptance. Delivery and
separate first-person checks in RE4 and RE5 remain outstanding.


### Final automated verification

The fresh full command `python build.py --test --module --overlay --nro --jobs 4`
passed151/151 host cases, then built all three modules, all three overlays and
the candidate NRO. The result index is `build/tests/run-xc1qmr7y/results.json`.
The Python entry includes199 unittest cases. Actual hook ABI and RE4 writable
IPC placement checks passed. Coverage was not recalculated.

Read-only original-image checks passed the RE4 compiled matcher after15711
relative relocations and both RE5 matchers after246619 relocations each, including
negative instruction/pointer/wire cases. The separately compiled RE5 FX adapter
and its native original-data replay passed. The prior public0.28.32 files and
accepted NRO digest remain unchanged.

Package validation confirmed the exact allowlist, manifest digests, NACP/version
and identical standalone/BRIDGE/GAME images. Public source/history/archive audit
returned no findings. The frozen local candidate is15947715bytes, SHA256
`5a07ca1f4d2f28749bc59850144d72fa53ef03cc16aedf4d30d4221111e5e523`.
It remains a console-test candidate, without first-person hardware acceptance
or a public release claim.


Both BRIDGE and GAME were transferred to the user-enabled local server and
acknowledged with the frozen SHA256 above. No RUN or automatic restart request
was sent. The running app was still0.28.32 at the pre-transfer STATUS check;
manual reopen, full module/overlay installation and actual gameplay acceptance
are separate from verified file delivery.


## Console rejection and diagnosis (2026-11-21)

The user rejected the0.28.33 first-person presentation in both games: only a
closer camera and an unstable visible character appeared. The original host
and review results did not establish working console rendering. The requested
functionality and console acceptance above remain incomplete.

The saved RE5 session confirms native-verified legacy identity, applied first
person, accepted player input and effective first-person camera flags. Its old
probe ends before camera-sample and scene-render admission, so it does not reveal
the first rejection. It rules out an ineffective request for that captured RE5
frame; no corresponding RE4 runtime capture has established its failure yet.

Candidate0.28.34 adds opt-in evidence at the existing RE5 rig and scene callbacks.
It preserves first rejection location and the last native read already performed,
without new native offsets/hooks, wire sizes, permanent logs or background threads.
Camera-source and scene outcomes are retained separately and tagged with request,
actor and input frame. Monitoring remains Off by default. This candidate is for
diagnosis and does not claim to fix the reported camera/weapon defect.

Shared recorder and independent raw-wire tests first reproduced missing result
classification, missing decoder fields, overwritten causal records and stale
cross-frame retention. Those regressions passed after the bounded fixes. An
independent installed-callback review also reproduced ordinary third-person
scenes publishing false first-person errors. The corrected publication filter
uses effective settings/validated input, with CPU snapshot fallback for early
unknown owners, and preserves the original scene execution and native queries.
Both native profiles and local players passed the affected callbacks. Full
verification and artifact fingerprints are recorded separately for this
candidate; first-person hardware success is still unverified.


The diagnostic candidate passed the full151-case host suite and all module,
overlay and NRO builds. After the bounded review corrections, all eight
affected native cases and nine decoder tests passed; the RE5 module and NRO
were rebuilt from the final frozen source. Independent installed-callback
replays on both images/players matched native query order, draw counts,
allocator progression and rollback with Monitor on/off. Review found no
remaining Critical or Important instrumentation defect. Coverage was not
recalculated and this does not establish working first-person visuals.

The validated0.28.34 candidate is15965571bytes, SHA256
`f94affa3ff68d9c4b7bc419c052d92882fa0bb0e7e9353ec71a5f51ffde8e3d3`.
Package allowlist, NACP/version/digests and public source/history/archive audit
passed. Delivery and the new opt-in console capture remain pending. The
published release is still0.28.32;0.28.33 files remain immutable.


## Captured RE5 renderer rejection (0.28.35 candidate)

The0.28.34 capture identified a concrete failure: the optical camera sample
was accepted, but scene admission rejected the live core's vtable. The saved
236 observations covered206 distinct frames, consistently reading table RVA
0x1AAB7C0 where route() incorrectly required temporary base table0x1CD4560.
Both original constructors publish that same instance, construct its three
worker commands, then install the concrete Switch table. The runtime fix
changes only the expected table; singleton, worker, view, source and receipt
checks remain in place. The intermediate base and unknown tables are rejected.

A hash-pinned original proof covers59 paired instructions and four relative
pointer dependencies. The profile union adds41 instructions and two pointers
per image. ABI2 guard counts are now3145 mandatory,5681 core and10590 full;
previous core/full counts are rejected by the matching reader. Installed
callbacks reproduced the former refusal and passed after the change on both
profiles and both local players, including worker-child ownership. Independent
review rejected all126 individual instruction/pointer mutations and found no
Critical or Important issue in this bounded change.

The full151-case host suite passed (`build/tests/run-polsfykm/results.json`), as
did all module/overlay/NRO builds, the compiled original-image matchers,
package validation and public source/history/archive audit. Coverage was not
recalculated. Adjacent original-image checks confirmed the source buffer and
default actor/weapon method tables; live palette/material and actual display
acceptance remain unverified beyond the corrected gate.

The user asked to focus on RE5 until it works; the separate RE4 defect remains
open.0.28.35 delivery and physical acceptance are pending. The frozen NRO is
15966275bytes, SHA256
`83c60c714d66dcc4c5d29b24e1fa3ae4032c75202c2392fa8205c36aa6069451`.


### RE5 material correction, local0.28.36

The user reports0.28.35 still has no proper first-person presentation. A saved
108-snapshot capture contains107 render rejections at the material validator
after accepted camera sampling. The prior concrete-renderer check now passes.
The validator unconditionally dereferenced an optional effect through a null
material+0x98 pointer. Both SHA-pinned original default player archives confirm
all236 standard-material rows have no optional directory; native constructors
initialize the four optional slots to0xFFFF and ordinary drawing remains active.

The bounded fix retains ordinary parameter record/count/type/index checks and
mirrors native disabled-slot, enabled-technique and uniform-copy conditions.
Installed scene fixtures reproduce the stock-material refusal before the fix
and pass afterward for both images and both local players. Independent native
proof supplies223 additional instruction guards per image; core/full ABI2
counts become5904/10813 with mandatory3145 unchanged. The wire fixture and
version36 readers are synchronized; previous FPS counts remain rejected.

Physical first-person rendering, composition and the separate RE4 defect remain
open. Do not mark Task5 hardware acceptance complete from these software checks.


### RE5 native projection field, local 0.28.37

The 0.28.36 console capture has 143 render rejections at the perspective
check after accepted camera sampling and successful model/material checks.
The adapter incorrectly read inverse view at camera payload B0 as projection.
The independent native setters copy input view to70 and input projection
toF0; getters and the reflected 108-word CBViewProjection fields confirm
these identities on both original executable profiles. The old B0-based
fixture repeated the incorrect ABI interpretation and could not catch it.

The new fixture must use distinct view/inverse-view/projection values and
exercise the actual native projection through the scene and HUD. Profile
qualification adds the64 missing scalar copy instructions per image to its
21 already guarded direct dependencies; core/full counts become5968/10877
and mandatory3145 is unchanged. Original compiled identity replays pass
for both images. Physical first-person rendering and RE4 remain open.


### RE5 native anatomy and gun reference, local0.28.38

The37 capture connected to the installed legacy module, accepted the camera,
and rejected body extraction at the fixed130/162 or147/179 count gate. Original
Normal archives are unchanged by the installed translated update but contain
multiple body variants. The replacement selector qualifies distal anatomy from
hierarchy, local bind, envelopes and skin weights, preserving native enable,
group, main-pass and LOD decisions. Original replay admitted28of33 model/LOD
combinations, with5 coherent native fallbacks and no partial viewmodels. The
existing7primitive/16384index storage bounds remain unchanged.

Independent review reproduced same-frame reuse after a native descriptor change
and a Switch compiler FMA crossing a native integer LOD threshold. Exact immutable
submission comparison and a narrowly noncontracting LOD helper close those cases.
A separate originalWP02 audit found inverted skin matrices contain quantized
vertex decode, displacing the former neutral locator by27.87model units. Native
local-bone FK replaces that reference; the live locator, physical ray and native
effects retain their existing handling. Paired callback tests cover the original
weapon-shaped reference, bothplayers, centered/corner composition and native
handoff. Original proof checks97model metadata operands plus77joint operands and
14row-product operations on both SHA-pinned images. The final optional union is
2883instructions and28pointer cells; core/full ABI2counts are6084/10993 and
mandatory3145 remains unchanged. Hardware presentation is still unverified.

The38 overlay separately shows actual module and overlay versions, and the app
has one full mod-and-overlay install action. Existing IPC offsets remain intact;
immutable optional version tails are6496(RE5) and128(RE6), each40bytes. No new
always-on monitoring, journal or thread is introduced. RE4 first-person work
remains deferred by the user until RE5 is validated.
