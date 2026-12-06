"""packaging/steam/make_depot.py on made-up packages: what is kept, what is left out and why.
Run: python3 -I tests/steam/test_make_depot.py (also in the checks workflow)."""
import hashlib, json, pathlib, subprocess, sys, tempfile, zipfile

REPO = pathlib.Path(__file__).resolve().parents[2]
TOOL = REPO / 'packaging/steam/make_depot.py'
failures = 0


def check(cond, what):
    global failures
    if not cond:
        failures += 1
        print('FAILED:', what)


def make_zip(path, files):
    with zipfile.ZipFile(path, 'w') as z:
        for name, data in files.items():
            z.writestr(name, data)


def run(tmp, runtime_zips, native_zip, anr_zip, facts):
    (tmp / 'facts.json').write_text(json.dumps(facts))
    args = [sys.executable, '-I', str(TOOL), '--program-dir', str(tmp / 'program'), '--native-zip', str(native_zip),
            '--anr-zip', str(anr_zip), '--out', str(tmp / 'depot'), '--pe-facts', str(tmp / 'facts.json'), '--version', '1.0.0']
    for z in runtime_zips:
        args += ['--runtime-zip', str(z)]
    return subprocess.run(args, capture_output=True, text=True)


with tempfile.TemporaryDirectory() as t:
    tmp = pathlib.Path(t)
    nvidia = {
        'Veyra/veyra_qml_ui.exe': b'veyra launcher',
        'Veyra/veyra_update_worker.exe': b'veyra updater',
        'Veyra/Qt6Core.dll': b'qt',
        'Veyra/media/startup-music.mp3': b'music',
        'Veyra/runtime/experimental/nvngx_dlss.dll': b'dlss sr',
        'Veyra/runtime/experimental/nvngx_dlssg.dll': b'dlss fg',
        'Veyra/runtime/experimental/nvngx_dlssnr.dll': b'community nr',
        'Veyra/runtime/experimental/nr-ampere/nvngx_dlssnr.dll': b'community nr ampere',
        'Veyra/runtime/experimental/dlssg-kernels/k4000.ptx': b'kernel',
        'Veyra/runtime/experimental/vfg/NVVideoEffects.dll': b'vfx',
        'Veyra/runtime/experimental/nvngx_vsr.dll': b'vsr',
        'Veyra/runtime/experimental/nvngxruntime.dll': b'ngx runtime',
        'Veyra/runtime/experimental/amd_fidelityfx_dx12.dll': b'ffx nv',
    }
    amd = {
        'Veyra/veyra_qml_ui.exe': b'veyra launcher',
        'Veyra/Qt6Core.dll': b'qt',
        'Veyra/runtime/amd-nr/model.bin': b'nvidia model on amd',
        'Veyra/runtime/experimental/amd_fidelityfx_dx12.dll': b'ffx amd different',
        'Veyra/runtime/experimental/amd_fidelityfx_vk.dll': b'ffx vk',
    }
    make_zip(tmp / 'nv.zip', nvidia)
    make_zip(tmp / 'amd.zip', amd)
    prog = tmp / 'program'
    (prog / 'qml/Veyra').mkdir(parents=True)
    (prog / 'VeyraPushFPS.exe').write_bytes(b'ours')
    (prog / 'qml/Veyra/Main.qml').write_text('Item {}')
    (prog / 'Install-PushFPS.ps1').write_text('installer')
    native_files = {'PushFPS Native.exe': b'app', 'pushfps-native-dxgi.dll': b'dll', 'LICENSE': b'GPL'}
    make_zip(tmp / 'native.zip', native_files)
    anr_folder = 'game/OptiScaler/custom/Apex Neural Rendering FG/dlssg/'
    make_zip(tmp / 'anr.zip', {anr_folder + 'nvngx_dlssg.dll': b'anr', anr_folder + 'programs/a/pack.nrx': b'pack',
                               'game/dxgi.dll': b'optiscaler', 'install.cmd': b'x'})
    sig = 'CN=NVIDIA Corporation, O=NVIDIA Corporation, L=Santa Clara, S=California, C=US'
    facts = {
        'runtime/experimental/nvngx_dlss.dll': {'company': 'NVIDIA Corporation', 'signed': True, 'signer': sig},
        'runtime/experimental/nvngx_dlssg.dll': {'company': 'NVIDIA Corporation', 'signed': False, 'signer': ''},
        'runtime/experimental/nvngxruntime.dll': {'company': 'NVIDIA Corporation', 'signed': True, 'signer': sig},
        'runtime/experimental/amd_fidelityfx_dx12.dll': {'company': 'Advanced Micro Devices, Inc.', 'signed': True, 'signer': 'CN=AMD'},
        'Qt6Core.dll': {'company': 'The Qt Company Ltd.', 'signed': True, 'signer': 'CN=Qt'},
    }

    # The pins in packaging/native.json and anr.json do not match the made-up packages: refused.
    r = run(tmp, [tmp / 'nv.zip', tmp / 'amd.zip'], tmp / 'native.zip', tmp / 'anr.zip', facts)
    check(r.returncode != 0 and 'native.json' in (r.stderr + r.stdout), 'a PushFPS Native package that does not match its pin is refused')

    # With pins that match (a copy of the tool beside its own pins).
    work = tmp / 'repo'
    (work / 'packaging/steam').mkdir(parents=True)
    (work / 'packaging/steam/make_depot.py').write_bytes(TOOL.read_bytes())
    (work / 'packaging/steam/depot-policy.json').write_bytes((REPO / 'packaging/steam/depot-policy.json').read_bytes())
    sha = lambda p: hashlib.sha256(p.read_bytes()).hexdigest()
    native = json.loads((REPO / 'packaging/native.json').read_text())
    native['sha256'] = sha(tmp / 'native.zip')
    (work / 'packaging/native.json').write_text(json.dumps(native))
    anr = json.loads((REPO / 'packaging/anr.json').read_text())
    anr['sha256'] = sha(tmp / 'anr.zip')
    anr['runtime_sha256'] = hashlib.sha256(b'anr').hexdigest()
    (work / 'packaging/anr.json').write_text(json.dumps(anr))
    TOOL = work / 'packaging/steam/make_depot.py'
    r = run(tmp, [tmp / 'nv.zip', tmp / 'amd.zip'], tmp / 'native.zip', tmp / 'anr.zip', facts)
    check(r.returncode == 0, 'the depot is made: ' + r.stderr[-400:])
    depot = tmp / 'depot'
    have = {p.relative_to(depot).as_posix() for p in depot.rglob('*') if p.is_file()}
    manifest = json.loads((tmp / 'depot-manifest.json').read_text())
    why = {x['path']: x['why'] for x in manifest['left_out']}
    check('VeyraPushFPS.exe' in have and 'qml/Veyra/Main.qml' in have and 'Qt6Core.dll' in have, 'the program and Qt are in')
    check('veyra_qml_ui.exe' not in have and 'veyra_update_worker.exe' not in have and 'Install-PushFPS.ps1' not in have,
          "Veyra's launcher, its updater and the installer are not")
    check('runtime/experimental/nvngx_dlss.dll' in have, 'a signed DLSS runtime with its licence named is in')
    check('runtime/experimental/nvngx_dlssg.dll' not in have and 'not an NVIDIA original' in why.get('runtime/experimental/nvngx_dlssg.dll', ''),
          'an unsigned NVIDIA file is left out')
    check('runtime/experimental/nvngxruntime.dll' not in have and 'without a licence' in why.get('runtime/experimental/nvngxruntime.dll', ''),
          'a signed NVIDIA file whose licence is not named is left out')
    for rel in ('runtime/experimental/nvngx_dlssnr.dll', 'runtime/experimental/nr-ampere/nvngx_dlssnr.dll',
                'runtime/experimental/dlssg-kernels/k4000.ptx', 'runtime/experimental/vfg/NVVideoEffects.dll',
                'runtime/experimental/nvngx_vsr.dll', 'runtime/amd-nr/model.bin', 'media/startup-music.mp3'):
        check(rel not in have and rel in why, f'{rel} is left out with a reason')
    check('runtime/experimental/amd_fidelityfx_vk.dll' in have, "a file only the AMD package has is added")
    check((depot / 'runtime/experimental/amd_fidelityfx_dx12.dll').read_bytes() == b'ffx nv'
          and 'runtime/experimental/amd_fidelityfx_dx12.dll' in manifest['runtime_conflicts_kept_from_first_package'],
          "a file both packages have stays the first package's and is listed")
    check({'native/PushFPS Native.exe', 'native/pushfps-native-dxgi.dll', 'native/LICENSE', 'native/PUSHFPS-NATIVE-VERSION.txt'} <= have,
          'PushFPS Native is built in with its version record')
    check('runtime/experimental/anr/nvngx_dlssg.dll' in have and 'runtime/experimental/anr/programs/a/pack.nrx' in have,
          "ANR's own folder is in")
    check(not any(h.rsplit('/', 1)[-1] in ('dxgi.dll', 'install.cmd') for h in have), "OptiScaler and ANR's installers are not")
    entry = {f['path']: f for f in manifest['files']}
    check('licence' in entry['runtime/experimental/nvngx_dlss.dll'] and entry['native/LICENSE']['source'].startswith('native:'),
          'the manifest names licences and sources')

    # A package with a path that leaves the folder is refused.
    make_zip(tmp / 'evil.zip', {'Veyra/veyra_qml_ui.exe': b'x', '../escape.dll': b'x'})
    r = run(tmp, [tmp / 'evil.zip'], tmp / 'native.zip', tmp / 'anr.zip', facts)
    check(r.returncode != 0 and 'refusing' in (r.stdout + r.stderr), 'an entry outside the folder is refused')
    check(not (tmp / 'escape.dll').exists(), 'and nothing was written outside')

print('ALL PASSED (0 failures)' if not failures else f'{failures} FAILED')
sys.exit(1 if failures else 0)
