"""Short, separately consented primary-display crop and physical two-endpoint mix."""
import argparse
from array import array
import ctypes
from ctypes import wintypes
import json
from pathlib import Path
import subprocess
import time
import winsound

from test_audio import amplitude
from test_native_soak import control_pipe, write_cue
from test_recording import probe, run, sha


def wait_for_consent_host(win, recorder):
    find = win.FindWindowExW
    find.argtypes = [wintypes.HWND, wintypes.HWND, wintypes.LPCWSTR, wintypes.LPCWSTR]
    find.restype = wintypes.HWND
    position = win.SetWindowPos
    position.argtypes = [wintypes.HWND, wintypes.HWND] + [ctypes.c_int] * 4 + [wintypes.UINT]
    owner = win.GetWindowThreadProcessId
    owner.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.DWORD)]
    deadline = time.monotonic() + 10
    while recorder.poll() is None and time.monotonic() < deadline:
        host = find(None, None, 'WpsRecorderDisplayPickerHost', None)
        while host:
            pid = wintypes.DWORD()
            owner(host, ctypes.byref(pid))
            if pid.value == recorder.pid:
                # The picker host temporarily sits above the full-screen test pattern.
                assert position(host, wintypes.HWND(-1), 0, 0, 0, 0, 0x0013), ctypes.WinError()
                return
            host = find(None, host, 'WpsRecorderDisplayPickerHost', None)
        time.sleep(0.05)
    raise RuntimeError('Recorder consent host did not appear; see cli.log')


