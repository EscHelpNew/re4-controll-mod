# RE4 / RE5 native first-person presentation

Status: user approved the native-model design on2026-11-19; subsequent instruction explicitly keeps reload presentation in the lower-right corner.

## Кратко для согласования

- В RE4 и RE5 остаётся существующий переключатель первого лица.
- При обычном обзоре видны руки и текущее оружие справа внизу; камера устойчива
  при ходьбе и поворотах.
- При наведении оружие плавно переходит к центру, при стрельбе остаётся там;
  отдача сохраняет свою анимацию. При перезарядке оружие остаётся справа внизу
  с видимой анимацией рук, даже при удержании наведения. После завершения наведения оружие
  плавно возвращается в угол.
- Рисуются штатные 3D-модели. Ракурс должен соответствовать реальному попаданию;
  урон, длительность действий и столкновения остаются штатными.
- Оптические прицелы сохраняют свой режим и увеличение. Переход в обычное третье
  лицо возвращает проверенное управление и камеру0.28.32.
- Для RE5 учитываются оба локальных игрока; фактическая проверка каждого вида
  и костюма выполняется отдельно. Первый новый кандидат —0.28.33.

Это предлагаемый результат и способ работы. Отдельные проверки движков ниже
нужны до вмешательства в отрисовку; готовность полноценного режима пока не заявляется.

## Requested result

Replace the existing first-person presentation in RE4 and RE5 with visible native
hands/forearms and the current weapon. During ordinary movement the weapon stays
at the lower right. Aiming brings its sight line smoothly to screen center;
firing retains that centered aiming composition with visible recoil. Reloading
uses the lower-right presentation even when the aim button remains held. Returning
to ordinary movement brings it back to the corner. Keep the existing first-person
toggle in each game, English/Russian UI and the existing player selection.

This is a rendering and camera change, with the game's weapon damage, shot timing,
collision, reload duration and attack logic remaining authoritative.

## Existing implementation and evidence

RE4 places QFPS eyes at actor-local height1700, preserves native direction and
suppresses the entire player in main SceneSubmit. It has no first-person arms
pass. Existing appearance rendering has owned descriptor/palette buffers,
qualified model/held-weapon ownership, render slots and GPU lifetime handling.
Native CharacterDraw consumes an explicit view matrix and queues copied matrices.
Separate native hands exist, but forearms/sleeves can share body geometry: merely
keeping hands visible is insufficient for the reference images. Skin selectors
are not triangle indices; packed strip/fan topology, material/UV streams and
native consumers must be proved before constructing an arm subset. Existing
render slots/GPU ownership cannot be reused with unchanged Leon-only assumptions. The appearance
adapter's Leon assumptions must not be generalized to actual Ada without proof.

RE5 moves the final camera to its native head/eye anchor. It has no local-view
body/head suppression or separate arm/weapon presentation. The accepted third-
person framing and ordinary lateral-movement adapters intentionally exclude first
person. Native render routes have been identified; mesh anatomy and buffer/view
ownership still need qualification for both exact executable profiles.

## Approaches

1. **Recommended: draw native arm/weapon subsets with an owned camera-relative
   presentation.** Reuse current models/materials and native animation results,
   isolating all presentation data from gameplay bones, emitters and shared GPU
   palettes. This fits the existing installer and preserves the installed game
   and translation. Native arm isolation and draw ownership require proof before
   implementation. The user approved this approach with the written design.
2. **Custom first-person model/animation assets.** Can provide purpose-built
   forearms/iron sights, but requires a separate licensed asset set and weapon/
   costume animation work. No such supplied assets exist in this project.
3. **Camera adjustment alone.** Existing implementation already takes this
   approach; it cannot supply stable visible hands/forearms and centered weapon
   composition, so it does not meet the requested result.

## Presentation behavior

- Use the active character's current weapon and qualified native arm geometry.
  Preserve visible recoil, magazine/bolt and reload movements; keep the camera
  independent of head animation bobbing.
