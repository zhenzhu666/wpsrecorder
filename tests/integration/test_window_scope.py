"""Interactive native check. Select only the owned synthetic window in Windows."""
import argparse
import csv
import ctypes
import json
import os
from pathlib import Path
import subprocess
import time
from ctypes import wintypes

from test_recording import probe, run, sha

WIN = ctypes.WinDLL('user32', use_last_error=True)
WIN.SetWindowPos.argtypes = [wintypes.HWND, wintypes.HWND, ctypes.c_int, ctypes.c_int,
                             ctypes.c_int, ctypes.c_int, wintypes.UINT]
WIN.ShowWindow.argtypes = [wintypes.HWND, ctypes.c_int]
WIN.PostMessageW.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM]


def main():
    parser = argparse.ArgumentParser()
    for name in ('fixture', 'cli', 'ffmpeg', 'evidence'):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    args.evidence.mkdir(parents=True, exist_ok=True)
    output = args.evidence / 'window.mp4'
    session = wintypes.DWORD()
    assert ctypes.windll.kernel32.ProcessIdToSessionId(os.getpid(), ctypes.byref(session))
    user = subprocess.check_output(['whoami.exe', '/user', '/fo', 'csv', '/nh'], text=True)
    sid = next(csv.reader(user.strip().splitlines()))[-1]
    pipe = rf'\\.\pipe\wpsrecorder-{session.value}-{sid}'

    def request(command):
        with open(pipe, 'r+b', buffering=0) as client:
            client.write(command.encode('ascii') + b'\n')
            return json.loads(client.readline())

    def wait_for(predicate, timeout=5):
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            try:
                state = request('view')
                if predicate(state):
                    return state
            except (OSError, ValueError):
                pass
            time.sleep(0.08)
        raise AssertionError('Expected recording state did not arrive')

    with (args.evidence / 'cli.log').open('wb') as log:
        fixture = subprocess.Popen([str(args.fixture), '--fixture-window'],
                                   stdout=subprocess.PIPE, text=True)
        recorder = None
        try:
            hwnd = int(fixture.stdout.readline().strip())
            recorder = subprocess.Popen([str(args.cli), '--record', '--pick-target', '--window', str(hwnd),
                                         '--duration', '60', '--output', str(output),
                                         '--res', '320x240', '--fps', '15', '--audio', 'none'],
                                        stdout=log, stderr=log)
            until = time.monotonic() + 100
            part = output.with_suffix('.mp4.part')
            while not part.exists() and recorder.poll() is None and time.monotonic() < until:
                time.sleep(0.1)
            assert part.exists() and not output.exists(), 'WGC did not start; see cli.log'
            original = wait_for(lambda state: state.get('frames_written', 0) >= 8)
            assert WIN.SetWindowPos(hwnd, None, 210, 140, 460, 210, 0x14), ctypes.WinError()
            resized = wait_for(lambda state: state.get('frames_written', 0) >= original['frames_written'] + 12)
            WIN.ShowWindow(hwnd, 6)
            minimized = wait_for(lambda state: state.get('targetMinimized') and state.get('paused'))
            time.sleep(0.7)
            frozen = request('view')
            assert frozen['frames_written'] == minimized['frames_written']
            assert frozen['duration_sec'] == minimized['duration_sec']
            assert 'error' in request('resume')
            WIN.ShowWindow(hwnd, 9)
            wait_for(lambda state: state.get('paused') and not state.get('targetMinimized'))
            assert request('resume').get('ok')
            resumed = wait_for(lambda state: state.get('frames_written', 0) >= minimized['frames_written'] + 8)
            assert WIN.PostMessageW(hwnd, 0x10, 0, 0), ctypes.WinError()
            assert recorder.wait(timeout=8) == 0, 'Closing the target did not finalize the recording'
        finally:
            if recorder and recorder.poll() is None:
                subprocess.run([str(args.cli), '--stop'], capture_output=True, timeout=12)
                if recorder.poll() is None:
                    recorder.terminate()
                recorder.wait(timeout=5)
            if fixture.poll() is None:
                fixture.terminate()
            fixture.wait(timeout=5)
            fixture.stdout.close()

    ff = args.ffmpeg / 'bin'
    stream = probe(ff, output)['streams'][0]
    assert (stream['width'], stream['height']) == (320, 240)
    assert int(stream['nb_read_frames']) >= resumed['frames_written']
    top = run(ff / 'ffmpeg.exe', '-v', 'error', '-xerror', '-i', output,
              '-vf', 'crop=2:2:160:10,scale=1:1', '-pix_fmt', 'rgb24', '-f', 'rawvideo', '-')
    middle = run(ff / 'ffmpeg.exe', '-v', 'error', '-xerror', '-i', output,
                 '-vf', 'crop=2:2:160:120,scale=1:1', '-pix_fmt', 'rgb24', '-f', 'rawvideo', '-')
    assert max(top[:3]) > 120 and max(top[-3:]) < 30, 'Resized capture should have a black top margin'
    red = sum(r > 140 and g < 100 and b < 100 for r, g, b in zip(middle[::3], middle[1::3], middle[2::3]))
    green = sum(g > 140 and r < 100 and b < 100 for r, g, b in zip(middle[::3], middle[1::3], middle[2::3]))
    assert min(red, green) >= 2
    result = dict(frames=int(stream['nb_read_frames']), red=red, green=green,
                  resized_at_frame=resized['frames_written'], paused_frames=minimized['frames_written'],
                  paused_duration=minimized['duration_sec'], resumed_frames=resumed['frames_written'],
                  clean_close=True, sha256=sha(output))
    (args.evidence / 'window.json').write_text(json.dumps(result, indent=2), encoding='utf-8')
    print(json.dumps(result))


if __name__ == '__main__':
    main()
