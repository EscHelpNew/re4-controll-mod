# Resident Evil 5 controls — 0.28.37 projection candidate

RE Controls supports the original Nintendo Switch RE5 port with independent
controls for both local players and shared graphics. The installer selects
**RE4 / RE5** with **L/R**; RE5 has the gray crosshair5 page. English and Russian
are available. [Русские примечания к релизу](releases/v0.28.32.md).

## First-person candidate

**Console status:** the user reports that0.28.33 in both RE4 and RE5 only
brings the camera closer while the visible character remains unstable. The
requested eye-level view with separate arms/weapon is not working in that
test. Runtime admission and rendering are under investigation; host results
do not establish successful console presentation.

Version 0.28.37 corrects a native camera field mismatch. The 0.28.36
capture now passes model and material preparation, then stops at the
perspective check. The adapter read the inverse view at payload `B0`
as a projection. Both original setters, their getters and the shader
reflection independently place the unchanged native projection at `F0`.
The camera block is 108 words; input view is at `70`, inverse view at
`B0`, projection at `F0` and inverse projection at `130`. The update
keeps the native projection and finite/perspective checks. A rigid
presentation adjustment accounts for the actual lens offsets; the HUD
still projects the native hit, which can be offset by parallax or lens
shift. The full
module and matching overlay use proof counts 5968 (core) and 10877
(full); older FPS counts remain rejected. Hardware visuals remain
unverified.

Version0.28.36 corrects the next captured failure: standard RE5 materials can
have no optional effect directory and four disabled optional technique slots
while their ordinary shader continues to draw. The0.28.35 capture passed the
renderer check, then rejected that valid state in all 107 captured render
rejections. Both original default player material sets confirm the authored
null directory. The candidate preserves ordinary parameter bounds and
qualifies optional GPU copies only for active techniques that need them.
Install the full module and reopen the 0.28.36 overlay; new proof counts 5904 (core)
and 10813 (full) deliberately reject older FPS modules. Console appearance
after this correction is still unverified.

Version0.28.35 corrects the exact RE5 rejection identified in the0.28.34
capture: the live Switch renderer uses concrete table0x1AAB7C0 after its base
constructor, while the candidate incorrectly required temporary base table
0x1CD4560. Both originals have the same virtual scene implementation and worker
layout. The strengthened profile separately authenticates this construction
and dispatch. Install the complete matching module and reopen the35overlay;
older first-person guard counts are deliberately rejected by this reader.
This closes the captured admission failure, not console visual acceptance.

Version0.28.34 added opt-in evidence for the rejected0.28.33 presentation.
With **Monitor** enabled, the existing bounded capture records camera-sample
and scene outcomes separately, including a rejected source location and the
last native value already read by that check. Records remain readable after
pausing. Monitor starts Off; no new journal or background thread is added.
The separate RE4 defect and RE5 presentation beyond the corrected renderer gate remain unverified.

The0.28.33 implementation attempts visible native arms and the current qualified
weapon through the existing **First-person view** switch. Ordinary hold and
reload stay at the lower right, including reload while holding aim. Aiming and
firing use a smooth centered composition with native animation. Enable the
setting separately for each local player. The actual native-hit marker still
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
   with **L/R**, then **Install / update mod**.
3. Restart RE5. In Uberhand/Tesla select **RE5 Controls**, then **Connect to RE5**.
   Return to the overlay list and select RE5 Controls again after an overlay
   update to unload any cached older copy. Check candidate version **0.28.37**.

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
