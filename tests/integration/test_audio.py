"""Exercise the shared recorder with two known tones and a visible timing marker."""
import argparse
from array import array
import json
import math
import os
from pathlib import Path
import subprocess
import tempfile
import time
from test_recording import pixels, probe, run, sha


def amplitude(samples, hz, start, count):
    angle = math.tau * hz / 48000
    window = samples[start:start + count]
    assert len(window) == count
    real = sum(value * math.cos(i * angle) for i, value in enumerate(window))
    imag = sum(value * math.sin(i * angle) for i, value in enumerate(window))
    return 2 * math.hypot(real, imag) / count


def inspect(ff, output, mode, silence=False):
    data = probe(ff, output)
    streams = data['streams']
    video = streams[0]
    assert video['codec_type'] == 'video'
    if mode == 'none':
        assert len(streams) == 1
        return {}
    assert len(streams) == 2 and streams[1]['codec_name'] == 'aac'
    raw = run(ff / 'ffmpeg.exe', '-v', 'error', '-xerror', '-i', output,
              '-map', '0:a:0', '-ac', '1', '-f', 'f32le', '-')
    samples = array('f')
    samples.frombytes(raw)
    levels = [amplitude(samples, hz, 12000, 4800) for hz in (440, 660)]
    for active, level in zip((mode in ('mic', 'mix'), mode in ('system', 'mix')), levels):
        assert (level > 0.014) if active and not silence else (level < 0.004), (mode, levels)
    seconds = float(data['format']['duration'])
    assert abs(len(samples) / 48000 - seconds) < 0.05
    markers = pixels(ff, output)
    flash_times = [i / 15 for i, color in enumerate(zip(markers[::3], markers[1::3], markers[2::3]))
                   if min(color) > 220 and (i == 0 or min(markers[(i - 1) * 3:i * 3]) <= 220)]
    checked = [marker for marker in flash_times if marker + 0.1 < seconds]
    assert checked, mode
    checked = [checked[i] for i in sorted({0, len(checked) // 2, len(checked) - 1})]
    if not silence:
        hz = 660 if mode == 'system' else 440
        for marker in checked:
            assert amplitude(samples, hz, round((marker + 0.04) * 48000), 1440) > levels[(hz == 660)] * 1.8
    return dict(duration=seconds, tones=levels, marker_times=checked, frames=int(video['nb_read_frames']),
                sha256=sha(output))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('driver', type=Path)
    parser.add_argument('ffmpeg', type=Path)
    parser.add_argument('evidence', type=Path)
    args = parser.parse_args()
    args.evidence.mkdir(parents=True, exist_ok=True)
    ff = args.ffmpeg / 'bin'
    with tempfile.TemporaryDirectory(prefix='audio-', dir=args.evidence) as scratch:
        scratch = Path(scratch)

        def call(*flags, mode=None, success=True):
            env = dict(os.environ)
            if mode:
                env['WPSRECORDER_TEST_AUDIO'] = mode
            reply = subprocess.run([str(args.driver), *flags], cwd=scratch, capture_output=True, text=True,
                                   timeout=25, env=env)
            assert (reply.returncode == 0) == success, reply
            return reply

        video = ('--res', '320x240', '--fps', '15')
        result = {}
        for mode, expected in (('none', (None, None)), ('mic', (True, None)),
                               ('system', (None, True)), ('silent', (False, False)),
                               ('mic-only', (True, False)), ('system-only', (False, True))):
            output = scratch / f'levels-{mode}.mp4'
            audio = 'mix' if '-' in mode or mode == 'silent' else mode
            call('--start', '--audio', audio, '--output', output, *video, mode=mode)
            try:
                time.sleep(0.25)
                levels = json.loads(call('--view').stdout)['audio_levels']
                for key, active in zip(('mic', 'system'), expected):
                    value = levels[key]
                    assert (value is None) if active is None else (value > 0.03 if active else value == 0), levels
                assert 'audio_levels' not in json.loads(call('--status').stdout)
                call('--pause')
                paused = json.loads(call('--view').stdout)
                assert paused['paused'] and all(value in (None, 0) for value in paused['audio_levels'].values())
                call('--resume')
                time.sleep(0.25)
                resumed = json.loads(call('--view').stdout)
                assert not resumed['paused']
                for key, value in levels.items():
                    after = resumed['audio_levels'][key]
                    assert (after is None) if value is None else (after > 0.03 if value > 0 else after == 0), resumed
            finally:
                call('--stop')
            result[f'levels-{mode}'] = levels
        for mode in ('none', 'mic', 'system'):
            output = scratch / f'{mode}.mp4'
            call('--record', '--duration', '2', '--audio', mode, '--output', output, *video)
            result[mode] = inspect(ff, output, mode)
        output = scratch / 'silence.mp4'
        call('--record', '--duration', '2', '--audio', 'mix', '--output', output, *video, mode='silent')
        result['silence'] = inspect(ff, output, 'mix', silence=True)
        output = scratch / 'lost.mp4'
        failed = call('--record', '--duration', '2', '--audio', 'mix', '--output', output, *video,
                      mode='device-lost', success=False)
        assert 'audio device lost' in failed.stderr.lower(), failed
        assert not output.exists() and probe(ff, output.with_suffix('.mp4.part'))['streams'], (
            'Failed session should still seal its partial file')
        output = scratch / 'mix.mp4'

        def status():
            return json.loads(call('--status').stdout)

        def wait_active(seconds):
            until = time.monotonic() + 12
            while time.monotonic() < until:
                if status()['duration_sec'] >= seconds:
                    return
                time.sleep(0.03)
            raise AssertionError(f'Never reached {seconds} active seconds')

        started = time.monotonic()
        recorder = subprocess.Popen([str(args.driver), '--record', '--duration', '10', '--audio', 'mix',
                                     '--countdown', '3', '--output', str(output), *video],
                                    cwd=scratch, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        try:
            time.sleep(1)
            part = output.with_suffix('.mp4.part')
            assert not output.exists() and not part.exists(), 'Countdown must finish before opening the output'
            ready_by = time.monotonic() + 5
            while not part.exists() and recorder.poll() is None and time.monotonic() < ready_by:
                time.sleep(0.03)
            assert part.exists() and not output.exists(), 'Timed recorder did not start after countdown'
            wait_active(5)
            assert time.monotonic() - started >= 7.9
            call('--pause')
            paused = status()
            time.sleep(3)
            after = status()
            assert paused['duration_sec'] == after['duration_sec'] and paused['frames_written'] == after['frames_written']
            call('--resume')
            stdout, stderr = recorder.communicate(timeout=12)
            assert recorder.returncode == 0, (stdout, stderr)
        finally:
            if recorder.poll() is None:
                subprocess.run([str(args.driver), '--stop'], cwd=scratch, capture_output=True, timeout=15)
                recorder.communicate(timeout=5)
        result['mix'] = inspect(ff, output, 'mix')
        assert result['mix']['duration'] == 10 and result['mix']['frames'] == 150, result['mix']
        output.replace(args.evidence / 'mix.mp4')
        (args.evidence / 'audio.json').write_text(json.dumps(result, indent=2), encoding='utf-8')
        print(json.dumps(result))


if __name__ == '__main__':
    main()
