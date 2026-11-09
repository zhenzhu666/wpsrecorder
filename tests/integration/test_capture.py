"""Verify WGC capture of our native fixture by independently decoding the MP4."""
import argparse
import json
from pathlib import Path
import subprocess
import tempfile
from test_recording import pixels, probe, run, sha


def fullscreen_samples(decoded):
    side = 16
    stride = side * side * 3
    assert len(decoded) % stride == 0
    samples = bytearray()
    for offset in range(0, len(decoded), stride):
        for corner in (0, side - 1, side * (side - 1), side * side - 1):
            start = offset + corner * 3
            assert min(decoded[start:start + 3]) >= 210, (offset // stride, corner)
        center = offset + (side * (side // 2) + side // 2) * 3
        samples.extend(decoded[center:center + 3])
    return samples


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('driver', type=Path)
    parser.add_argument('ffmpeg', type=Path)
    parser.add_argument('evidence', type=Path)
    selection = parser.add_mutually_exclusive_group()
    selection.add_argument('--picker', action='store_true')
    selection.add_argument('--picker-display', action='store_true')
    selection.add_argument('--cli-display', type=Path, metavar='WPSRECORDER_CLI')
    args = parser.parse_args()
    args.evidence.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='capture-', dir=args.evidence) as scratch:
        output = Path(scratch) / 'capture.mp4'
        flags = ['--picker-display'] if args.picker_display else ['--picker'] if args.picker else []
        if args.cli_display:
            fixture = subprocess.Popen([str(args.driver), '--fixture-display'], stdout=subprocess.PIPE, text=True)
            try:
                assert fixture.stdout.readline().strip() == 'fixture_ready'
                subprocess.run([str(args.cli_display), '--record', '--pick-display', '--duration', '6',
                                '--output', str(output), '--res', '1280x720', '--fps', '15', '--audio', 'none'],
                               check=True, timeout=110)
            finally:
                if fixture.poll() is None:
                    fixture.terminate()
                fixture.wait(timeout=5)
                fixture.stdout.close()
        else:
            subprocess.run([str(args.driver), *flags, str(output)], check=True, timeout=140 if flags else 20)
        ff = args.ffmpeg / 'bin'
        fullscreen = args.picker_display or args.cli_display
        stream = probe(ff, output)['streams'][0]
        resolution = (1280, 720) if fullscreen else (320, 240)
        assert (stream['width'], stream['height']) == resolution, stream
        assert stream['avg_frame_rate'] == '15/1', stream
        if fullscreen:
            raw = run(ff / 'ffmpeg.exe', '-v', 'error', '-xerror', '-i', output,
                      '-vf', 'scale=16:16', '-pix_fmt', 'rgb24', '-f', 'rawvideo', '-')
            decoded = fullscreen_samples(raw)
            if args.cli_display:
                assert 89 <= len(decoded) // 3 <= 91, len(decoded)
            else:
                assert len(decoded) == 90 * 3, len(decoded)
        else:
            decoded = pixels(ff, output)
        assert len(decoded) // 3 == int(stream['nb_read_frames']) >= 20, stream
        red = sum(r > 140 and g < 90 and b < 90 for r, g, b in zip(decoded[::3], decoded[1::3], decoded[2::3]))
        green = sum(g > 140 and r < 90 and b < 90 for r, g, b in zip(decoded[::3], decoded[1::3], decoded[2::3]))
        assert red >= 3 and green >= 3, (red, green, stream)
        result = dict(target='synthetic fullscreen display' if fullscreen else 'owned synthetic window',
                      selection='cli-picker' if args.cli_display else 'picker' if flags else 'direct', width=resolution[0], height=resolution[1],
                      fps=stream['avg_frame_rate'], red_frames=red, green_frames=green,
                      decoded_frames=len(decoded) // 3, output_sha256=sha(output))
        output.replace(args.evidence / output.name)
        (args.evidence / 'capture.json').write_text(json.dumps(result, indent=2), encoding='utf-8')
        print(json.dumps(result))


if __name__ == '__main__':
    main()
