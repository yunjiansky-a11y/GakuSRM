"""Package an existing x64 DLL and the pinned base UI from the project's v0.3.0 archive."""
import argparse, hashlib, json, re, zipfile
from pathlib import Path

root = Path(__file__).resolve().parents[1]
base_hash = '18034175a814825c4faa94d46b1c722804ea6cb97526d204d16e6b84e5f4afd8'

def digest(data):
    return hashlib.sha256(data).hexdigest()

def build(base, patch=None, commit=None):
    if digest(base.read_bytes()) != base_hash:
        raise ValueError('Unexpected UI archive hash')
    version = re.search(r'"gakusrm", "GakuSRM", "([^"]+)"', (root/'src/GakuSRM.cpp').read_text(encoding='utf8'))[1]
    dest = root/'dist'/f'GakuSRM-{version}-win64.zip'
    payload = {name:(root/name).read_bytes() for name in (
        'dist/GakuSRM.dll','ui/picker.js','ui/instances.html','install.ps1','install.cmd',
        'verify-game.ps1','README.md','LICENSE','CHANGELOG.md','docs/validation40.md','docs/v0.4.0.md','docs/v0.4.1.md','docs/interface.png')}
    for name in ('ids.i32','instances.bmp','objects.json','selected.bmp'):
        payload['sample/'+name]=(root/'sample'/name).read_bytes()
    if version.encode() + b'\0' not in payload['dist/GakuSRM.dll']:
        raise ValueError('Rebuild the DLL for '+version)
    if ("current='"+version+"'").encode() not in payload['ui/picker.js']:
        raise ValueError('Update the panel version before packaging '+version)
    with zipfile.ZipFile(base) as archive:
        for f in archive.infolist():
            name = f.filename.replace('\\','/').removeprefix('GakuSRM_v0.3.0/')
            if f.is_dir() or not (name.startswith('GakuSRM.UI/') or name=='GakuSRM_naming.tsv'):
                continue
            payload['base/'+name] = archive.read(f)
    entries = json.loads(payload['base/GakuSRM.UI/audio/manifest.json'])['items']
    if len(entries)!=317 or any(not payload.get('base/GakuSRM.UI/audio/'+e['file']) for e in entries):
        raise ValueError('Missing audio')
    if patch:
        if not commit or not re.fullmatch('[0-9a-f]{40}',commit):
            raise ValueError('Supply a base commit')
        payload['source/changes.patch']=patch.read_bytes()
        payload['source/BASE.txt']=f'Base commit {commit}\nApply changes.patch with git apply at the repository root.\n'.encode()
    payload['SHA256SUMS.txt']=''.join(f'{digest(payload[k])}  {k}\n' for k in sorted(payload)).encode()
    with zipfile.ZipFile(dest,'w',zipfile.ZIP_DEFLATED) as z:
        for name,data in payload.items():
            z.writestr(name,data)
    with zipfile.ZipFile(dest) as z:
        if z.testzip():
            raise ValueError('Archive verification failed')
    print(dest)

if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('base',type=Path)
    cli.add_argument('--patch',type=Path)
    cli.add_argument('--commit')
    build(**vars(cli.parse_args()))
