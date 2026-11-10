"""Independently decode each recorded/exported container."""
import argparse
import json
from pathlib import Path
import subprocess
import tempfile

from test_recording import probe, run, sha

CODECS = {'mp4': ('h264', 'aac'), 'mov': ('h264', 'aac'),
          'avi': ('mpeg4', 'pcm_s16le'), 'flv': ('h264', 'aac'), 'wav': ('pcm_s16le',)}
CONTAINERS = {'mp4': 'mp4', 'mov': 'mov', 'avi': 'avi', 'flv': 'flv', 'wav': 'wav'}


def inspect(ff, path):
    data = probe(ff, path)
    fmt = path.suffix[1:]
    assert CONTAINERS[fmt] in data['format']['format_name'].split(','), data
    if fmt in ('mp4', 'mov'):
        brand = data['format']['tags']['major_brand'].strip()
        assert (brand == 'qt') == (fmt == 'mov'), brand
    streams = data['streams']
    assert tuple(s['codec_name'] for s in streams) == CODECS[fmt], streams
    assert streams[-1]['codec_type'] == 'audio'
    if fmt != 'wav':
        assert streams[0]['codec_type'] == 'video'
        assert int(streams[0]['nb_read_frames']) >= 10
    run(ff / 'ffmpeg.exe', '-v', 'error', '-xerror', '-i', path, '-map', '0', '-f', 'null', '-')
    return dict(codecs=CODECS[fmt], seconds=float(data['format']['duration']), sha256=sha(path))


def main():
    parser = argparse.ArgumentParser()
    for name in ('cli', 'ffmpeg', 'evidence'):
        parser.add_argument(name, type=Path)
    parser.add_argument('--media', type=Path)
    args = parser.parse_args()
    ff = args.ffmpeg / 'bin'
    args.evidence.mkdir(parents=True, exist_ok=True)
    matrix = {}
    with tempfile.TemporaryDirectory(dir=args.evidence) as tmp:
        d = Path(tmp)
        for fmt in ('mov', 'avi', 'flv', 'mp4'):
            output = d / f'recorded.{fmt}'
            run(args.cli, '--record', '--duration', '1', '--output', output,
                '--res', '320x240', '--fps', '15', '--audio', 'mix')
            matrix[output.name] = inspect(ff, output)
        if args.media:
            source = d / 'recorded.mp4'
            before = sha(source)
            for fmt in CODECS:
                output = d / f'exported.{fmt}'
                run(args.media, 'export', output, source, '0', '1')
                matrix[output.name] = inspect(ff, output)
            assert sha(source) == before
            fractional = d / 'fractional.avi'
            run(args.cli, '--record', '--duration', '0.25', '--output', fractional,
                '--res', '320x240', '--fps', '83.333', '--audio', 'none')
            stream = probe(ff, fractional)['streams'][0]
            num, den = map(int, stream['avg_frame_rate'].split('/'))
            assert stream['codec_name'] == 'mpeg4' and abs(num / den - 83.333) < 0.01, stream
            run(ff / 'ffmpeg.exe', '-v', 'error', '-xerror', '-i', fractional, '-f', 'null', '-')
            silent = d / 'silent.mp4'
            run(args.cli, '--record', '--duration', '1', '--output', silent,
                '--res', '320x240', '--fps', '15', '--audio', 'none')
            refused = d / 'refused.wav'
            result = subprocess.run([str(args.media), 'export', str(refused), str(silent), '0', '1'],
                                    text=True, capture_output=True, timeout=15)
            assert result.returncode and 'no audio' in result.stderr.lower() and not refused.exists(), result
        for name in matrix:
            (d / name).replace(args.evidence / name)
    (args.evidence / 'formats.json').write_text(json.dumps(matrix, indent=2), encoding='utf-8')
    print(json.dumps(matrix))


if __name__ == '__main__':
    main()
