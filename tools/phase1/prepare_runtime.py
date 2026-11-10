"""Copy only dependency DLL closure and Qt probe plugins beside built executables."""
import argparse
from pathlib import Path
import re
import shutil
import subprocess

p = argparse.ArgumentParser()
p.add_argument('--binary', type=Path, required=True)
p.add_argument('--dumpbin', type=Path, required=True)
p.add_argument('--qt-prefix', type=Path, required=True)
p.add_argument('--ffmpeg-root', type=Path, required=True)
a = p.parse_args()
root = Path(__file__).resolve().parents[2]
destination = a.binary.resolve().parent
if not destination.is_relative_to(root / 'work'):
    raise SystemExit('Runtime staging is restricted to this project/work')
search = [a.qt_prefix / 'bin', a.ffmpeg_root / 'bin']
queue = [a.binary]
for group in ('platforms', 'mediaservice', 'audio'):
    plugins = a.qt_prefix / 'plugins' / group
    selected = [plugins / 'qwindows.dll'] if group == 'platforms' else sorted(plugins.glob('*.dll'))
    for source in selected:
        target = destination / 'plugins' / group / source.name
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(source, target)
        queue.append(target)
(destination / 'qt.conf').write_text('[Paths]\nPlugins=plugins\n', encoding='utf-8')
seen = set()
while queue:
    binary = queue.pop()
    key = binary.name.lower()
    if key in seen:
        continue
    seen.add(key)
    imports = subprocess.run([str(a.dumpbin), '/dependents', str(binary)],
        capture_output=True, text=True, check=True, timeout=20).stdout
    for name in re.findall(r'^\s+(\S+\.dll)\s*$', imports, re.M | re.I):
        for folder in search:
            source = folder / name
            if source.is_file():
                target = destination / source.name
                shutil.copy2(source, target)
                queue.append(target)
                break
print(f'Phase 1 runtime DLLs inspected: {len(seen)}; no PATH changes')
