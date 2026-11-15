"""Exercise the course CLI against a prepared, explicitly authorized single display."""
import argparse
import ctypes
import json
from pathlib import Path
import subprocess
import time
from ctypes import wintypes

from test_capture import fullscreen_samples
from test_native_region_mix import fixture_covers_region
from test_recording import probe, run, sha


def main():
    parser = argparse.ArgumentParser()
    for name in ('fixture', 'cli', 'ffmpeg', 'evidence'):
        parser.add_argument(name, type=Path)
    parser.add_argument('--duration', type=int, choices=(3, 30), default=3)
    args = parser.parse_args()
    evidence = args.evidence.resolve()
    evidence.mkdir(parents=True, exist_ok=False)
    cli = args.cli.resolve()
    ff = args.ffmpeg.resolve() / 'bin'
    win = ctypes.windll.user32
    win.SetThreadDpiAwarenessContext.argtypes = [ctypes.c_void_p]
    win.SetThreadDpiAwarenessContext(ctypes.c_void_p(-4))
    win.GetDC.argtypes = [wintypes.HWND]
    win.GetDC.restype = wintypes.HDC
    win.ReleaseDC.argtypes = [wintypes.HWND, wintypes.HDC]
    assert win.GetSystemMetrics(80) == 1, 'Prepare one synthetic-only display'
    width, height = win.GetSystemMetrics(0), win.GetSystemMetrics(1)
    scale = min(1920 / width, 1080 / height)
    fit_width, fit_height = round(width * scale), round(height * scale)
    previous_pointer = wintypes.POINT()
    pointer = (width // 3, height // 3)
    moved_pointer = False
    calls = []
    results = {}
    background_pending = False
    fixture = subprocess.Popen([str(args.fixture.resolve()), '--fixture-region'],
                               stdout=subprocess.PIPE, text=True)

    def covered():
        assert fixture.poll() is None and fixture_covers_region(
            win, [(width // 16, height // 16), (width // 2, height // 2),
                  (width // 2, height // 4)], width // 8, height // 8
        ), 'Synthetic test pattern is obscured'

    def command(*argv, guard=True):
        log = evidence / f'command-{len(calls)}.log'
        with log.open('w', encoding='utf-8') as sink:
            child = subprocess.Popen([str(cli), *argv], cwd=evidence, stdout=sink,
                                     stderr=subprocess.STDOUT)
            try:
                deadline = time.monotonic() + (args.duration + 15 if argv[0] == '--record' else 15)
                while child.poll() is None:
                    if guard:
                        covered()
                    assert time.monotonic() < deadline, argv
                    time.sleep(0.05)
            finally:
                if child.poll() is None:
                    child.terminate()
                    child.wait(timeout=5)
        result = dict(args=argv, exit=child.returncode, output=log.read_text(encoding='utf-8', errors='replace').strip())
        calls.append(result)
        print(json.dumps(result), flush=True)
        return result

    def verify(name, expected_fps, timed=False):
        output = evidence / name
        info = probe(ff, output)
        video, = info['streams']
        assert (video['codec_name'], video['width'], video['height']) == ('h264', 1920, 1080)
        assert video['avg_frame_rate'] == f'{expected_fps}/1'
        assert not output.with_suffix('.mp4.part').exists()
        fit = f'crop={fit_width}:{fit_height},scale=16:16'
        decoded = fullscreen_samples(run(ff / 'ffmpeg.exe', '-v', 'error', '-xerror', '-i', output,
                                        '-vf', fit, '-pix_fmt', 'rgb24', '-f', 'rawvideo', '-'))
        frames = len(decoded) // 3
        red = sum(r > 140 and g < 90 and b < 90 for r, g, b in zip(decoded[::3], decoded[1::3], decoded[2::3]))
        green = sum(g > 140 and r < 90 and b < 90 for r, g, b in zip(decoded[::3], decoded[1::3], decoded[2::3]))
        assert frames == int(video['nb_read_frames']) and red >= 3 and green >= 3
        cursor_crop = run(ff / 'ffmpeg.exe', '-v', 'error', '-xerror', '-i', output,
                          '-vf', 'fps=2,crop=960:540:480:270', '-pix_fmt', 'rgb24', '-f', 'rawvideo', '-')
        frame_bytes = 960 * 540 * 3
        cursor_frames = sum(any(min(cursor_crop[p:p + 3]) >= 220 for p in range(i, i + frame_bytes, 3))
                            for i in range(0, len(cursor_crop), frame_bytes))
        assert cursor_frames >= 2, 'Expected the mouse pointer over the synthetic color'
        if timed:
            assert frames == args.duration * expected_fps
            assert abs(float(info['format']['duration']) - args.duration) < 0.01
        results[name] = dict(frames=frames, red=red, green=green, cursor_frames=cursor_frames,
                             duration=float(info['format']['duration']), sha256=sha(output))

    try:
        assert int(fixture.stdout.readline()) != 0
        covered()
        assert win.GetCursorPos(ctypes.byref(previous_pointer)) and win.SetCursorPos(*pointer)
        moved_pointer = True
        idle = command('--status')
        assert idle['exit'] == 0 and json.loads(idle['output'])['state'] == 'idle'
        timed = command('--record', '--duration', str(args.duration), '--output', 'timed.mp4',
                        '--res', '1920x1080', '--fps', '30')
        background_pending = True
        started = command('--start', '--output', 'background.mp4')
        if started['exit'] == 0:
            try:
                limit = time.monotonic() + 2
                while time.monotonic() < limit:
                    covered()
                    time.sleep(0.05)
                status = command('--status')
                view = json.loads(status['output'])
                assert status['exit'] == 0 and view['state'] == 'recording' and view['frames_written'] > 20
            finally:
                assert command('--stop', guard=False)['exit'] == 0
        background_pending = False
        assert timed['exit'] == started['exit'] == 0, 'Unattended capture commands failed'
        verify('timed.mp4', 30, timed=True)
        verify('background.mp4', 30)
        idle = command('--status')
        assert idle['exit'] == 0 and json.loads(idle['output'])['state'] == 'idle'
    finally:
        if background_pending:
            command('--stop', guard=False)
        current = wintypes.POINT()
        if moved_pointer and win.GetCursorPos(ctypes.byref(current)) and (current.x, current.y) == pointer:
            win.SetCursorPos(previous_pointer.x, previous_pointer.y)
        fixture.terminate()
        fixture.wait(timeout=5)
        fixture.stdout.close()
        (evidence / 'cli.json').write_text(json.dumps(dict(calls=calls, recordings=results), indent=2),
                                         encoding='utf-8')


if __name__ == '__main__':
    main()
