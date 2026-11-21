"""Package only this project's allowlisted binaries; never game files or keys."""
from pathlib import Path
import hashlib
import json
import shutil
import zipfile
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT))
from tools.version import get_version
OUT = ROOT / 'build'


def package() -> None:
    config = json.loads((ROOT / 'project.json').read_text(encoding='utf-8-sig'))
    if config.get('sd_directory') != 're4-controls':
        raise ValueError('Review package allowlist for a different SD directory')
    nro = OUT / 're4-controls.nro'
    own = list((OUT / 'forwarder').glob('*.nsp'))
    if not own:
        from tools.launcher_bundle import export_nsp
        target=OUT/'forwarder/RE4-Controls-HOME.nsp'
        export_nsp((ROOT/'assets/home-launcher.bin').read_bytes(),target)
        own=[target]
    if len(own) != 1:
        raise RuntimeError('Build this project\'s own forwarder first')
    prefix = 'atmosphere/contents/010099A00BC1E000/exefs/'
    files = {
        prefix + 'subsdk9': OUT / 'experimental' / prefix / 'subsdk9',
        prefix + 'main.npdm': OUT / 'experimental' / prefix / 'main.npdm',
        'switch/.overlays/re4-controls.ovl': OUT / 'experimental/switch/.overlays/re4-controls.ovl',
        'atmosphere/contents/01002A000CD48000/exefs/subsdk9':OUT/'experimental/atmosphere/contents/01002A000CD48000/exefs/subsdk9',
        'atmosphere/contents/01002A000CD48000/exefs/main.npdm':OUT/'experimental/atmosphere/contents/01002A000CD48000/exefs/main.npdm',
        'switch/.overlays/re6-controls.ovl':OUT/'experimental/switch/.overlays/re6-controls.ovl',
        'atmosphere/contents/010018100CD46000/exefs/subsdk9':OUT/'experimental/atmosphere/contents/010018100CD46000/exefs/subsdk9',
        'atmosphere/contents/010018100CD46000/exefs/main.npdm':OUT/'experimental/atmosphere/contents/010018100CD46000/exefs/main.npdm',
        'switch/.overlays/re5-controls.ovl':OUT/'experimental/switch/.overlays/re5-controls.ovl',
        f'switch/{config["sd_directory"]}/bridge.nro': nro,
        f'switch/{config["sd_directory"]}/game.nro': nro,
        'install/re4-controls-forwarder.nsp': own[0],
        'README-install.md': ROOT / 'docs/installation.md',
        'README-re6-graphics.md':ROOT/'docs/re6-graphics.md',
        'README-re5-controls.md':ROOT/'docs/re5-controls.md',
        'licenses/MIT.txt': ROOT / 'LICENSE',
        'licenses/exlaunch-GPL2.txt': ROOT / 'third_party/exlaunch/LICENSE',
        'licenses/libtesla-GPL2.txt': ROOT / 'third_party/libtesla/LICENSE',
        'licenses/Switch-Debug-Kit-MIT.txt': ROOT / 'third_party/switch-debug-kit/LICENSE',
        'licenses/nx-ovlloader-GPL2.txt': ROOT / 'third_party/nx-ovlloader/LICENSE.md',
        'licenses/graphics-NOTICES.txt': ROOT / 'third_party/graphics-NOTICES.txt',
        'licenses/graphics-preview-NOTICES.md':ROOT/'assets/graphics/SOURCES.md',
        'licenses/Liberation-Serif-OFL.txt':ROOT/'assets/fonts/liberation-serif/LICENSE',
        'licenses/NTON-GPL3.txt': ROOT / 'third_party/NTON-GPL3.txt',
    }
    manifest = {'status': f'experimental; {get_version()} native RE4/RE5 first-person candidate; console first-person acceptance pending; reported console rendering failure under investigation',
                'version': get_version(),
                'features': ['actual loaded module version in overlays; one full mod-and-overlay installation action',
                             'native RE4/RE5 first-person arms and qualified weapons: lower-right hold/reload, smooth centered aim/fire',
                             'RE5 per-player first-person views and qualified wp02 handgun flash; other effects retain native handling',
                             'RE5 independent local-player controls, Modern/free/first-person camera and gyro',
                             'RE5 shared AF16x, SMAA and matched 1.75x far/frustum Quality graphics with full-restart guidance',
                             'RE5 owned module/overlay installation and independent Custom profile preservation',
                             'proportional turning and walking', 'camera/aim sensitivity',
                             'TMP ordinary firing readiness recovery for both gyro and unified stick, preserving sensor backlog draining',
                             'smooth RE6 grenade-aim lens widening before native wall collision, with truthful partial spot clipping and redder center',
                             'normal native Leon bone-effect ownership accepted without suppressing native effects or weakening unknown-owner guards',
                             '21px native firepower caption, native localized prefix for recognized item-name banks, licensed fallback otherwise',
                             'separate gameplay and attache appearance bindings, bounded shoulder/head corrections, complete owned donor hands and standalone Krauser knife',
                             'bounded appearance loading-stage/progress and D-pad popup publication/render diagnostics',
                             'authenticated read-only overlay TCP28773 snapshots while hidden, host snapshot/watch client and ordered GPU-cache observations',
                             'localized character appearance waiting-stage diagnostics with bounded model and bone-count observations',
                             'D-pad weapon names with shared light mist, 500ms fade in, 2s hold and 500ms fade out; latest equip replaces old text',
                             'current upgraded firepower below hovered firearm name in the attache case',
                             'skip-confirmation pickup fade suppression and one native short firearm acquisition sound',
                             'optional gameplay character appearances over Leon with live overlay selection and separate applied status',
                             'camera pitch and free-orbit continuity during D-pad weapon changes',
                             'optional soft grenade explosion prediction after bounces and native fuse, with compact live menu preview',
                             'optional D-pad cycling of owned weapon instances and distinct available grenade types',
                             'optional native pickup confirmation skip, startup logo button skip and aiming sway removal',
                             'enemy health display with 200ms appearance and 300ms disappearance',
                             'additive firearm-aim gyro', 'English/Russian settings',
                             'four stick response curves', 'themed reloadable installer',
                             'separate right-stick aiming','10ms gyro average and angular deadzone','public GitHub OTA updates',
                             '20-button mapping including menus/QTE','adjustable camera return and free 360 orbit',
                             'native-default graphics: filtering, handheld SSAA, object culling and shadows',
                             'independent controls profiles and RE4 Default/Custom/Quality graphics presets',
                             'RE application icon, original in-app RE4 emblem and full-restart instructions for graphics',
                             'managed own HOME exit before UI teardown with visible request errors',
                             'configured stick deadzone hatching and live gyro debug settings on a static scene',
                             'preview horizontal direction matched to native aim without changing gyro settings',
                             'separate measured-reference RE6 controls preset with faster overview and slower aiming',
                             'optional first-person camera and projected dot/crosshair',
                             'optional native-budget Leon movement while aiming, using knife or ordinary reload',
                             'all ordinary Leon reload families with left-stick movement and unified right-stick steering',
                             'playable Ashley unified movement/look and Leon-style rear shoulder camera in the RE6 profile',
                             'fixed RE6 shoulder screen framing with wall-safe native horizontal follow correction',
                             'strict known0.16.1 manual-module ownership migration after overlay-only installation',
                             'native Default, measured RE6 and Custom controls in the first inline profile row',
                             'frame-clock gyro interpolation and guarded native raise pitch continuity',
                             'native firearm/knife pitch range and six verified moving-fire weapon families',
                             'stationary sniper scopes with smooth right-stick/gyro aiming and left-stick zoom',
                             'grouped settings and root-only language selection',
                             'live reticle shape and size picture preview',
                             'illustrated RE4/RE6 graphics settings in installer and both overlays',
                             'separate RE6 Graphics overlay with Native defaults, AF2x-16x and fixed native FXAA3'],
                'verified': ['user confirmed 0.28.27 RE5 Modern camera, vertical stick, stable framing and movement while aiming/shooting, using the knife and reloading; installed legacy build, attached Joy-Con, player1',
                             'user confirmed 0.26.8 ordinary/Krauser knife visibility and case right-stick rotation',
                             'user confirmed 0.26.7 live appearance switching and native weapon captions',
                             '0.17.1 network deployment verified by exact NRO SHA256 and new process; user confirmed basic HOME exit',
                             'user confirmed 0.16.1 working on Switch after deployment',
                             'user confirmed RE4 AF16x after a full game restart',
                             'user confirmed movement/camera/aim in 0.2.0',
                             'RE6 console capture:1437 valid synchronized samples without loss in0.11.2',
                             'user accepted RE6 preset in RE4 in0.12.0;1495-sample baseline without loss',
                             'user confirmed additive aim-only gyro, vertical range, help and speed caps in 0.2.2',
                             'overlay UI on existing Uberhand',
                             'user confirmed themed installer and mod installation in 0.3.0',
                             'user confirmed EN/RU, four curves and removed walk-speed menu in 0.3.0',
                             'user confirmed gyro filter/speed/deadzone and automatic HOME icon in 0.3.1',
                             'user confirmed right-stick aim zero/variable-speed behavior in 0.4.0',
                             'user confirmed restored game startup after hook-pool fix',
                             'diagnostic sticks/gyro on console', 'NRO changed-image reload and new PID', 'cold-launch credential'],
                'pending': ['0.28.38 replaces the captured RE5 fixed model-count rejection with anatomy and native LOD qualification; actual first-person visuals need console verification and the separate RE4 defect remains open',
                            'first-person console alignment, close walls, native animation, frame cost and separate player/weapon/costume acceptance in RE4 and RE5',
                            'RE5 split-screen, latest main, other controllers and first-person transitions beyond the installed legacy player1 hardware check',
                            '0.27.1 overlay discovery, actual weapon archive/method qualification, height-relative camera/case framing and corrected first-name HUD placement',
                            '0.27.0 natural proportions/held attachments, Krauser blade direction, gauge-only spare ammo, extra attack square, cosmetic health-panel names and opt-in launch diagnostics',
                            '0.24.1 sustained TMP aim recovery',
                            '0.18.2 shoulder framing comfort, full character animations and wall obstruction on hardware',
                            '0.18.1 playable Ashley shoulder framing, movement, character switches and wall/interaction transitions',
                            '0.18.0 all ordinary weapon reloads, left-stick movement and right-stick steering on hardware',
                            '0.17.0 Quality/Custom profile switching and RE HOME icon hardware acceptance',
                            '0.17.0 live gyro debug, both entries and configured stick deadzone display on hardware',
                            '0.17.2 preview horizontal direction on hardware, tokenless/cold HOME exit and rejected-exit retry',
                            'exhaustive per-weapon, scripted-state and controller coverage beyond basic 0.16.1 acceptance',
                            '0.15.1 root-relative shoulder framing comfort and wall behavior on hardware',
                            'RE6 graphics visual and performance hardware acceptance',
                            '0.13 gyro/raise polish and ordinary reload movement hardware acceptance',
                            'anonymous OTA installation on console',
                            'graphics visual/performance hardware acceptance',
                            'independent profile switching hardware acceptance',
                            'first-person placement, visibility and aim transitions on hardware',
                            'projected reticle and native gait/collision/attack hardware acceptance',
                            'free camera and button mapping hardware acceptance',
                            'special weapons and all gameplay contexts', 'controller switch in game'],
                'files': {name: hashlib.sha256(path.read_bytes()).hexdigest() for name, path in files.items()}}
    destination = OUT / 're4-controls-experimental.zip'
    local = OUT / 'local-sd'
    # Rebuild this generated tree so removed optional artifacts cannot linger
    # and overwrite an existing console's overlay menu on a later copy.
    if local.exists():
        if local.resolve().parent != OUT.resolve() or local.name != 'local-sd':
            raise RuntimeError('Unexpected generated SD tree path')
        shutil.rmtree(local)
    with zipfile.ZipFile(destination, 'w', zipfile.ZIP_DEFLATED) as archive:
        for name, path in files.items():
            archive.write(path, name)
            target = local / name
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(path, target)
        archive.writestr('manifest.json', json.dumps(manifest, indent=2) + '\n')
    token = local / f'switch/{config["sd_directory"]}/token.txt'
    if (ROOT/'data/token.txt').is_file():shutil.copy2(ROOT / 'data/token.txt', token)
    (OUT / 'manifest.json').write_text(json.dumps(manifest, indent=2) + '\n')
    print('Public package:', destination)
    print('Local SD tree (credential copied only when configured):', local)


if __name__ == '__main__':
    package()
