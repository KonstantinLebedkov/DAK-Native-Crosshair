"""Extract local Vortex 2.10.1 adapter sources for the installer regression checks.

Usage: python Working/Installer-Fix-3.3.0/prepare_vortex_sources.py [app.asar]
Reads the installed application; writes only ignored local test inputs.
"""
from pathlib import Path
import sys, json, struct

root = Path(__file__).resolve().parents[2]
archive = Path(sys.argv[1]) if len(sys.argv) > 1 else Path('C:/Program Files/Vortex/resources/app.asar')
with archive.open('rb') as stream:
    header = struct.unpack('<4I', stream.read(16))
    tree = json.loads(stream.read(header[3]))
    entry = tree['files']['renderer.js.map']
    stream.seek(8 + header[1] + int(entry['offset']))
    source_map = json.loads(stream.read(entry['size']))

targets = {
    'installer_fomod_shared/delegates/SharedDelegates.ts': 'Source/Installer-Fix-3.3.0/SharedDelegates.ts',
    'mod_management/InstallManager.ts': 'Source/Release-2.2.0/Vortex/src/extensions/mod_management/InstallManager.ts',
    'mod_management/constants.ts': 'Source/Release-2.2.0/Vortex/src/extensions/mod_management/constants.ts',
}
found = set()
for name, text in zip(source_map['sources'], source_map['sourcesContent']):
    if text is None:
        continue
    normalized = name.replace('\\', '/')
    for suffix, destination in targets.items():
        if normalized.endswith(suffix):
            assert suffix not in found, f'Ambiguous source: {suffix}'
            target = root / destination
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_text(text, encoding='utf-8')
            found.add(suffix)
assert found == set(targets), f'Missing Vortex sources: {set(targets) - found}'
print('Prepared three local Vortex sources; no game or manager state changed.')
