"""A known 10-second RGB sequence must survive the complete MP4 pipeline."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile


def run(exe, *args):
    return subprocess.check_output([str(exe), *map(str, args)], timeout=90)


def probe(ff, path):
    info = run(ff / 'ffprobe.exe', '-v', 'error', '-show_streams', '-show_format',
               '-count_frames', '-of', 'json', path)
    return json.loads(info)


def pixels(ff, path):
    # Decode every frame. The 1×1 sample is sufficient for uniform-color fixtures.
    return run(ff / 'ffmpeg.exe', '-v', 'error', '-xerror', '-i', path,
               '-vf', 'scale=1:1', '-pix_fmt', 'rgb24', '-f', 'rawvideo', '-')


def sha(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('driver', type=Path)
    parser.add_argument('ffmpeg', type=Path)
    parser.add_argument('evidence', type=Path)
    args = parser.parse_args()
    ff = args.ffmpeg / 'bin'
    args.evidence.mkdir(parents=True, exist_ok=True)
    colors = [(220, 40, 30), (30, 180, 45), (35, 55, 215)]
    with tempfile.TemporaryDirectory(prefix='recording-', dir=args.evidence) as scratch:
        scratch = Path(scratch)
        results = []
        for width, height, fps, bitrate in [(1280, 720, 15, 2000), (1920, 1080, 30, 4000)]:
            source = scratch / f'{height}.bgra'
            output = scratch / f'{height}.mp4'
            sequence = [colors[second % len(colors)] for second in range(10) for _ in range(fps)]
            source.write_bytes(b''.join(bytes((b, g, r, 255)) * 256 for r, g, b in sequence))
            run(args.driver, source, output, width, height, fps, bitrate)
            info = probe(ff, output)
            assert len(info['streams']) == 1, info
            stream = info['streams'][0]
            assert stream['codec_name'] == 'h264', stream
            assert (stream['width'], stream['height']) == (width, height), stream
            assert stream['avg_frame_rate'] == f'{fps}/1', stream
            assert int(stream['nb_read_frames']) == len(sequence), stream
            assert abs(float(info['format']['duration']) - 10) < 0.01, info
            decoded = pixels(ff, output)
            assert len(decoded) == len(sequence) * 3
            for index, expected in enumerate(sequence):
                rgb = decoded[index * 3:index * 3 + 3]
                assert all(abs(a - b) < 18 for a, b in zip(rgb, expected)), (index, rgb, expected)
            results.append(dict(width=width, height=height, fps=fps, requested_kbps=bitrate,
                                actual_bps=int(info['format']['bit_rate']), frames=len(sequence),
                                duration_sec=float(info['format']['duration']),
                                source_sha256=sha(source), output_sha256=sha(output)))
            source.replace(args.evidence / source.name)
            output.replace(args.evidence / output.name)
        result = dict(ffmpeg=run(ff / 'ffmpeg.exe', '-version').decode().splitlines()[0], profiles=results)
        (args.evidence / 'recording.json').write_text(json.dumps(result, indent=2), encoding='utf-8')
        print(json.dumps(result))


if __name__ == '__main__':
    main()
