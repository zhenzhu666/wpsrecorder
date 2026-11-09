"""Exercise the actual CLI dispatch, including the independently running worker."""
import argparse
import json
import math
from pathlib import Path
import re
import subprocess
import tempfile
import time


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('cli', type=Path)
    parser.add_argument('driver', type=Path)
    parser.add_argument('ffmpeg', type=Path)
    parser.add_argument('evidence', type=Path)
    args = parser.parse_args()
    args.evidence.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='cli-', dir=args.evidence) as scratch:
        log = []

        def call(*flags, success=True, driver=None):
            result = subprocess.run([str(driver or args.driver), *flags], cwd=scratch,
                                    capture_output=True, text=True, timeout=35)
            log.append(dict(args=flags, exit=result.returncode, stdout=result.stdout, stderr=result.stderr))
            assert (result.returncode == 0) == success, result
            if not success:
                assert result.stderr.strip() and not result.stdout, result
            return result.stdout

        def status(driver=None):
            raw = call('--status', driver=driver)
            assert len(raw.splitlines()) == 1, raw
            data = json.loads(raw)
            keys = {'duration_sec', 'frames_written', 'avg_fps', 'mem_mb', 'cpu_pct'}
            assert data.keys() == keys | {'state'}, data
            assert data['state'] in ('idle', 'recording'), data
            assert all(math.isfinite(data[k]) and data[k] >= 0 for k in keys), data
            assert type(data['frames_written']) is int and data['cpu_pct'] <= 100, data
            assert math.isclose(data['avg_fps'], data['frames_written'] / data['duration_sec']
                                if data['duration_sec'] else 0, abs_tol=1e-6), data
            return data

        def playable(filename):
            subprocess.run([str(args.ffmpeg / 'bin/ffmpeg.exe'), '-v', 'error', '-xerror',
                            '-i', filename, '-f', 'null', '-'], cwd=scratch, check=True, timeout=15)

        try:
            assert re.fullmatch(r'\d+\.\d+\.\d+\n', call('--version', driver=args.cli))
            assert status(args.cli) == dict(state='idle', duration_sec=0, frames_written=0,
                                            avg_fps=0, mem_mb=0, cpu_pct=0)
            call('--stop', success=False)
            call('--version', '--status', success=False, driver=args.cli)
            call('--version', '--pick-display', success=False, driver=args.cli)
            assert '--pick-display requires --record' in log[-1]['stderr'], log[-1]
            call('--start', '--pick-display', '--output', 'invalid.mp4', success=False, driver=args.cli)
            assert '--pick-display requires --record' in log[-1]['stderr'], log[-1]
            call('--record', '--pick-display', '--duration', 'NaN', '--output', 'invalid.mp4',
                 success=False, driver=args.cli)
            assert 'Unknown option' not in log[-1]['stderr'], log[-1]
            call('--record', '--output', 'invalid.mp4', success=False)
            call('--record', '--duration', 'NaN', '--output', 'invalid.mp4', success=False)
            call('--record', '--duration', '1', '--output', 'invalid.mp4', '--res', '641x360', success=False)
            call('--start', '--duration', '1', '--output', 'invalid.mp4', success=False)
            call('--start', '--audio', 'invalid', '--output', 'invalid.mp4', success=False)
            call('--start', '--output', 'missing/invalid.mp4', success=False)
            assert not (Path(scratch) / 'invalid.mp4').exists()
            Path(scratch, 'existing.mp4').write_bytes(b'preserve')
            call('--record', '--duration', '1', '--output', 'existing.mp4', success=False)
            assert Path(scratch, 'existing.mp4').read_bytes() == b'preserve'
            call('--record', '--duration', '0.6', '--output', 'timed.mp4',
                 '--res', '640x360', '--fps', '15', '--audio', 'none', '--bitrate', '500')
            playable('timed.mp4')
            seconds = float(subprocess.check_output([
                str(args.ffmpeg / 'bin/ffprobe.exe'), '-v', 'error', '-show_entries',
                'format=duration', '-of', 'default=nw=1:nk=1', 'timed.mp4'], cwd=scratch, timeout=15))
            assert 0.50 <= seconds <= 0.70, seconds
            log.append(dict(timed_duration_sec=seconds))
            assert status()['state'] == 'idle'
            commands = [[str(args.driver), '--start', '--output', f'bg{i}.mp4',
                         '--res', '640x360', '--fps', '15'] for i in range(2)]
            clients = [subprocess.Popen(command, cwd=scratch, stdout=subprocess.PIPE,
                                        stderr=subprocess.PIPE, text=True) for command in commands]
            outcomes = [client.communicate(timeout=30) for client in clients]
            codes = [client.returncode for client in clients]
            log.append(dict(concurrent_starts=codes, replies=outcomes))
            assert sorted(codes)[0] == 0 and sorted(codes)[1] != 0, (codes, outcomes)
            winner = codes.index(0)
            assert outcomes[1 - winner][1].strip()
            first = status()
            time.sleep(0.45)
            second = status()
            assert first['state'] == second['state'] == 'recording', (first, second)
            assert second['frames_written'] > first['frames_written'], (first, second)
            assert second['duration_sec'] > first['duration_sec'] and second['mem_mb'] > 0
            call('--stop')
            playable(f'bg{winner}.mp4')
            assert not (Path(scratch) / f'bg{1 - winner}.mp4').exists()
            assert status()['state'] == 'idle'
            call('--stop', success=False)
            call('--start', '--output', '重启 样例.mp4', '--res', '640x360', '--fps', '15')
            call('--stop')
            playable('重启 样例.mp4')
            print('CLI contract passed; background outlived its start client and drained on stop')
        finally:
            if args.driver.is_file():
                subprocess.run([str(args.driver), '--stop'], cwd=scratch, capture_output=True, timeout=35)
            (args.evidence / 'cli.json').write_text(json.dumps(log, indent=2), encoding='utf-8')


if __name__ == '__main__':
    main()
