"""Builds the VeyraPushFPS Steam depot: the whole program folder, nothing that may not be passed on.

    python -I packaging/steam/make_depot.py --runtime-zip Veyra-<v>-NVIDIA-win64-portable.zip
        [--runtime-zip Veyra-<v>-AMD-win64-portable.zip] --program-dir <release zip>/PushFPS-files
        --native-zip PushFPS-Native-<v>-win64.zip --anr-zip anr-fg-<v>-full.zip
        --out depot [--pe-facts facts.json] [--version 1.0.0]

The layout is what packaging/Install-PushFPS.ps1 makes on a PC (Veyra's runtime package, VeyraPushFPS's own
files over it), with PushFPS Native in native\\ and ANR in runtime\\experimental\\anr, filtered by
depot-policy.json:
  - a path the policy denies is left out (community builds, NVIDIA's Video Effects runtime, files whose
    licence is not confirmed);
  - a program file that names NVIDIA as its maker is kept only when it carries a valid NVIDIA signature and
    the policy names the licence that lets it be passed on;
  - PushFPS Native and ANR are taken only when their packages match the SHA-256 pinned in
    packaging/native.json and packaging/anr.json.
depot-manifest.json lists every file with its size, SHA-256, where it came from and, for NVIDIA files, the
licence; every file left out is listed with its reason. Nothing is downloaded here.

The maker and signature of program files come from Windows (PowerShell, when this runs on Windows) or from
--pe-facts ({"rel/path.dll": {"company": "...", "signed": true, "signer": "CN=NVIDIA Corporation, ..."}}).
Without either, a file whose name says NVIDIA (nv*.dll, *nvngx*) counts as NVIDIA and unsigned: left out.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile
import zipfile

HERE = pathlib.Path(__file__).resolve().parent
REPO = HERE.parent.parent
PE = {'.dll', '.exe', '.sys', '.node', '.pyd'}


def sha256(path: pathlib.Path) -> str:
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for block in iter(lambda: f.read(1 << 20), b''):
            h.update(block)
    return h.hexdigest()


def safe_extract(zip_path: pathlib.Path, to: pathlib.Path, prefix: str = '') -> None:
    """Unpacks members under `prefix` (all when empty) without leaving `to`: no absolute paths, no '..'."""
    with zipfile.ZipFile(zip_path) as z:
        for info in z.infolist():
            name = info.filename.replace('\\', '/')
            if prefix:
                if not name.startswith(prefix):
                    continue
                name = name[len(prefix):]
            if not name or name.endswith('/'):
                continue
            parts = pathlib.PurePosixPath(name).parts
            if name.startswith('/') or any(p in ('..', '') for p in parts) or ':' in parts[0]:
                raise SystemExit(f'{zip_path.name}: refusing the entry {info.filename!r}')
            if (info.external_attr >> 16) & 0o170000 == 0o120000:
                raise SystemExit(f'{zip_path.name}: refusing the link {info.filename!r}')
            dest = to.joinpath(*parts)
            dest.parent.mkdir(parents=True, exist_ok=True)
            with z.open(info) as src, open(dest, 'wb') as out:
                shutil.copyfileobj(src, out)


def runtime_root(tree: pathlib.Path) -> pathlib.Path:
    found = sorted(tree.rglob('veyra_qml_ui.exe'))
    if not found:
        raise SystemExit('the runtime package has an unexpected layout (veyra_qml_ui.exe not found)')
    return found[0].parent


def files_under(root: pathlib.Path) -> dict[str, pathlib.Path]:
    return {p.relative_to(root).as_posix(): p for p in sorted(root.rglob('*')) if p.is_file() and not p.is_symlink()}


def windows_pe_facts(paths: dict[str, pathlib.Path]) -> dict:
    """Maker and Authenticode signature of each file, from Windows itself."""
    script = r'''
$ErrorActionPreference = 'Continue'
$out = @{}
foreach ($line in (Get-Content -LiteralPath $args[0] -Encoding UTF8)) {
    $rel, $p = $line -split "`t", 2
    try {
        $sig = Get-AuthenticodeSignature -LiteralPath $p -ErrorAction Stop
        $out[$rel] = @{ company = [string](Get-Item -LiteralPath $p -ErrorAction Stop).VersionInfo.CompanyName;
                        signed = ($sig.Status -eq 'Valid');
                        signer = $(if ($sig.SignerCertificate) { $sig.SignerCertificate.Subject } else { '' }) }
    } catch {
        # Not readable here: counted as unsigned, so the policy leaves a vendor file out.
        $out[$rel] = @{ company = ''; signed = $false; signer = ''; error = [string]$_.Exception.Message }
    }
}
$out | ConvertTo-Json -Depth 3 -Compress
'''
    with tempfile.TemporaryDirectory() as t:
        listing = pathlib.Path(t) / 'pe.txt'
        listing.write_text('\n'.join(f'{rel}\t{path}' for rel, path in paths.items()), encoding='utf-8')
        ps = pathlib.Path(t) / 'facts.ps1'
        ps.write_text(script, encoding='utf-8-sig')
        # PowerShell 7 first (long paths); Windows PowerShell where it is the only one.
        shell = shutil.which('pwsh') or 'powershell'
        res = subprocess.run([shell, '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', str(ps), str(listing)],
                             capture_output=True, text=True, encoding='utf-8', errors='replace')
        if res.returncode != 0:
            raise SystemExit(f'reading signatures failed ({shell}, exit {res.returncode}):\n{res.stderr[-4000:]}')
        facts = json.loads(res.stdout or '{}')
        bad = {k: v.get('error') for k, v in facts.items() if v.get('error')}
        for k, e in sorted(bad.items())[:20]:
            print(f'signature not read, counted as unsigned: {k}: {e}', file=sys.stderr)
        return facts


def guessed_facts(rels: list[str]) -> dict:
    out = {}
    for rel in rels:
        name = rel.rsplit('/', 1)[-1].lower()
        nvidia = name.startswith('nv') or 'nvngx' in name or 'nvidia' in name or name.startswith('cudart')
        out[rel] = {'company': 'NVIDIA Corporation' if nvidia else '', 'signed': False, 'signer': ''}
    return out


def first_match(rules: list[dict], rel: str):
    for r in rules:
        if re.search(r['pattern'], rel):
            return r
    return None


def build(args) -> int:
    policy = json.loads((HERE / 'depot-policy.json').read_text(encoding='utf-8'))
    native = json.loads((REPO / 'packaging/native.json').read_text(encoding='utf-8'))
    anr = json.loads((REPO / 'packaging/anr.json').read_text(encoding='utf-8'))
    out = pathlib.Path(args.out)
    if out.exists():
        shutil.rmtree(out)
    out.mkdir(parents=True)
    kept: dict[str, dict] = {}
    left: list[dict] = []
    conflicts: list[str] = []

    with tempfile.TemporaryDirectory() as tmp:
        tmp = pathlib.Path(tmp)
        # 1. Veyra's runtime packages: the first is the base; the others add the files it does not have.
        merged: dict[str, tuple[pathlib.Path, str]] = {}
        for i, z in enumerate(args.runtime_zip):
            zp = pathlib.Path(z)
            dest = tmp / f'runtime{i}'
            safe_extract(zp, dest)
            label = 'runtime:' + zp.name
            for rel, path in files_under(runtime_root(dest)).items():
                if rel not in merged:
                    merged[rel] = (path, label)
                elif sha256(merged[rel][0]) != sha256(path):
                    conflicts.append(rel)
        # 2. VeyraPushFPS's own files over them, as the installer copies them.
        program = files_under(pathlib.Path(args.program_dir))
        for rel, path in program.items():
            merged[rel] = (path, 'program')
        for rel in policy['remove_program_files']:
            merged.pop(rel, None)

        # 3. The policy.
        pe_rels = [rel for rel, (_, src) in merged.items() if src != 'program' and pathlib.PurePosixPath(rel).suffix.lower() in PE]
        if args.pe_facts:
            facts = json.loads(pathlib.Path(args.pe_facts).read_text(encoding='utf-8'))
        elif os.name == 'nt' and pe_rels:
            facts = windows_pe_facts({rel: merged[rel][0] for rel in pe_rels})
        else:
            facts = guessed_facts(pe_rels)
        for rel, (path, src) in sorted(merged.items()):
            deny = first_match(policy['deny_paths'], rel)
            if deny:
                left.append({'path': rel, 'source': src, 'why': deny['why']})
                continue
            entry = {'source': src}
            f = facts.get(rel)
            if f and 'nvidia' in (f.get('company') or '').lower():
                allowed = first_match(policy['nvidia_allowed'], rel)
                signed = bool(f.get('signed')) and 'nvidia' in (f.get('signer') or '').lower()
                if not allowed:
                    left.append({'path': rel, 'source': src, 'why': 'an NVIDIA file without a licence named in depot-policy.json that lets it be passed on'})
                    continue
                if not signed:
                    left.append({'path': rel, 'source': src, 'why': 'an NVIDIA file that is not an NVIDIA original (no valid NVIDIA signature)'})
                    continue
                entry['licence'] = allowed['licence']
            kept[rel] = entry
            (out / rel).parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(path, out / rel)

        # 4. PushFPS Native, built in.
        nz = pathlib.Path(args.native_zip)
        if sha256(nz) != native['sha256']:
            raise SystemExit(f'{nz.name} does not match packaging/native.json')
        ndir = out / policy['native']['dir']
        safe_extract(nz, ndir)
        for need in native['required']:
            if not (ndir / need).is_file():
                raise SystemExit(f"PushFPS Native's package has an unexpected layout ({need} not found)")
        (ndir / 'PUSHFPS-NATIVE-VERSION.txt').write_text(
            f"PushFPS Native {native['version']}\nFrom https://github.com/{native['repo']}/releases/tag/{native['tag']}\n"
            f"SHA-256: {native['sha256'].upper()}\n", encoding='utf-8')
        for rel in files_under(ndir):
            kept[policy['native']['dir'] + '/' + rel] = {'source': 'native:' + nz.name, 'licence': 'GPL-3.0 (PushFPS Native, DosukaSOL)'}

        # 5. ANR, with Apex Compute's approval: only ANR's own folder.
        az = pathlib.Path(args.anr_zip)
        if sha256(az) != anr['sha256']:
            raise SystemExit(f'{az.name} does not match packaging/anr.json')
        adir = out / policy['anr']['dir']
        if adir.exists():
            shutil.rmtree(adir)
        safe_extract(az, adir, anr['folder'])
        if not (adir / anr['runtime']).is_file() or sha256(adir / anr['runtime']) != anr['runtime_sha256']:
            raise SystemExit("ANR's runtime file is missing or does not match packaging/anr.json")
        for rel in files_under(adir):
            kept[policy['anr']['dir'] + '/' + rel] = {'source': 'anr:' + az.name, 'licence': policy['anr']['why']}

    # 6. The record.
    files = []
    total = 0
    for rel in sorted(kept):
        p = out / rel
        size = p.stat().st_size
        total += size
        files.append({'path': rel, 'size': size, 'sha256': sha256(p), **kept[rel]})
    manifest = {'product': 'VeyraPushFPS', 'version': args.version, 'files': files, 'left_out': left,
                'runtime_conflicts_kept_from_first_package': conflicts, 'bytes': total}
    (out.parent / 'depot-manifest.json').write_text(json.dumps(manifest, indent=1) + '\n', encoding='utf-8')
    print(f'depot: {len(files)} files, {total / 1e6:.1f} MB; left out: {len(left)}')
    for item in left:
        print(f"  left out: {item['path']} ({item['why']})")
    return 0


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--runtime-zip', action='append', required=True)
    ap.add_argument('--program-dir', required=True)
    ap.add_argument('--native-zip', required=True)
    ap.add_argument('--anr-zip', required=True)
    ap.add_argument('--out', required=True)
    ap.add_argument('--pe-facts')
    ap.add_argument('--version', default='')
    return build(ap.parse_args(argv))


if __name__ == '__main__':
    sys.exit(main())
