# Resident Evil 5 controls — 0.28.41

RE Controls supports the original Nintendo Switch RE5 port with independent
controls for both local players and shared graphics. The installer selects
**RE4 / RE5** with **L/R**; RE5 has the gray crosshair5 page. English and Russian
are available. [Русские примечания к релизу](releases/v0.28.32.md).

Version **0.28.41** removes **First-person view** from the RE4/RE5 app and
overlay menus. For a failed menu installation, follow the
[manual SD installation instructions](installation.md#install-the-sd-zip-manually).

## First-person candidate

Historical development notes for 0.28.33–0.28.40 follow. The experimental option
is no longer exposed in 0.28.41 menus; these notes do not describe a currently
selectable mode or establish console acceptance of 0.28.41.

**Console status:** the user confirmed the starting pistol's upright orientation
in 0.28.39 and reported continued sway, camera judder and sideways shotgun
placement. Version 0.28.40 anchors the supported weapons to the live mount in
hold and aim and calibrates the original WP04 shotgun geometry. Console
confirmation is pending.

The qualified stock pistol now uses its original signed sight-up direction and
a draw-only visual muzzle reference. Its physical shot and native effects keep
their original handling. Camera-height and aim-transition lifetime are separated
from short input-generation reseeds. Input freshness and source/scene ownership
remain strict; native scopes and real handoffs retain native ownership. Reload
keeps the lower-right corner. Other weapon layouts do not inherit a pistol-specific
rotation. The existing leased packet additionally reports model name, item,
calibration and aim blend without a new wire format or background monitor.

Version **0.28.38** removes the exact bone/primitive-count restriction that
rejected Chris's default-costume body in the 0.28.37 console capture. Forearms
and hands are selected from the live hierarchy, bind data and skin weights.
Native visibility and LOD remain authoritative. Unsupported or incomplete
anatomy returns the whole pair to native rendering before partial submission.

The production selector was replayed against original Normal/Plain/Armor
resources at all three native LODs: 28 of 33 combinations were admitted. The
five conservative native fallbacks are a separate head-only accessory and two
Sheva low-detail variants with invalid explicit weights under the existing
contract. This is an offline qualification result, not console visual acceptance.
The installed legacy game and Russian translation are preserved.

The neutral gun locator now follows native local-bone transforms. Inverting
the skinning matrix incorrectly included vertex decompression and displaced
the reference in the original wp02 handgun. The live animated locator and native
shot remain separate. LOD distance arithmetic retains native float rounding;
a repeated frame must retain the exact submitted descriptors and indices.

The earlier concrete-renderer, ordinary-material and projection corrections
remain included. Current ABI2 verification counts are **6103 core / 11012 full**;
mandatory controls remain 3145. Previous first-person counts are deliberately
rejected by the matching reader. Install the complete matching bundle.

Overlays now show their own version and the **actual loaded module version**
separately. Older module formats without a readable version show unknown;
version text does not authorize configuration writes. The installer exposes one
**Install mod and overlay** action for each visible game.

Monitor remains Off by default. Existing bounded observations remain readable
after pausing and capture failures without adding a new journal or thread.
Actual RE5 first-person presentation still needs console confirmation. The
separate RE4 first-person defect remains open and its investigation is deferred
at the user's request.

The 0.28.33 implementation attempted visible native arms and the current qualified
weapon through the former **First-person view** switch. Ordinary hold and
reload stay at the lower right, including reload while holding aim. Aiming and
firing use a smooth centered composition with native animation. The
setting was separate for each local player. The actual native-hit marker still
tracks the real shot and can be off center with parallax or recoil.

Install the matching app, full game module and overlay before testing. Native
scopes keep their own view and zoom. Unsupported weapons, costumes and scripted
handoffs retain native presentation. Only the wp02 handgun resource has a
separately qualified RE5 flash/flame adjustment; an inventory-name mapping and
other weapon effects are not claimed. Automated checks cover both players and
both executable profiles. Actual first-person alignment, clipping, reload
comfort, frame cost and split-screen still need console verification.

## Supported images

Title ID: `010018100CD46000`.

| Update | Main Build ID (zero-padded to 32 bytes) | Support |
|---|---|---|
| v196608 | `4E46401BF2FE53A44B69CC07FD951FE6` | Exact native profile; host regression coverage |
| v65536 / v131072 | `C517ECBB79DE97338E98147A6B5B5F2B` | Same older main; host coverage and accepted v0.28.32 aim-and-walk console test |

Each profile validates its own main and SDK identity before installing controls.
First-person rendering and its effects have additional independent checks;
unavailable optional code keeps the qualified native controls and camera.
Unknown or conflicting mandatory images remain inactive. The installed older
main and translation are preserved; the installer does not replace game archives.

## Install and update

1. Update the app using `re4-controls.nro`, or the in-app GitHub update. For a
   manual app update replace `re4-controls.nro`, `bridge.nro` and `game.nro` from
   the same release; the latter two are in `re4-controls-sd.zip`.
2. Fully close RE5 through **HOME → X → Close**. Open RE Controls, select **RE5**
   with **L/R**, then **Install mod and overlay**.
3. Restart RE5. In Uberhand/Tesla select **RE5 Controls**, then **Connect to RE5**.
   Return to the overlay list and select RE5 Controls again after an overlay
   update to unload any cached older copy. Check overlay and loaded-module versions **0.28.41**.

Install the full module and matching overlay together. Updating only the overlay
cannot supply new native camera/movement code or authenticate an old guard count.

The installer owns only `subsdk9` and `main.npdm` under the RE5 title and
`switch/.overlays/re5-controls.ovl`. It rejects foreign-file conflicts and rolls
back a failed transaction. Disable preserves RE4/RE6 files and RE5 configuration
at `sdmc:/config/re4-controls/re5-settings.bin`. Keep a configuration backup.

## Controls and camera

Select **Local player 1/2** before editing controls, opening Controller test or
calibrating gyro. Controls, gyro biases and Custom profiles are independent;
graphics are shared. AI and network actors do not receive custom local controls.

**Default** restores native controls with custom gyro/remapping off. **Modern**
uses the shared measured-response approximation, unified sticks and moving
aim/knife/reload options. The left stick moves; the right stick turns the
character and camera together. The overview camera follows the current player
anchor and supports vertical look within ±35°. Native wall collision retains
control near obstacles. Custom preserves manual controls; changing a controls
profile preserves graphics and gyro calibration.

Version 0.28.32 keeps a separate native shoulder reference for firearm, knife
and reload entries, preserving native optical direction and lens changes. A new
entry is captured only after its native transition settles; ordinary overview
framing cannot displace the aiming view. The user confirmed the target remains
visible while aiming and walking, with the character at the side of the frame.
Native collision remains active. Camera-relative ordinary locomotion preserves
native action admission and horizontal step speed, including lateral running.

Optional movement while aiming/shooting, using the knife or reloading retains
native action timing, movement collision, ground stepping and leg IK. Ordinary
supported actions use qualified native weapon/animation data. Scripted turns,
cover, injury/death, frozen/pending actors, unsupported resources and scopes keep
native ownership. Scoped aiming stays stationary: right stick/gyro aim and left
stick changes zoom. Native weapon limits remain.

## Controller and gyro test

Controller test shows configured stick deadzones. **ZL**, or the Gyro group's
Debug entry, opens the static RE5 scene with the red point and gyro settings.
**X** calibrates a stationary controller, **Y** centers the point, **B** cancels,
and **Save and apply** saves the selected player's draft and returns to the
originating page. Edits affect the preview until saved; a failed save keeps the
active configuration. This is an application preview, not live gameplay. The
Tesla overlay has gyro settings; calibration/fullscreen testing is in the app.

## Graphics

Default keeps native graphics. Quality selects **AF16x**, **SMAA1X** and **1.75x**
matched projection/frustum far clipping, with native shadows. Custom stores manual
choices. This does not increase texture resolution or promise extra streamed
LODs. Point/comparison samplers stay native. Shadow Off affects only supported
stage-shadow passes. Fully close and restart RE5 after graphics changes;
filtering is latched when native samplers are created.

## Validation and known limitations

The user confirmed target visibility, walking and shoulder framing in
**v0.28.32**, following earlier movement checks while aiming/shooting, using the
knife and reloading. The accepted configuration is the installed older main,
attached Joy-Con and **local player 1 (internal slot 0)**.

Both exact native profiles and both local players have automated native-backed
unit/callback regressions. The release host run passed **145/145 cases**; Switch
builds, package validation and public audit passed. Host coverage does not extend
the physical acceptance to split-screen/player 2, the newer main, first-person,
every controller or every weapon/scene. Those combinations still need console
checks. No online/DLC/Mercenaries acceptance is claimed. Unusual scaled/parented
models and unsupported animation data fail closed.

Intermittent application startup and sleep/wake hangs were previously reported.
The user reported improvement after removing the old standalone debugging
overlays; the initiating cause and a universal fix remain unproven. Acceptance of
the RE5 camera/movement does not establish application lifecycle stability.

## Optional diagnostics

**Monitor** is explicitly opt-in, starts **Off** and resets to Off when the RE5
overlay reloads. It exposes authenticated process/build/module observations.
An empty metadata Build ID can be recovered only from a known bounded GNU note
plus the matching native identity published after startup validation. A note
alone cannot authorize writes; unknown, stale or changing processes remain blocked.

An explicit Monitor request may enable a two-second native observation lease.
Runtime counters and the retained camera observation from 0.28.26/0.28.27 help
inspect actual callback decisions, input, world transforms and camera stages.
The native observation adds no thread, server or automatic journal; collection
stays off until requested. It is separate from the retired RE4 / RE6 Telemetry
overlay and automatic frame journals, which are no longer packaged.

For application updates/report download, choose **Updates → Local update → Start
server** manually. This server starts Off and rejects RUN/automatic restart.
Reopen the app manually after transfer. Application reports retain the five
latest fixed files, at most 64 KiB each / 320 KiB total, within a 1 MiB budget.
They contain application stages rather than frame telemetry.
