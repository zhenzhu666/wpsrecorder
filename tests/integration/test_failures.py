"""Protect completed output and retain distinguishable interrupted data."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import stat
import tempfile
import time

from test_recording import probe, run, sha


def main():
    parser = argparse.ArgumentParser()
    for name in ('cli', 'ffmpeg', 'evidence'):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    args.evidence.mkdir(parents=True, exist_ok=True)
    ff = args.ffmpeg / 'bin'
    report = {}
    env = dict(os.environ, WPSRECORDER_TEST_NAMESPACE='failures')
    cli = args.cli.resolve()

    def call(*flags, ok=True, overrides=None):
        result = subprocess.run([str(cli), *map(str, flags)], capture_output=True,
                                text=True, env=dict(env, **(overrides or {})), timeout=18)
        assert (result.returncode == 0) == ok, result
        if not ok:
            assert not result.stdout and result.stderr.strip(), result
        return result

    def record(path, *extra):
        return ['--record', '--duration', '20', '--res', '320x240', '--fps', '15',
                '--audio', 'mix', '--output', str(path), *extra]

    def wait_frames(proc, path, count):
        end = time.monotonic() + 8
        partial = path.with_suffix(path.suffix + '.part')
        while time.monotonic() < end:
            if proc.poll() is not None:
                raise AssertionError(f'worker exited during startup: {proc.communicate()}')
            if partial.is_file():
                state = json.loads(call('--status').stdout)
                if state['frames_written'] >= count:
                    return
            time.sleep(0.05)
        raise AssertionError('worker did not reach the checkpoint')

    def start_recording(path):
        return subprocess.Popen([str(cli), *record(path)], env=env,
                                stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)

    with tempfile.TemporaryDirectory(dir=args.evidence) as scratch:
        d = Path(scratch)
        original = d / 'existing.mp4'
        original.write_bytes(b'keep this file')
        digest = sha(original)
        original.chmod(stat.S_IREAD)
        try:
            call(*record(original), ok=False)
            assert sha(original) == digest
        finally:
            original.chmod(stat.S_IREAD | stat.S_IWRITE)
        parent_is_file = original / 'nested.mp4'
        call(*record(parent_is_file), ok=False)
        assert sha(original) == digest
        report['output_paths'] = 'existing and unusable parent rejected'

        final = d / 'late-name.mp4'
        proc = start_recording(final)
        try:
            wait_frames(proc, final, 3)
            part = final.with_suffix('.mp4.part')
            assert part.exists() and not final.exists(), 'Recording must not expose the final name before the trailer'
            call('--start', '--output', d / 'duplicate.mp4', ok=False)
            final.write_bytes(b'late collision')
            call('--stop', ok=False)
            proc.communicate(timeout=12)
            assert proc.returncode and final.read_bytes() == b'late collision'
            assert int(probe(ff, part)['streams'][0]['nb_read_frames']) >= 3
        finally:
            if proc.poll() is None:
                proc.kill()
                proc.communicate(timeout=5)
        report['late_collision'] = 'old file kept, sealed part independently decoded'

        lost = d / 'device-lost.mp4'
        short_flags = ['--record', '--duration', '2', '--res', '320x240', '--fps', '15',
                       '--audio', 'mix']
        lost_reply = call(*short_flags, '--output', lost, ok=False,
                          overrides={'WPSRECORDER_TEST_AUDIO': 'device-lost'})
        assert 'device lost' in lost_reply.stderr.lower()
        assert not lost.exists() and probe(ff, lost.with_suffix('.mp4.part'))['streams']
        busy = d / 'device-busy.mp4'
        busy_reply = call(*short_flags, '--output', busy, ok=False,
                          overrides={'WPSRECORDER_TEST_AUDIO': 'device-busy'})
        assert 'device busy' in busy_reply.stderr.lower()
        assert not busy.exists() and not busy.with_suffix('.mp4.part').exists()
        full = d / 'disk.mp4'
        write = call(*short_flags, '--output', full, ok=False,
                     overrides={'WPSRECORDER_TEST_DISK_LIMIT': '1024'})
        assert 'no space' in write.stderr.lower() and not full.exists()
        assert full.with_suffix('.mp4.part').exists()
        assert json.loads(call('--status').stdout)['state'] == 'idle'
        report['devices_and_disk'] = 'busy/lost/write limit fail nonzero and leave idle'

        interrupted = {}
        for ext in ('mp4', 'mov', 'avi', 'flv'):
            target = d / f'interrupted.{ext}'
            part = target.with_suffix(f'.{ext}.part')
            proc = start_recording(target)
            try:
                wait_frames(proc, target, 20)
            finally:
                if proc.poll() is None:
                    proc.kill()
                proc.communicate(timeout=5)
            assert not target.exists() and part.is_file() and part.stat().st_size > 0
            original_size = part.stat().st_size
            assert json.loads(call('--status').stdout)['state'] == 'idle'
            retry = call('--start', '--output', target, ok=False)
            assert 'partial' in retry.stderr.lower() and part.stat().st_size == original_size
            recover = subprocess.run([str(ff / 'ffmpeg.exe'), '-v', 'error', '-i', str(part),
                                      '-map', '0:v:0', '-c', 'copy', str(d / f'recovered-{ext}.mkv')],
                                     capture_output=True, timeout=15)
            frames = 0
            if recover.returncode == 0:
                recovered = d / f'recovered-{ext}.mkv'
                run(ff / 'ffmpeg.exe', '-v', 'error', '-xerror', '-i', recovered, '-f', 'null', '-')
                frames = int(probe(ff, recovered)['streams'][0]['nb_read_frames'])
            interrupted[ext] = dict(bytes=original_size, remuxed_frames=frames)
        assert interrupted['avi']['remuxed_frames'] > 0 and interrupted['flv']['remuxed_frames'] > 0
        report['interrupted'] = interrupted
        fresh = d / 'after-crash.mp4'
        call('--record', '--duration', '0.5', '--res', '320x240', '--output', fresh)
        assert probe(ff, fresh)['streams']
        assert json.loads(call('--status').stdout)['state'] == 'idle'

        long_path = d / ('x' * 251 + '.mp4')
        extended = Path(chr(92) * 2 + '?' + chr(92) + str(long_path))
        try:
            call('--record', '--duration', '0.4', '--res', '320x240', '--output', long_path)
            assert extended.is_file() and extended.stat().st_size > 0
        finally:
            extended.unlink(missing_ok=True)
        report['long_filename'] = '255 UTF-16 units, final file published'

        stalled = d / 'stalled.mp4'
        proc = subprocess.Popen([str(cli), *record(stalled)], stdout=subprocess.PIPE,
                                stderr=subprocess.PIPE, text=True,
                                env=dict(env, WPSRECORDER_TEST_STALL_STATUS='1'))
        try:
            deadline = time.monotonic() + 5
            while not stalled.with_suffix('.mp4.part').exists() and time.monotonic() < deadline:
                assert proc.poll() is None, proc.communicate()
                time.sleep(0.05)
            assert stalled.with_suffix('.mp4.part').is_file()
            start = time.monotonic()
            reply = call('--status', ok=False)
            elapsed = time.monotonic() - start
            assert 8 <= elapsed <= 15 and 'complete reply' in reply.stderr.lower(), reply
            call('--stop')
            assert proc.wait(timeout=8) == 0 and stalled.is_file()
        finally:
            if proc.poll() is None:
                proc.kill()
            proc.communicate(timeout=5)
    report['communication_timeout_seconds'] = round(elapsed, 3)
    assert json.loads(call('--status').stdout)['state'] == 'idle'
    (args.evidence / 'failures.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
    print(json.dumps(report))


if __name__ == '__main__':
    main()
