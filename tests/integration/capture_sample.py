"""Create the delivery sample from the owned synthetic window with Windows consent."""
import argparse
import json
from pathlib import Path
import subprocess

from test_recording import pixels, probe, sha


def main():
    parser = argparse.ArgumentParser()
    for name in ('fixture', 'cli', 'ffmpeg', 'evidence'):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    args.evidence.mkdir(parents=True, exist_ok=True)
    output = (args.evidence / 'wpsrecorder-sample.mp4').resolve()
    fixture = subprocess.Popen([str(args.fixture), '--fixture-window'],
                               stdout=subprocess.PIPE, text=True)
    try:
        hwnd = int(fixture.stdout.readline().strip())
        with (args.evidence / 'cli.log').open('wb') as log:
            subprocess.run([str(args.cli), '--record', '--pick-target', '--window', str(hwnd),
                            '--duration', '6', '--res', '640x480', '--fps', '15',
                            '--audio', 'none', '--output', str(output)],
                           check=True, stdout=log, stderr=log, timeout=108)
    finally:
        if fixture.poll() is None:
            fixture.terminate()
        fixture.wait(timeout=5)
        fixture.stdout.close()
    ff = args.ffmpeg / 'bin'
    info = probe(ff, output)
    stream = info['streams'][0]
    decoded = pixels(ff, output)
    red = sum(r > 140 and g < 100 for r, g in zip(decoded[::3], decoded[1::3]))
    green = sum(g > 140 and r < 100 for r, g in zip(decoded[::3], decoded[1::3]))
    duration = float(info['format']['duration'])
    assert len(decoded) // 3 == int(stream['nb_read_frames']) and red > 10 and green > 10
    assert 5.9 <= duration <= 6.1 and len(info['streams']) == 1
    evidence = dict(duration=duration, frames=len(decoded) // 3, red=red, green=green, sha256=sha(output))
    (args.evidence / 'sample.json').write_text(json.dumps(evidence, indent=2), encoding='utf-8')
    print(json.dumps(evidence))


if __name__ == '__main__':
    main()
