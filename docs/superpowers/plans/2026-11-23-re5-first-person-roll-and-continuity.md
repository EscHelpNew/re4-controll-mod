# RE5 first-person roll and continuity implementation plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Correct the reported sideways first-person gun, centered held aiming and lateral-movement camera judder in RE5.

**Architecture:** Keep the existing native camera, mesh submission and physical-shot ownership. Qualify the weapon's signed sight-up direction from original native rig/geometry evidence rather than treating its thickness axis as up. Reproduce the captured input-generation reseeds against actual callbacks before changing presentation lifetime; input/thread/resource authorization and native handoff stay strict.

**Tech Stack:** Existing C++ Switch adapters, production callback fixtures, private original-resource proofs, bounded opt-in monitor, host and devkitA64 builds.

**Spec:** The approved docs/superpowers/specs/2026-11-19-first-person-viewmodels-design.md plus the user's2026-11-23 report: visible first person now works, but strafing judders and the weapon stays to the right, rotated90degrees, instead of a lower-center aiming view. Reload must remain in the corner.

## Global constraints

- Work in the root checkout per CONTRIBUTING.md. Keep the installed legacy game and translation.
- Delivered0.28.38 remains immutable: NRO15988547bytes, SHA256b0a988da5a52116b386e82733190e42138981b6f808db80b77c11eff775b7cab. Next changed console image is0.28.39.
- No guessed constant90degree rotation, no broader input lease, no smoothing that conceals an identity or publication error.
- Preserve native recoil, physical ray, truthful hit marker, scopes, both local-player ownership and complete native fallback.
- No new always-on monitor, thread or journal; preserve5reports/1MiB console bounds.
- RE4 first-person debugging remains deferred by the user's request; public release remains0.28.32 until physical acceptance.

## Review focus

- Held aim survives validated input-generation reseeds without inheriting a different actor, weapon, native scope or scene.
- Camera height does not repeatedly follow animated head bob on a stationary root when presentation ownership remains unchanged.
- A weapon's visible grip points down and its sight-up points up under the real authored matrix; barrel alignment alone does not establish correct roll.
- Actual native field/profile guards cover any newly consumed rig dependency on both original images.
- Corner reload, native animation residuals, both players, exact repeated-submission consistency and unsupported resources preserve existing ownership.

### Task1: Prove and correct weapon roll

Files: source/re5/first_person.inc, source/re5/first_person_ready.inc only if the qualified original contract requires it, tests/re5_runtime_viewmodel_fixture.hpp; profile assertions only for genuinely new native dependencies.

- [x] Save the38 console capture before edits; confirm actual module/overlay38 and successful scene31 submissions.
- [x] Reproduce held aim in the capture (native actions27/28/29) and isolate originalWP02 geometry's +Ztop versus +Ythickness.
- [x] Freeze a bounded qualification and signed basis proposal from original resources; include muzzle/laser distinction.
- [x] Add an actual-callback regression that fails on38 for grip/sight orientation and final held-aim placement.
- [x] Implement the minimal qualified basis correction, preserving the live locator and physical shot.
- [x] Pass paired-image/player callbacks and independently review original-resource evidence and fallback.

### Task2: Prove and correct camera/presentation continuity

Files: source/re5/first_person.inc and actual callback fixture; runtime.inc only if a separately reproduced producer fault requires it. Avoid shared concurrent source edits with Task1.

- [x] Save lateral-input samples614..619 and held-aim samples620..628 from the same capture.
- [x] Reproduce generation reseeds, animated eye-height changes and ADS transition state in the actual callback fixture. Distinguish read timing from a causal publication fault.
- [x] Define the exact presentation identity/lifetime for qualified fresh frames without relaxing input, thread, source or scene checks.
- [x] Add failing stationary-root/strafe/held-aim/true-handoff cases, then implement the minimal proved change.
- [x] Verify replay, reload, scopes, actor/weapon replacement, pause/resume, native forwarding and both players; independent review.

### Task3: Integrate0.28.39

Files: include/re4/version.hpp; source/overlay/game_link.cpp version observation limit; corresponding version/observer tests; current candidate docs and package manifest.

- [x] Bump the next undelivered image to39 through a failing version assertion; keep old38 artifacts unchanged.
- [x] Update matching app/overlay/module metadata and installation instructions.
- [x] Run required full host suite and every module/overlay/NRO build after source freeze.
- [ ] Inspect actual NSO metadata offsets and any changed native arithmetic, validate package allowlist/NACP/digests, and run source/history/archive audit.
- [ ] Commit only scoped changes, prepare immutable39 artifacts, deliver without automatic restart when the local server is available.
- [ ] Obtain new hardware evidence before claiming the camera, weapon roll or ADS behavior fixed.

## Private evidence

- Raw38 capture: .superpowers/sdd/2026-11-19-first-person-viewmodels/fix38/console-capture-2026-11-23-after-delivery.jsonl (551successful snapshots, final sample709).
- Parsed473uniqueFPS input frames: fix38/final-capture-triage-2026-11-23.json. Seven nonzero-input samples include the requested lateral test; actor actions27/28/29 cover the held-aim test.
- Original weapon roll evidence: fix39-weapon-proof/wp02-shape.json and wp02-side-top.png. No source code or game assets from the proof are included in public artifacts.


Final host verification:151/151 in build/tests/run-bzomxgaq. All modules, overlays and NRO built. Independent positive and negative callback replays passed both profiles and players, including the reviewed unsupported-model handoff. Actual NSO version records and native LOD arithmetic passed inspection. Hardware correction acceptance remains pending.
