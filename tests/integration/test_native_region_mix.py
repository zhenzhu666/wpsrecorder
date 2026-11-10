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
from test_native_soak import write_cue
from test_recording import probe, run, sha


def main():
    parser = argparse.ArgumentParser()
    for name in ('fixture', 'cli', 'ffmpeg', 'evidence'):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    args.evidence.mkdir(parents=True, exist_ok=True)
    output = (args.evidence / 'native-region-mix.mp4').resolve()
    cue = output.with_name('cue.wav')
    write_cue(cue)
    win = ctypes.windll.user32
    win.SetThreadDpiAwarenessContext.argtypes = [ctypes.c_void_p]
    win.SetThreadDpiAwarenessContext(ctypes.c_void_p(-4))
    assert win.GetSystemMetrics(80) == 1, 'Use an explicitly prepared single display'
    display_width, display_height = win.GetSystemMetrics(0), win.GetSystemMetrics(1)
    width, height = min(display_width // 12 * 2, 320), min(display_height // 12 * 2, 180)
    x, y = display_width // 16, display_height // 16
    pointer = (display_width // 8 - x + 30, 30)
    assert width > pointer[0] + 26 and height > 60
    fixture = subprocess.Popen([str(args.fixture), '--fixture-display'], stdout=subprocess.PIPE, text=True)
    recorder = None
    tone_at = None
    pointer_at = None
    previous = wintypes.POINT()
    moved = False
    try:
        assert fixture.stdout.readline().strip() == 'fixture_ready'
        with (args.evidence / 'cli.log').open('wb') as log:
            recorder = subprocess.Popen([str(args.cli), '--record', '--pick-target',
                                         '--region', f'{x},{y},{width},{height}', '--duration', '12',
                                         '--res', f'{width}x{height}', '--fps', '30', '--audio', 'mix',
                                         '--output', str(output)], stdout=log, stderr=log)
            stage = output.with_suffix('.mp4.part')
            limit = time.monotonic() + 100
            while not stage.exists() and recorder.poll() is None and time.monotonic() < limit:
                time.sleep(0.08)
            assert stage.exists(), 'Recording did not start; see cli.log'
            limit = time.monotonic() + 18
            while recorder.poll() is None and time.monotonic() < limit:
                reply = subprocess.run([str(args.cli), '--status'], capture_output=True, timeout=15)
                if reply.returncode == 0:
                    status = json.loads(reply.stdout)
                    if status['state'] == 'recording':
                        at = status['duration_sec']
                        if at >= 6 and tone_at is None:
                            winsound.PlaySound(str(cue), winsound.SND_FILENAME | winsound.SND_ASYNC)
                            tone_at = at
                        if at >= 8 and pointer_at is None:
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
    mic_peak = max(map(abs, samples[24000:264000]))
    tone_peak = max(amplitude(samples, 880, i * 480, 480)
                    for i in range(round(tone_at * 100), round((tone_at + 0.8) * 100)))
    evidence = dict(region=[x, y, width, height], frames=frames, white_corner_frames=white_corner,
                    red_frames=red, green_frames=green, cursor_frames=cursor_frames,
                    mic_peak_before_system_cue=mic_peak, system_tone_peak=tone_peak,
                    tone_at=tone_at, pointer_at=pointer_at, media_sha256=sha(output), cue_sha256=sha(cue))
    (args.evidence / 'native-region-mix.json').write_text(json.dumps(evidence, indent=2), encoding='utf-8')
    print(json.dumps(evidence))
    assert frames >= 359 and white_corner >= frames - 3 and red > 30 and green > 30
    assert cursor_frames >= 3 and mic_peak > 0.006 and tone_peak > 0.004, evidence


if __name__ == '__main__':
    main()
