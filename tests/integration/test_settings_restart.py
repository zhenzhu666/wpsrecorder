"""Run the real settings widgets in two independent offscreen GUI processes."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import tempfile

from test_recording import sha


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('gui', type=Path)
    parser.add_argument('evidence', type=Path)
    args = parser.parse_args()
    args.evidence.mkdir(parents=True, exist_ok=True)
    region = subprocess.run([str(args.gui), '--region-smoke'], capture_output=True, timeout=6,
                            env=dict(os.environ, QT_QPA_PLATFORM='offscreen'))
    assert region.returncode == 0, region
    with tempfile.TemporaryDirectory(dir=args.evidence) as scratch:
        output = (Path(scratch) / '录屏验收').resolve().as_posix()
        browse = subprocess.run([str(args.gui), '--browse-smoke', output], capture_output=True, timeout=6,
                                env=dict(os.environ, QT_QPA_PLATFORM='offscreen', WPSRECORDER_TEST_CONSENT='cancel'))
        assert browse.returncode == 0, browse
        settings = Path(scratch) / 'settings.ini'
        chinese = subprocess.run([str(args.gui), '--zh-cn-smoke', str(settings.resolve())],
                                 capture_output=True, timeout=6,
                                 env=dict(os.environ, QT_QPA_PLATFORM='offscreen'))
        assert chinese.returncode == 0, chinese
        for mode in ('save', 'reload'):
            result = subprocess.run([str(args.gui), '--settings-smoke', mode, str(settings.resolve())],
                                    capture_output=True, timeout=6,
                                    env=dict(os.environ, QT_QPA_PLATFORM='offscreen'))
            assert result.returncode == 0, result
        data = settings.read_text(encoding='utf-8')
        assert 'resolution=@Size(1280 720)' in data and 'fps=24' in data
        assert 'audio=system' in data and 'countdown=5' in data and 'bitrateKbps=2500' in data
        report = dict(region_drag=True, browse_output=True, start_output_recovery=True, screenshot_output_recovery=True,
                      simplified_chinese=True,
                      processes=2, width=1280, height=720, fps=24, audio='system',
                      countdown=5, bitrate_kbps=2500, settings_sha256=sha(settings))
    (args.evidence / 'gui-settings.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
    print(json.dumps(report))


if __name__ == '__main__':
    main()
