# Module versions and unified installation implementation plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Show the loaded game-module version in RE4/RE5/RE6 overlays and expose one full module-plus-overlay installation action.

**Architecture:** Keep the existing atomic three-file bundle installer and remove the separate overlay-only entry and shortcut. Read the actual loaded module version; do not substitute the overlay or disk version. RE4 already has a version field. RE5/RE6 use a small immutable tagged version record placed after all existing exported data, with old formats shown as unknown and all existing authorization checks preserved.

**Tech Stack:** Existing C++ Switch modules, libtesla overlays, SDL installer and catalog callback/host tests.

**Spec:** The user's explicit 2026-11-21 instructions: display current mod version in overlays; combine mod and overlay installation into one item. These are direct requested UI behaviors; routine implementation choices remain with the implementer. The separately approved first-person design remains in docs/superpowers/specs/2026-11-19-first-person-viewmodels-design.md.

## Global constraints

- Root checkout and existing branch, per CONTRIBUTING.md; no worktree or unrelated cleanup.
- Next changed console image is0.28.38; frozen37 NRO60995de4... remains unchanged.
- Existing SharedControl, image identity, runtime-probe and camera-probe layouts/authorization remain unchanged.
- No new always-on telemetry, thread or journal; version metadata is immutable and read-only.
- Preserve translation, other mods, existing overlay loader, receipt ownership and full bundle rollback.
- RE5/RE6 old modules without a version record must show unknown, never an inferred version.

## Review focus

- Module and overlay versions differ: show both actual values without authorizing writes from a version string.
- No game, no module or module initializing: clear read status; no stale version retained across process change.
- An older record or malformed version: show unknown without changing existing compatibility checks.
- Any bundle member fails: roll back module, NPDM and overlay as before.
- UI selection/shortcut offsets after removing a row: one installation path for both visible game tabs and EN/RU layouts.

### Task1: One full installer action

Files: include/re4/installer_ui.hpp; source/diagnostic/installer_model.cpp, installer_renderer.cpp and main.cpp; installer-model/preview/RE5-installer tests.

- [x] Add failing navigation/shortcut cases requiring one install row/action for RE4 and RE5, with no overlay-only UI route.
- [x] Remove the separate entry and route installation shortcuts through existing InstallGame/install_game_files.
- [x] Keep the existing installer bundle transaction and clear success wording for module plus overlay.
- [x] Update and run affected real event/SDL preview and rollback tests; review EN/RU layout.

### Task2: Actual loaded module version

Files: existing overlay and game-link implementations for RE4/RE5/RE6; RE5/RE6 producer modules; one small shared tagged-version helper; relevant module/link/UI tests. Root coordinates build.py linker/staging changes.

- [x] Add failing read/display cases for current, different, absent, malformed and process-changed version records.
- [x] Define a bounded immutable version record; keep every existing exported offset intact. Publish only the module build's actual version and game identity.
- [x] Resolve display from the loaded module; retain existing strict image/capability/IPC checks for configuration writes.
- [x] Show both overlay and module versions in overlays, using unknown when an old module cannot provide a version.
- [x] Verify producer/linker layout and actual overlay/link fixtures for all three games.

### Task3: Integrate with RE5 debugging

- [x] Continue the separate native-model anatomy investigation for Mesh245 in the37 console capture; no guessed model-count relaxation.
- [x] Review disjoint worker changes, run full host/SDK builds, validate package and public audit.
- [ ] Commit scoped changes and transfer one frozen38 image only after checks pass. No automatic restart.
- [ ] Require new RE5 visual evidence before claiming first-person success. RE4 first-person remains deferred by the user's instruction.


Implementation evidence: both UI tasks passed their targeted callback tests and
independent review. Native guard union contains 2883 instruction sites plus the
existing28 pointer cells per image. The compiled production matcher accepted
both original images after246619 relative relocations and rejected all selected
native/wire mutations (core6084/full10993, mandatory3145 unchanged). Final SDK,
package and physical first-person validation are tracked separately.


Final verification:151/151 host cases passed in build/tests/run-fgs75akc.
All three modules, overlays and the installer NRO built successfully. The real
NSOs preserve the old exported offsets and contain exact40-byte version tails;
the final linked RE5 LOD function has3FMUL/2FADD/FSQRT/FCVTZS and noFMADD.
Package allowlist, NACP/version/digests and source/history/archive audit passed.
The immutable38NRO is15988547bytes, SHA256
`b0a988da5a52116b386e82733190e42138981b6f808db80b77c11eff775b7cab`.
Local delivery and hardware first-person presentation remain pending. The
public release remains0.28.32; RE4 first-person testing stays deferred.