def fixture_covers_region(win, points, white_right, white_bottom):
    # Composited capture borders can win hit-testing without obscuring the pattern.
    get_pixel = ctypes.windll.gdi32.GetPixel
    get_pixel.argtypes = [wintypes.HDC, ctypes.c_int, ctypes.c_int]
    get_pixel.restype = wintypes.DWORD
    dc = win.GetDC(None)
    if not dc:
        return False
    try:
        for x, y in points:
            pixel = get_pixel(dc, x, y)
            if pixel == 0xffffffff:
                return False
            r, g, b = pixel & 255, (pixel >> 8) & 255, (pixel >> 16) & 255
            if x < white_right and y < white_bottom:
                matches = min(r, g, b) >= 210
            else:
                matches = (r > 140 and g < 100 and b < 100) or (g > 140 and r < 100 and b < 100)
            if not matches:
                return False
        return True
    finally:
        win.ReleaseDC(None, dc)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--check-levels', action='store_true')
    for name in ('fixture', 'cli', 'ffmpeg', 'evidence'):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    duration = 20 if args.check_levels else 12
    system_cue = duration - 6
    args.evidence.mkdir(parents=True, exist_ok=True)
    output = (args.evidence / 'native-region-mix.mp4').resolve()
    cue = output.with_name('cue.wav')
    write_cue(cue)
    win = ctypes.windll.user32
    win.GetDC.argtypes = [wintypes.HWND]
    win.GetDC.restype = wintypes.HDC
    win.ReleaseDC.argtypes = [wintypes.HWND, wintypes.HDC]
    win.SetThreadDpiAwarenessContext.argtypes = [ctypes.c_void_p]
    win.SetThreadDpiAwarenessContext(ctypes.c_void_p(-4))
    assert win.GetSystemMetrics(80) == 1, 'Use an explicitly prepared single display'
    display_width, display_height = win.GetSystemMetrics(0), win.GetSystemMetrics(1)
    width, height = min(display_width // 12 * 2, 320), min(display_height // 12 * 2, 180)
    x, y = display_width // 16, display_height // 16
    pointer = (display_width // 8 - x + 30, 30)
    assert width > pointer[0] + 26 and height > 60
    pipe = control_pipe() if args.check_levels else None
    fixture = subprocess.Popen([str(args.fixture), '--fixture-region'], stdout=subprocess.PIPE, text=True)
    recorder = None
    tone_at = None
    pointer_at = None
    levels = []
    previous = wintypes.POINT()
    moved = False
    try:
        assert int(fixture.stdout.readline()) != 0
        points = [(px, py) for px in (x + 10, x + width // 2, x + width - 20)
                  for py in (y, y + height // 2, y + height - 1)]
        with (args.evidence / 'cli.log').open('wb') as log:
            recorder = subprocess.Popen([str(args.cli), '--record', '--pick-target',
                                         '--region', f'{x},{y},{width},{height}', '--duration', str(duration),
                                         '--res', f'{width}x{height}', '--fps', '30', '--audio', 'mix',
                                         '--output', str(output)], stdout=log, stderr=log)
            wait_for_consent_host(win, recorder)
            stage = output.with_suffix('.mp4.part')
            limit = time.monotonic() + 100
            while not stage.exists() and recorder.poll() is None and time.monotonic() < limit:
                time.sleep(0.08)
            assert stage.exists(), 'Recording did not start; see cli.log'
            startup_grace = time.monotonic() + 0.25
            limit = time.monotonic() + duration + 6
            while recorder.poll() is None and time.monotonic() < limit:
                if not fixture_covers_region(win, points, display_width // 8, display_height // 8):
                    assert time.monotonic() < startup_grace, 'Synthetic fixture pattern is obscured'
                    time.sleep(0.03)
                    continue
                reply = subprocess.run([str(args.cli), '--status'], capture_output=True, timeout=15)
                if reply.returncode == 0:
                    status = json.loads(reply.stdout)
                    if status['state'] == 'recording':
                        at = status['duration_sec']
                        if pipe:
                            with open(pipe, 'r+b', buffering=0) as sock:
                                sock.write(b'view\n')
                                view = json.loads(sock.readline())
                            levels.append(dict(at=at, **view['audio_levels']))
                        if at >= system_cue and tone_at is None:
                            winsound.PlaySound(str(cue), winsound.SND_FILENAME | winsound.SND_ASYNC)
                            tone_at = at
                        if at >= system_cue + 2 and pointer_at is None:
                            assert win.GetCursorPos(ctypes.byref(previous))
                            assert win.SetCursorPos(x + pointer[0], y + pointer[1])
                            pointer_at = at
                            moved = True
                time.sleep(0.12)
            assert recorder.poll() == 0 and tone_at is not None and pointer_at is not None
    finally:
        if moved:
            current = wintypes.POINT()
            if win.GetCursorPos(ctypes.byref(current)) and (current.x, current.y) == (x + pointer[0], y + pointer[1]):
                win.SetCursorPos(previous.x, previous.y)
        if recorder and recorder.poll() is None:
            subprocess.run([str(args.cli), '--stop'], capture_output=True, timeout=14)
            if recorder.poll() is None:
                recorder.terminate()
            recorder.wait(timeout=5)
        if fixture.poll() is None:
            fixture.terminate()
        fixture.wait(timeout=5)
        fixture.stdout.close()

    ff = args.ffmpeg / 'bin'
    info = probe(ff, output)
    video, audio = info['streams']
    assert (video['width'], video['height']) == (width, height) and audio['codec_name'] == 'aac'
    rgb = run(ff / 'ffmpeg.exe', '-v', 'error', '-xerror', '-i', output,
              '-pix_fmt', 'rgb24', '-f', 'rawvideo', '-')
    frames = len(rgb) // (width * height * 3)

    def pixel(i, px, py):
        start = (i * width * height + py * width + px) * 3
        return rgb[start:start + 3]

    white_corner = sum(min(pixel(i, 10, 10)) >= 210 for i in range(frames))
    center = [pixel(i, width - 20, height - 20) for i in range(frames)]
    red = sum(r > 140 and g < 100 for r, g, _ in center)
    green = sum(g > 140 and r < 100 for r, g, _ in center)
    px, py = pointer
    cursor_frames = sum(
        any(min(pixel(i, col, row)) >= 210 for row in range(py, py + 24) for col in range(px, px + 24))
        for i in range(int(pointer_at * 30) + 2, frames)
    )
    samples = array('f')
    samples.frombytes(run(ff / 'ffmpeg.exe', '-v', 'error', '-xerror', '-i', output,
                           '-map', '0:a:0', '-ac', '1', '-ar', '48000', '-f', 'f32le', '-'))
    mic_peak = max(map(abs, samples[24000:round((system_cue - 0.5) * 48000)]))
    tone_peak = max(amplitude(samples, 880, i * 480, 480)
                    for i in range(round(tone_at * 100), round((tone_at + 0.8) * 100)))
    evidence = dict(region=[x, y, width, height], frames=frames, white_corner_frames=white_corner,
                    red_frames=red, green_frames=green, cursor_frames=cursor_frames,
                    mic_peak_before_system_cue=mic_peak, system_tone_peak=tone_peak,
                    tone_at=tone_at, pointer_at=pointer_at, media_sha256=sha(output), cue_sha256=sha(cue))
    if args.check_levels:
        evidence['view_samples'] = levels
    (args.evidence / 'native-region-mix.json').write_text(json.dumps(evidence, indent=2), encoding='utf-8')
    print(json.dumps(evidence))
    assert frames >= duration * 30 - 1 and white_corner >= frames - 3 and red > 30 and green > 30
    assert cursor_frames >= 3 and mic_peak > 0.006 and tone_peak > 0.004, evidence
    if args.check_levels:
        assert max(item['mic'] for item in levels if 0.5 <= item['at'] < system_cue - 0.5) > 0.006
        assert max(item['system'] for item in levels if tone_at <= item['at'] < tone_at + 1.2) > 0.004


if __name__ == '__main__':
    main()
