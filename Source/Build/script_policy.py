"""Reject unexpected script paths and identities, even in nested staging folders."""
import argparse
from pathlib import Path
import re

PACKAGE = {'BSSCoreController', 'BSSPlayerAlias', 'BSSPickReference', 'BSSMCM', 'BSSMeterWidget', 'BSSNative', 'BSSOSLBridge', 'BSSDeviceLibrary','BSSMeterEvents','BSSFurniture','BSSWearable','BSSWearablePick','BSSPickNative'}

def check(root, isolated=False):
    names = PACKAGE
    if isolated:
        # Only the internal regression build has the additional adapter fixtures.
        from wearable_entries import CHILDREN
        names = PACKAGE | set(CHILDREN)
    expected = {path.casefold(): name for name in names
                for path in (f'Scripts/{name}.pex', f'Source/Scripts/{name}.psc')}
    found = set()
    errors = []
    for path in root.rglob('*'):
        if path.suffix.lower() not in {'.psc', '.pex'}:
            continue
        rel = path.relative_to(root).as_posix()
        key = rel.casefold()
        if key not in expected or key in found or path.is_symlink():
            errors.append('unexpected script ' + rel)
            continue
        found.add(key)
        name = expected[key].lower()
        data = path.read_bytes()
        if key.endswith('.psc'):
            match = re.search(rb'(?im)^\s*scriptname\s+(\w+)', data.removeprefix(b'\xef\xbb\xbf'))
            valid = match and match[1].lower() == name.encode()
        else:
            size = int.from_bytes(data[16:18], 'big')
            original = data[18:18+size].replace(b'\\',b'/').split(b'/')[-1].lower()
            valid = (data[:8] == bytes.fromhex('fa57c0de03020001') and
                     original == (name + '.psc').encode() and name.encode() in data.lower())
        if not valid:
            errors.append('wrong script identity ' + rel)
    errors.extend('missing ' + k for k in sorted(expected.keys()-found))
    if errors:
        raise ValueError('\n'.join(errors))
    print(f'PASS {len(names)} owned PSC/PEX pairs')

def check_payload(root):
    """Check complete loose-file assemblies. Never accept extra loaders or nested archives."""
    check(root)
    expected = {'DeviousMechanics.esp', 'Seq/DeviousMechanics.seq',
                'Interface/Translations/DeviousMechanics_english.txt',
                'Interface/Translations/DeviousMechanics_chinesesimp.txt',
                'SKSE/Plugins/DeviousMechanics.dll', 'SKSE/Plugins/DeviousMechanics.ini',
                'SKSE/Plugins/DeviousMechanics.json'}
    expected.update(f'{folder}/{name}.{ext}' for name in PACKAGE
                    for folder,ext in [('Scripts','pex'),('Source/Scripts','psc')])
    actual = set()
    for path in root.rglob('*'):
        if path.is_symlink():
            raise ValueError(f'Unexpected link: {path}')
        if not path.is_file():
            continue
        rel = path.relative_to(root).as_posix()
        actual.add(rel)
        if rel not in expected:
            raise ValueError(f'Unexpected file: {rel}')
        raw = path.read_bytes().lower()
        if any(marker in raw for marker in (b'dm2b', b'dmobserver', b'dm_zadlibs', b'mechanics-b-probe', b'dd inititemimpl', b'questtrial', b'dd bindings before', b'dd quest binding')):
            raise ValueError(f'Research reference: {rel}')
    if expected != actual:
        raise ValueError(f'Missing payload files: {sorted(expected-actual)}')
    print('PASS owned file list and research reference checks')


if __name__ == '__main__':
    cli = argparse.ArgumentParser()
    cli.add_argument('folder', type=Path)
    cli.add_argument('--isolated', action='store_true')
    args = cli.parse_args()
    check(args.folder, args.isolated)
