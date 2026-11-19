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

- [ ] Prove original252100/252180/244A50 packed primitive consumers, strip/fan winding, material/UV/color associations, selector versus connectivity distinction, native Leon/Ada models and ordinary holster model availability. Record exact new main/shadow caller guards.
- [ ] Write RED parser/ownership cases using hand-built valid packed streams and malformed bounds/weights/material/topology negatives, plus native model read-only roundtrip proof privately.
- [ ] Implement owned arm subsets without modifying native descriptors/bones. Do not render hands alone as a completed forearm implementation. Qualify current costume/layout and preserve material/texture ownership.
- [ ] Exercise actual Skin/ModelSubmit/CharacterDraw/frame-end callbacks: body skin remains available; only the local main draw uses arm subsets and transformed actual held geometry. Native/shadow/case/other actors stay original. Test queued prior-scene identity, three-frame slots, renderer teardown and GPU acknowledgement.
- [ ] Run focused fixtures and original guard verification; commit only qualified source/tests, with private evidence outside Git.

### Task 3: RE5 native skin/mesh/held ownership and local-view draw

**Files:** Private proof `.superpowers/sdd/2026-11-19-first-person33/re5-native-proof/`; planned `include/re5/viewmodel_mesh.hpp`, `source/re5/first_person.inc`, profile guards/mappings; tests actual `tests/re5_module_tests.cpp` / legacy fixture plus `tests/re5_runtime_viewmodel_fixture.hpp`.

**Interfaces:** Consumes Task1 sample/transform. Produces exact-profile arm/weapon draw adapter with owned per-player palette/descriptor/index storage and qualified current view/actor/weapon/session.

- [ ] Qualify actual MOD shader vertex declaration, skin weights/indices and shared Sheva arm/body primitive partition. Prove native draw palette/descriptor allocation, command/view ownership, completion/fence lifetime and weapon backlinks/hip visibility. Read original latest+legacy consumers; preserve shared actor+155C palette.
- [ ] Write RED actual-native callback cases for wrong player/view, stale generations, arm/body mixed triangles, malformed shader/layout, native/shadow/partner draws and pending GPU storage.
- [ ] Build owned arm subsets and view-specific palette/descriptor data from qualified resources; apply one consistent transform to arms and current held weapon. Preserve native source bones, shared palette, visibility masks, laser and emitters byte-for-byte.
- [ ] Authenticate every new instruction/caller dependency independently per image. Update reader proof count and independent wire fixture only if profile proof changes; retain strict older-reader mismatch rejection.
- [ ] Verify both players and both images through actual native callback fixtures and original-image proof; commit the adapter.

### Task 4: Camera, source/session staging and native actions

**Files:** `source/game/module.cpp`, `source/game/first_person.inc`, `source/re5/runtime.inc`, `source/re5/first_person.inc`, RE5 shoulder/locomotion qualification if proven necessary; existing camera/ballistic fixtures.

**Interfaces:** Consumes per-engine qualified viewmodel draw storage and Task1 state. Produces staged first-person camera/presentation snapshots matching the scene/command being rendered, with a stable anatomical eye height and authoritative action transitions.

- [ ] Write RED installed-callback checks for stable eyes while walking/looking, centered actual sight/ray, native recoil, lower-right reload despite held aim, source frame vs displayed scene, disable/reenable, weapon/actor/costume changes and scope/native handoff.
- [ ] Integrate the existing first-person toggle. Drive pose from authoritative native action; leave gameplay muzzle/ray, weapon timing, damage and collisions unchanged. Any needed visual flash/shell alignment requires a separate draw-only qualified route.
- [ ] Qualify FPS ordinary strafe/body heading separately; do not remove32third-person protection gates. Preserve aim/knife/reload movement and independent player settings.
- [ ] Run real callback, view/pose, ballistic/emitter, native ownership/GPU lifetime and third-person regression fixtures. No completion claim from geometry-only tests.
- [ ] Commit integration with exact limitations documented.

### Task 5: Version, verification, independent review and delivery

**Files:** `include/re4/version.hpp`, compatible diagnostic allowlists/fixtures, concise release docs and current guides. Preserve earlier immutable release assets.

- [ ] Bump to0.28.33 before the first new delivery; synchronize app/overlay/module and independent proof/version assertions. Keep in-progress work unshipped until both engine adapters meet the approved behavior.
- [ ] Run complete `python build.py --test`, original guard proof, module/overlay/NRO builds, package validation and public source/history/archive audit. Review the entire implementation independently; reproduce material findings RED/GREEN and rerun affected/full checks as appropriate.
- [ ] Prepare a frozen candidate and manually transfer through the user-enabled Local Update service only when available; no automatic restart or netloader probes.
- [ ] Have the user install full matching game modules/overlays and verify RE4 and RE5 independently: corner hold, aim/fire, reload corner, knife, movement/turning, close walls, native scopes, return to third person. Record actual accepted model/player/weapon scope without extending it to untested split-screen/costumes.
- [ ] Finish the requested functionality; report actual verification and remaining material limits. Public release remains a separate explicit action unless requested during this work.
