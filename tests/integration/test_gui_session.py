"""The actual GUI widgets control the same worker that the CLI can take over."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import tempfile
import time
from test_recording import probe


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('gui', type=Path)
    parser.add_argument('cli', type=Path)
    parser.add_argument('ffmpeg', type=Path)
    parser.add_argument('evidence', type=Path)
    args = parser.parse_args()
    args.evidence.mkdir(parents=True, exist_ok=True)
    env = dict(os.environ, QT_QPA_PLATFORM='offscreen')
    result = {}

    def cli(*command):
        return subprocess.run([str(args.cli), *command], capture_output=True, text=True, timeout=12)

    with tempfile.TemporaryDirectory(dir=args.evidence) as scratch:
        root = Path(scratch)
        existing = root / 'existing.mp4'
        existing.write_bytes(b'keep this file')
        blocked = root / 'blocked.mp4'
        partial = blocked.with_suffix('.mp4.part')
        partial.write_bytes(b'keep this partial')
        rejected = subprocess.run([str(args.gui), '--start-reject-smoke', str(blocked),
                                   'A partial file already exists'],
                                  env=dict(env, WPSRECORDER_TEST_CONSENT='cancel'),
                                  capture_output=True, text=True, timeout=7)
        assert rejected.returncode == 0 and rejected.stdout.strip() == 'rejected before authorization', rejected
        assert not blocked.exists() and partial.read_bytes() == b'keep this partial'
        result['partial_collision'] = dict(before_authorization=True, retained=True)
        for output, outcome, reason in (
            (existing, 'cancel', 'Output already exists'),
            (root / 'missing' / 'file.mp4', 'cancel', 'Output directory is missing'),
            (root / 'cancel.mp4', 'cancel', 'Display selection canceled'),
            (root / 'timeout.mp4', 'timeout', 'Display selection timed out'),
            (root / 'wrong-target.mp4', 'wrong-target', 'Capture range to Window'),
        ):
            rejected = subprocess.run([str(args.gui), '--start-reject-smoke', str(output), reason],
                                      env=dict(env, WPSRECORDER_TEST_CONSENT=outcome), capture_output=True,
                                      text=True, timeout=7)
            assert rejected.returncode == 0 and not output.with_suffix('.mp4.part').exists(), rejected
            assert output == existing or not output.exists()
            if outcome == 'wrong-target':
                assert rejected.stdout.strip() == 'rejected after authorization opened', rejected
                result['wrong_picker_target'] = dict(window_mode_hint=True, recorded=False)
        assert existing.read_bytes() == b'keep this file'
        for seconds in (0, 3, 5):
            output = Path(scratch) / f'countdown-{seconds}.mp4'
            try:
                mode = '--countdown-cancel-smoke' if seconds == 5 else '--countdown-smoke'
                countdown = subprocess.run([str(args.gui), mode, str(seconds), str(output)],
                                           env=dict(env, WPSRECORDER_TEST_CONSENT='allow'),
                                           capture_output=True, text=True, timeout=16)
                assert countdown.returncode == 0, countdown
                steps = countdown.stdout.splitlines()
                if seconds == 5:
                    assert steps.pop(0) == 'canceled', countdown
                assert steps[:-1] == [str(i) for i in range(seconds, 0, -1)], steps
                label, elapsed = steps[-1].split()
                assert label == 'recording' and seconds * 1000 <= int(elapsed) < (seconds + 2) * 1000
                video = probe(args.ffmpeg / 'bin', output)['streams'][0]
                assert 0 < int(video['nb_read_frames']) < 15, video
                result[f'countdown-{seconds}'] = dict(visible=steps[:-1], recording_at_ms=int(elapsed))
            finally:
                if json.loads(cli('--status').stdout)['state'] == 'recording':
                    cli('--stop')
        for mode in ('stop', 'keep', 'crash', 'failure'):
            output = Path(scratch) / f'{mode}.mp4'
            mode_env = dict(env, WPSRECORDER_TEST_AUDIO='device-lost') if mode == 'failure' else env
            gui = subprocess.Popen([str(args.gui), '--smoke', mode, str(output)], env=mode_env,
                                   stdout=subprocess.PIPE, text=True)
            try:
                assert gui.stdout.readline().strip() == 'gui_ready'
                if mode == 'failure':
                    assert gui.wait(timeout=10) == 0
                    assert gui.stdout.readline().strip() == 'gui_partial_retained'
                    partial = output.with_suffix('.mp4.part')
                    assert not output.exists() and probe(args.ffmpeg / 'bin', partial)['streams']
                    result[mode] = dict(partial_reported=True)
                    continue
                if mode == 'stop':
                    assert gui.stdout.readline().strip() == 'gui_output_ready'
                    assert gui.wait(timeout=10) == 0
                    assert json.loads(cli('--status').stdout)['state'] == 'idle'
                    streams = probe(args.ffmpeg / 'bin', output)['streams']
                    assert len(streams) == 2 and int(streams[0]['nb_read_frames']) > 0
                    result[mode] = dict(frames=int(streams[0]['nb_read_frames']), output_ready=True)
                    continue
                if mode == 'keep':
                    assert gui.wait(timeout=10) == 0
                else:
                    gui.kill()
                    gui.wait(timeout=5)
                first = json.loads(cli('--status').stdout)
                assert first['state'] == 'recording', first
                time.sleep(0.25)
                second = json.loads(cli('--status').stdout)
                assert second['frames_written'] > first['frames_written']
                assert cli('--start', '--output', str(output.with_name('second.mp4'))).returncode != 0
                assert cli('--stop').returncode == 0
                streams = probe(args.ffmpeg / 'bin', output)['streams']
                assert len(streams) == 2 and int(streams[0]['nb_read_frames']) > 0
                result[mode] = dict(frames_before=first['frames_written'], frames_after=second['frames_written'])
            finally:
                if gui.poll() is None:
                    gui.kill()
                    gui.wait(timeout=5)
                gui.stdout.close()
                cli('--stop')
        assert json.loads(cli('--status').stdout)['state'] == 'idle'
    (args.evidence / 'gui.json').write_text(json.dumps(result, indent=2), encoding='utf-8')
    print(json.dumps(result))


if __name__ == '__main__':
    main()
