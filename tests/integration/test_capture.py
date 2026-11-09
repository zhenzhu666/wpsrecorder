"""Capture only our native test window, then verify independent MP4 decoding."""
import argparse
import json
from pathlib import Path
import subprocess
import tempfile
from test_recording import pixels, probe, sha


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('driver', type=Path)
    parser.add_argument('ffmpeg', type=Path)
    parser.add_argument('evidence', type=Path)
    parser.add_argument('--picker', action='store_true')
    args = parser.parse_args()
    args.evidence.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='capture-', dir=args.evidence) as scratch:
        output = Path(scratch) / 'capture.mp4'
        flags = ['--picker'] if args.picker else []
        subprocess.run([str(args.driver), *flags, str(output)], check=True, timeout=110 if args.picker else 20)
        ff = args.ffmpeg / 'bin'
        stream = probe(ff, output)['streams'][0]
        assert (stream['width'], stream['height']) == (320, 240), stream
        assert stream['avg_frame_rate'] == '15/1' and int(stream['nb_read_frames']) >= 20, stream
        decoded = pixels(ff, output)
        red = sum(r > 140 and g < 90 and b < 90 for r, g, b in zip(decoded[::3], decoded[1::3], decoded[2::3]))
        green = sum(g > 140 and r < 90 and b < 90 for r, g, b in zip(decoded[::3], decoded[1::3], decoded[2::3]))
        assert red >= 3 and green >= 3, (red, green, stream)
        result = dict(target='owned synthetic window', selection='picker' if args.picker else 'direct', red_frames=red, green_frames=green,
                      decoded_frames=len(decoded) // 3, output_sha256=sha(output))
        output.replace(args.evidence / output.name)
        (args.evidence / 'capture.json').write_text(json.dumps(result, indent=2), encoding='utf-8')
        print(json.dumps(result))


if __name__ == '__main__':
    main()
