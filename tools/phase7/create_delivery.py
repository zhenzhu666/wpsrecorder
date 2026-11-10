"""Create and verify the project-local portable Windows delivery ZIP."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import zipfile

ROOT = Path(__file__).resolve().parents[2]
WORK = ROOT / 'work'


def digest(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def main():
    parser = argparse.ArgumentParser()
    for name in ('stage', 'sample', 'output'):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    stage, sample, output = (p.resolve() for p in (args.stage, args.sample, args.output))
    if not all(p.is_relative_to(WORK) for p in (stage, sample, output)):
        parser.error('Stage, sample and ZIP must be in this project/work')
    runtime = stage / 'bin'
    licenses = stage / 'licenses'
    if any(folder.resolve().parent != stage or folder.is_symlink() for folder in (runtime, licenses)):
        parser.error('Runtime and licenses must be inside the staged installation')
    if output.exists() or output.with_suffix('.json').exists():
        parser.error('Choose a new ZIP and evidence filename')
    executables = {p.name for p in runtime.rglob('*.exe')}
    if executables != {'wpsrecorder.exe', 'wpsrecorder_cli.exe'}:
        parser.error('Installation must include only the two production executables')
    if not (runtime / 'plugins/platforms/qwindows.dll').is_file() or not list(runtime.glob('vcruntime*.dll')):
        parser.error('Installation is missing the platform plugin or VC runtime')
    if not (runtime / 'plugins/audio/qtaudio_windows.dll').is_file():
        parser.error('Installation is missing the Qt audio plugin')
    if sample.suffix.lower() != '.mp4':
        parser.error('Choose an authorized MP4 sample')
    evidence = sample.with_name('sample.json')
    if evidence.resolve().parent != sample.parent or evidence.is_symlink():
        parser.error('Sample evidence must be stored next to the sample')
    info = json.loads(evidence.read_text(encoding='utf-8-sig'))
    if not (0 < info['duration'] <= 180) or not info['frames'] or digest(sample) != info['sha256']:
        parser.error('Sample evidence does not match the file or duration')
    paths = {p.relative_to(runtime).as_posix(): p for p in runtime.rglob('*') if p.is_file()}
    if any(p.suffix.lower() not in {'.dll', '.exe', '.conf'} or p.is_symlink() or
           not p.resolve().is_relative_to(runtime) for p in paths.values()):
        parser.error('Unexpected runtime artifact')
    files = {f'exe_cli/{name}': p for name, p in paths.items()}
    for path in licenses.iterdir():
        if path.is_symlink() or path.resolve().parent != licenses or not path.is_file():
            parser.error('Unexpected linked license file')
        files[f'licenses/{path.name}'] = path
    files[f'sample/{sample.name}'] = sample
    files['ReadMe.md'] = ROOT / 'docs/packaging.md'
    hashes = {name: digest(path) for name, path in sorted(files.items())}
    if any(not re.fullmatch(r'[0-9a-f]{64}', h) for h in hashes.values()):
        parser.error('Invalid content hash')
    output.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(output, 'x', compression=zipfile.ZIP_DEFLATED, compresslevel=4) as archive:
        for name, path in sorted(files.items()):
            archive.write(path, name)
        archive.writestr('SHA256SUMS.txt', ''.join(f'{h}  {name}\n' for name, h in hashes.items()))
    with zipfile.ZipFile(output) as archive:
        if archive.testzip() is not None or set(archive.namelist()) != set(hashes) | {'SHA256SUMS.txt'}:
            raise RuntimeError('ZIP integrity check failed')
        for name, expected in hashes.items():
            with archive.open(name) as stream:
                if hashlib.file_digest(stream, 'sha256').hexdigest() != expected:
                    raise RuntimeError(f'Archive hash mismatch: {name}')
    result = dict(entries=len(hashes) + 1, bytes=output.stat().st_size,
                  sha256=digest(output), sample=info)
    with output.with_suffix('.json').open('x', encoding='utf-8') as log:
        json.dump(result, log, indent=2)
    print(json.dumps(result))


if __name__ == '__main__':
    main()