- Proposed builder default: a180ms smooth transition between resting and aimed
  presentation. Aim/fire state, not an instantaneous button sample, owns the
  centered pose through shot recovery. Native animation detail is not frozen.
- Reload action overrides aim/fire presentation immediately to the lower-right
  anchor and retains native hand/weapon reload animation. Holding aim does not
  recenter the weapon until the native reload action finishes.
- Define placement relative to the player's own viewport, not whole-screen
  pixels. Resting grip is approximately80% across/85% down; aimed grip stays
  below center while the weapon sight line crosses the center. Exact class-
  specific scale/offsets require native geometry and console tuning.
- Use the actual qualified weapon ray/target to align the aimed view and verify
  its projected hit point. Preserve native muzzle collision and projectile
  origin; a centered decorative crosshair is not evidence of correct aiming.
- Preserve native scoped sight/zoom ownership and stationary scoped movement.
  Knife, grenade and reload presentation follow their native action ownership;
  unsupported/scripted transitions must restore their native view cleanly.
- Third-person rendering/controls remain the accepted0.28.32 path while first
  person is disabled. First-person ordinary strafing needs its own qualified
  admission rather than removing the third-person adapter's guards blindly.

## Engine boundaries

The common part should contain only finite camera-basis math, projection-aware
placement and frame-time transition state. Each game's adapter must prove its
own mesh formats, bone mappings, draw pass and ownership.

Arm selection must include real forearms/sleeves without drawing head/torso in
the local view. If native parts mix anatomy, create validated owned vertex/index
subsets; never collapse live bones or mutate the game's collision skeleton.
Use original textures/materials by reference only while their owners remain live.
Prove the native weapon model/chain remains available during non-aim locomotion.
If holstering suppresses its submission, qualify a separate render-only submit
with correct resources; do not force a gameplay aim/weapon state to display it.
Authenticate actual main/shadow pass callers before relying on pass distinctions.
Do not package extracted game geometry/textures into public artifacts.

Clone the draw data and palettes needed by the local view. Do not temporarily
patch shared bone arrays, shared skin buffers or gameplay emitters. Queue lifetime
and GPU fences must protect every owned buffer. Shadows, other players' views,
reflections and cutscenes must retain their correct native models.

For RE5 keep separate actor/generation/action state and GPU storage for both local
players, accepting only the command/view owned by that player. The two supported
main images require independently verified addresses/instructions and the same
strict unknown-build rejection as today. No new always-on monitor or journal.

RE4 actual Leon/Ada and supported cosmetic skins need explicit skeleton/mesh
qualification. RE5 default Chris/Sheva are the initial native evidence targets;
additional costumes require qualified layouts rather than silent assumptions.
If safe arm extraction cannot be proved, report the exact blocker instead of
shipping floating weapons or claiming a complete first-person mode.

## Verification and delivery

Before each engine change, reproduce the current missing/unstable presentation
through the real installed render/camera callbacks. Tests must cover lower-right
placement, centered aiming, time-based transitions, recoil/reload residuals,
viewport/aspect changes, disable/reenable and weapon/actor/room changes, native holster/visibility transitions and rejected
mesh/material/subset layouts. Verify
native gameplay bone/emitter bytes and third-person output remain unchanged.

Run original-image guard/consumer checks, actual callback fixtures, the full
host suite and paired module/overlay/NRO builds. Audit public files/history and
packages. The first changed delivered candidate uses0.28.33 (or a newer unused
version if another candidate was delivered); preserve0.28.32 byte for byte.

Console acceptance is required separately in both games: ordinary movement,
vertical/horizontal look, aim/fire, knife, reload, close walls, native scopes and
return to third person. RE5 player2/split-screen and additional costumes cannot
inherit player1/default-model acceptance. Publish only verified scope and name
any remaining gaps honestly.

## Approval boundary

This document describes the proposed presentation and native research/verification
work. No production hooks, game files, settings or new binaries have been changed.
