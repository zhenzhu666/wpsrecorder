"""Half-open edits preserve the input and normalize unlike streams."""
from array import array
import argparse
import json
from pathlib import Path
import subprocess
import tempfile

from test_recording import pixels, probe, run, sha

COLORS = [(230, 35, 20), (20, 215, 35), (20, 35, 230)]
MARKERS = [0, 1, 2, 0, 2, 1, 0, 1, 2, 0]


def main():
    parser = argparse.ArgumentParser()
    for name in ('driver', 'ffmpeg', 'evidence'):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    args.evidence.mkdir(parents=True, exist_ok=True)
    ff = args.ffmpeg / 'bin'
    with tempfile.TemporaryDirectory(dir=args.evidence) as tmp:
        d = Path(tmp)
        rgb = d / 'markers.rgb'
        rgb.write_bytes(b''.join(bytes(COLORS[i]) * (32 * 24 * 10) for i in MARKERS))
        source = d / 'source.mp4'
        run(ff / 'ffmpeg.exe', '-v', 'error', '-f', 'rawvideo', '-pix_fmt', 'rgb24',
            '-video_size', '32x24', '-framerate', '10', '-i', rgb,
            '-f', 'lavfi', '-i', 'sine=frequency=440:sample_rate=44100:duration=10',
            '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-c:a', 'aac', source)
        silent = d / 'silent.avi'
        run(ff / 'ffmpeg.exe', '-v', 'error', '-f', 'lavfi', '-i',
            'color=blue:size=64x48:rate=25:duration=2', '-c:v', 'mpeg4', silent)
        before = {p: sha(p) for p in (source, silent)}

        def export(name, clips, expected):
            output = d / name
            run(args.driver, 'export', output, *(v for clip in clips for v in clip))
            info = probe(ff, output)
            stream = info['streams'][0]
            assert (stream['width'], stream['height'], stream['avg_frame_rate']) == (32, 24, '10/1')
            assert abs(float(stream['start_time'])) < 0.01
            raw = pixels(ff, output)
            actual = [max(range(3), key=lambda i: p[i]) for p in zip(raw[::3], raw[1::3], raw[2::3])]
            assert actual == [v for v in expected for _ in range(10)], (expected, actual)
            pcm = array('f')
            pcm.frombytes(run(ff / 'ffmpeg.exe', '-v', 'error', '-xerror', '-i', output,
                              '-map', '0:a:0', '-ac', '1', '-ar', '48000', '-f', 'f32le', '-'))
            assert len(pcm) >= len(expected) * 48000
            assert max(map(abs, pcm[12000:24000])) > 0.03
            if clips[-1][0] == silent:
                assert max(map(abs, pcm[-48000:])) < 0.002
            return dict(frames=len(actual), markers=expected, audio_samples=len(pcm), sha256=sha(output))

        clips = {
            'trim.mp4': ([(source, 2, 8)], MARKERS[2:8]),
            'part1.mp4': ([(source, 0, 5)], MARKERS[:5]),
            'part2.mp4': ([(source, 5, 10)], MARKERS[5:]),
            'reverse.mp4': ([(source, 5, 10), (source, 0, 5), (silent, 0, 2)],
                            MARKERS[5:] + MARKERS[:5] + [2, 2]),
        }
        result = {name: export(name, ranges, markers) for name, (ranges, markers) in clips.items()}
        tail_input = d / 'constant-44k.wav'
        tail_output = d / 'resampled-tail.wav'
        run(ff / 'ffmpeg.exe', '-v', 'error', '-f', 'lavfi', '-i',
            'aevalsrc=0.25:s=44100:d=0.25', '-c:a', 'pcm_s16le', tail_input)
        run(args.driver, 'export', tail_output, tail_input, '0', '0.25')
        tail = array('f')
        tail.frombytes(run(ff / 'ffmpeg.exe', '-v', 'error', '-i', tail_output,
                           '-ac', '1', '-f', 'f32le', '-'))
        assert len(tail) == 12000 and min(tail[-16:]) > 0.1, tail[-16:]
        bad = d / 'bad.mp4'
        invalid = subprocess.run([str(args.driver), 'export', str(bad), str(source), '8', '11'],
                                 capture_output=True, timeout=15)
        assert invalid.returncode and not bad.exists(), invalid
        tiny = d / 'tiny.mp4'
        short = subprocess.run([str(args.driver), 'export', str(tiny), str(source), '0', '0.03',
                                str(source), '1', '1.02', str(source), '2', '2.1'],
                               capture_output=True, text=True, timeout=15)
        assert short.returncode and 'output frame' in short.stderr.lower() and not tiny.exists(), short
        same = subprocess.run([str(args.driver), 'export', str(source), str(source), '0', '2'],
                              capture_output=True, timeout=15)
        assert same.returncode
        assert all(sha(path) == digest for path, digest in before.items())
        for name in ('source.mp4', 'silent.avi', *result):
            (d / name).replace(args.evidence / name)
    (args.evidence / 'editing.json').write_text(json.dumps(result, indent=2), encoding='utf-8')
    print(json.dumps(result))


if __name__ == '__main__':
    main()
