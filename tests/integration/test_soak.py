"""Wall-clock stability check with known frame colors and resource samples."""
import argparse
from collections import Counter
import itertools
import json
import os
from pathlib import Path
import subprocess
import time

from test_recording import pixels, probe, run, sha


def main():
    parser = argparse.ArgumentParser()
    for name in ('cli', 'ffmpeg', 'evidence'):
        parser.add_argument(name, type=Path)
    parser.add_argument('--cycles', action='store_true')
    args = parser.parse_args()
    args.evidence.mkdir(parents=True, exist_ok=True)
    ff = args.ffmpeg / 'bin'
    cli = args.cli.resolve()
    env = dict(os.environ, WPSRECORDER_TEST_NAMESPACE='cycles' if args.cycles else 'soak')

    def call(*flags):
        return subprocess.check_output([str(cli), *map(str, flags)], env=env, timeout=18, text=True)

    if args.cycles:
        results = []
        for index in range(20):
            output = args.evidence / f'cycle-{index + 1:02}.mp4'
            call('--start', '--res', '320x240', '--output', output.resolve())
            call('--stop')
            assert json.loads(call('--status'))['state'] == 'idle'
            frames = int(probe(ff, output)['streams'][0]['nb_read_frames'])
            assert frames >= 1
            results.append(frames)
        report = dict(cycles=20, min_decoded_frames=min(results), max_decoded_frames=max(results))
    else:
        output = args.evidence / 'soak-1080p30.mp4'
        samples = []
        with (args.evidence / 'worker.log').open('wb') as log, (
                args.evidence / 'resource-samples.jsonl').open('w', encoding='utf-8') as resource:
            start = time.monotonic()
            proc = subprocess.Popen([str(cli), '--record', '--duration', '600', '--res', '1920x1080',
                                     '--fps', '30', '--audio', 'mix', '--output', str(output.resolve())],
                                    env=env, stdout=log, stderr=log)
            try:
                while proc.poll() is None and time.monotonic() - start < 660:
                    try:
                        sample = json.loads(call('--status'))
                    except subprocess.CalledProcessError:
                        if samples or time.monotonic() - start > 5:
                            raise
                        time.sleep(0.1)
                        continue
                    if sample['state'] == 'recording':
                        sample['elapsed'] = time.monotonic() - start
                        samples.append(sample)
                        print(json.dumps(sample), file=resource, flush=True)
                    time.sleep(5)
                assert proc.poll() == 0, proc.returncode
                elapsed = time.monotonic() - start
            finally:
                if proc.poll() is None:
                    proc.kill()
                    proc.wait(timeout=5)
        info = probe(ff, output)
        stream = info['streams'][0]
        assert (stream['width'], stream['height'], stream['avg_frame_rate']) == (1920, 1080, '30/1')
        raw = pixels(ff, output)
        colors = ['white' if min(rgb) > 180 else 'red' if rgb[0] > 140 and rgb[1] < 100
                  else 'green' if rgb[1] > 140 and rgb[0] < 100 else 'other'
                  for rgb in zip(raw[::3], raw[1::3], raw[2::3])]
        frames = len(colors)
        assert frames == int(stream['nb_read_frames']) == 18000
        expected = ['white' if i % 30 < 5 else 'green' if i // 5 % 2 else 'red'
                    for i in range(frames)]
        assert colors == expected, Counter(zip(expected, colors))
        run(ff / 'ffmpeg.exe', '-v', 'error', '-xerror', '-i', output, '-map', '0:a:0', '-f', 'null', '-')
        longest = max(sum(1 for _ in group) for _, group in itertools.groupby(colors))
        assert elapsed >= 600 and len(samples) >= 100
        assert all(a['frames_written'] < b['frames_written'] for a, b in zip(samples, samples[1:]))
        report = dict(elapsed=elapsed, frames=frames, duration=float(info['format']['duration']),
                      markers=dict(Counter(colors)), longest_same_marker_frames=longest,
                      samples=len(samples), peak_cpu_pct=max(s['cpu_pct'] for s in samples),
                      first_mem_mb=samples[0]['mem_mb'], last_mem_mb=samples[-1]['mem_mb'],
                      peak_mem_mb=max(s['mem_mb'] for s in samples), sha256=sha(output))
    (args.evidence / ('cycles.json' if args.cycles else 'soak.json')).write_text(
        json.dumps(report, indent=2), encoding='utf-8')
    print(json.dumps(report))


if __name__ == '__main__':
    main()
