import argparse
import json
import os
from pathlib import Path
import subprocess
import tempfile

from test_recording import probe, sha


def main():
    parser = argparse.ArgumentParser()
    for name in ('driver', 'gui', 'ffmpeg', 'formats', 'output'):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    paths = [args.formats / f'recorded.{ext}' for ext in ('mp4', 'mov', 'avi', 'flv')]
    result = subprocess.run([str(args.driver), *map(str, paths)], check=True, stdout=subprocess.PIPE,
                            text=True, timeout=25, env=dict(os.environ, QT_QPA_PLATFORM='offscreen'))
    parsed = json.loads(result.stdout)
    assert len(parsed) == 4 and all(entry['audio_bytes'] > 0 for entry in parsed.values()), parsed
    args.output.parent.mkdir(parents=True, exist_ok=True)
    before = sha(paths[0])
    with tempfile.TemporaryDirectory(dir=args.output.parent) as tmp:
        cut = Path(tmp).resolve() / '剪辑 导出.mp4'
        subprocess.run([str(args.gui), '--editor-smoke', str(paths[0].resolve()), str(cut)],
                       check=True, capture_output=True, timeout=20,
                       env=dict(os.environ, QT_QPA_PLATFORM='offscreen'))
        info = probe(args.ffmpeg / 'bin', cut)
        assert int(info['streams'][0]['nb_read_frames']) == 9, info
        assert sha(paths[0]) == before
        parsed['gui_trim'] = dict(frames=9, sha256=sha(cut))
        cut.replace(args.output.parent / 'gui-trim.mp4')
    args.output.write_text(json.dumps(parsed, indent=2), encoding='utf-8')
    print(json.dumps(parsed))


if __name__ == '__main__':
    main()
