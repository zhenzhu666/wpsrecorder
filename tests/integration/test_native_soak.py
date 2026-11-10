"""With Windows picker consent, measure a real 1080p window and WASAPI loopback."""
import argparse
from array import array
import base64
import csv
import ctypes
from ctypes import wintypes
import itertools
import json
import math
import os
from pathlib import Path
import subprocess
import time
import wave

from test_audio import amplitude
from test_recording import probe, run, sha


def control_pipe():
    session = wintypes.DWORD()
    assert ctypes.windll.kernel32.ProcessIdToSessionId(os.getpid(), ctypes.byref(session))
    raw = subprocess.check_output(['whoami.exe', '/user', '/fo', 'csv', '/nh'], text=True)
    sid = next(csv.reader(raw.strip().splitlines()))[-1]
    return rf'\\.\pipe\wpsrecorder-{session.value}-{sid}'


def write_cue(path):
    with wave.open(str(path), 'wb') as tone:
        tone.setparams((1, 2, 48000, 0, 'NONE', 'not compressed'))
        tone.writeframes(array('h', (int(5000 * math.sin(i * math.tau * 880 / 48000))
                                     for i in range(9600))).tobytes())


def calibrated_sync(visual, audio, reference):
    before, after, onset = reference
    assert 0 < before <= after <= onset, reference
    bracket_ms = (after - before) / 10_000
    assert bracket_ms <= 50 and onset - after <= 10_000_000, reference
    source_lag_ms = (onset - (before + after) / 2) / 10_000
    raw_ms = (audio - visual) * 1000
    corrected_ms = raw_ms - source_lag_ms
    # Bound the reference bracket and both media sampling steps.
    uncertainty_ms = bracket_ms / 2 + 1000 / 30 + 10
    return dict(visual_sec=visual, audio_sec=audio, raw_offset_ms=round(raw_ms, 2),
                source_lag_ms=round(source_lag_ms, 2), corrected_offset_ms=round(corrected_ms, 2),
                worst_case_abs_ms=round(abs(corrected_ms) + uncertainty_ms, 2),
                reference_qpc_100ns=reference)


def main():
    parser = argparse.ArgumentParser()
    for name in ('fixture', 'cli', 'ffmpeg', 'evidence'):
        parser.add_argument(name, type=Path)
    parser.add_argument('--fixture-only', action='store_true')
    args = parser.parse_args()
    args.evidence.mkdir(parents=True, exist_ok=True)
    output = (args.evidence / 'native-window-1080p30.mp4').resolve()
    cue = (args.evidence / 'cue.wav').resolve()
    write_cue(cue)
    fixture = subprocess.Popen([str(args.fixture), '--fixture-soak', str(cue)],
                               stdout=subprocess.PIPE, text=True)
    recorder = None
    cues = []
    references = []
    statuses = []
    screenshot = output.with_name('active.png')
    try:
        hwnd, width, height = map(int, fixture.stdout.readline().split())
        if args.fixture_only:
            print(json.dumps(dict(fixture_ready=True, native_size=[width, height], cue_sha256=sha(cue))))
            return
        win = ctypes.windll.user32
        post = win.PostMessageW
        post.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM]
        pipe = control_pipe()
        with (args.evidence / 'cli.log').open('wb') as log, (
                args.evidence / 'status.jsonl').open('w', encoding='utf-8') as status_log, (
                args.evidence / 'cue-reference.jsonl').open('w', encoding='utf-8') as reference_log:
            recorder = subprocess.Popen([str(args.cli), '--record', '--pick-target', '--window', str(hwnd),
                                         '--duration', '600', '--res', '1920x1080', '--fps', '30',
                                         '--audio', 'system', '--output', str(output)], stdout=log, stderr=log)
            stage = output.with_suffix('.mp4.part')
            begin = time.monotonic()
            while not stage.exists() and recorder.poll() is None and time.monotonic() - begin < 100:
                time.sleep(0.10)
            assert stage.exists() and recorder.poll() is None, 'Capture did not start; see cli.log'
            began = time.monotonic()
            targets = iter((3, 300, 590))
            next_cue = next(targets)
            while recorder.poll() is None and time.monotonic() - began < 640:
                sample = subprocess.run([str(args.cli), '--status'], capture_output=True, timeout=15)
                if sample.returncode and recorder.poll() is None:
                    if not statuses and time.monotonic() - began < 6:
                        time.sleep(0.1)
                        continue
                    raise RuntimeError(sample.stderr.decode(errors='replace'))
                state = json.loads(sample.stdout) if sample.returncode == 0 else {}
                if state.get('state') == 'recording':
                    seconds = state['duration_sec']
                    statuses.append(state)
                    print(json.dumps(state), file=status_log, flush=True)
                    if seconds >= next_cue:
                        assert post(hwnd, 0x8000 + 24, 0, 0), ctypes.WinError()
                        cues.append(seconds)
                        label, *timestamps = fixture.stdout.readline().split()
                        assert label == 'cue_reference', (label, timestamps)
                        references.append(tuple(map(int, timestamps)))
                        print(json.dumps(dict(cue_sec=seconds, qpc_100ns=references[-1])),
                              file=reference_log, flush=True)
                        calibrated_sync(0, 0, references[-1])
                        next_cue = next(targets, 999)
                    if seconds >= 10 and not screenshot.exists():
                        with open(pipe, 'r+b', buffering=0) as sock:
                            sock.write(b'shot ' + base64.b64encode(str(screenshot).encode()) + b'\n')
                            assert json.loads(sock.readline()).get('ok')
                    time.sleep(min(5, max(0.06, next_cue - seconds)))
                else:
                    time.sleep(0.1)
            assert recorder.poll() == 0, 'Recorder did not finalize; see cli.log'
            assert len(cues) == 3 and len(statuses) >= 110 and screenshot.is_file()
    finally:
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
    assert (video['width'], video['height'], video['avg_frame_rate']) == (1920, 1080, '30/1')
    assert audio['codec_name'] == 'aac'
    raw = run(ff / 'ffmpeg.exe', '-v', 'error', '-xerror', '-i', output,
              '-vf', 'crop=32:32:(iw-32)/2:(ih-32)/2,scale=1:1', '-pix_fmt', 'rgb24',
              '-f', 'rawvideo', '-')
    colors = ['white' if min(rgb) > 200 else 'red' if rgb[0] > 140 and rgb[1] < 100 else
              'green' if rgb[1] > 140 and rgb[0] < 100 else 'other'
              for rgb in zip(raw[::3], raw[1::3], raw[2::3])]
    audio_pcm = array('f')
    audio_pcm.frombytes(run(ff / 'ffmpeg.exe', '-v', 'error', '-xerror', '-i', output,
                            '-map', '0:a:0', '-ac', '1', '-ar', '48000', '-f', 'f32le', '-'))
    flashes = [i / 30 for i, color in enumerate(colors) if color == 'white' and
               (i == 0 or colors[i - 1] != 'white')]
    measured = []
    for cue_at, reference in zip(cues, references, strict=True):
        visual = min(flashes, key=lambda ts: abs(ts - cue_at))
        assert abs(visual - cue_at) < 0.5
        start = max(0, round((visual - 0.35) * 100))
        end = round((visual + 1.2) * 100)
        levels = [(slot, amplitude(audio_pcm, 880, slot * 480, 480)) for slot in range(start, end)]
        peak = max(level for _, level in levels)
        assert peak > 0.004, (visual, peak)
        onset = next(slot / 100 for slot, level in levels if level > peak * 0.4)
        measured.append(dict(calibrated_sync(visual, onset, reference), tone_peak=peak))
    longest = max(sum(1 for _ in group) for color, group in itertools.groupby(colors) if color != 'white')
    result = dict(native_size=[width, height], output_frames=len(colors),
                  duration=float(info['format']['duration']), longest_nonflash_run_frames=longest,
                  samples=len(statuses), peak_cpu_pct=max(state['cpu_pct'] for state in statuses),
                  first_mem_mb=statuses[0]['mem_mb'], last_mem_mb=statuses[-1]['mem_mb'],
                  peak_mem_mb=max(state['mem_mb'] for state in statuses),
                  sync=measured, media_sha256=sha(output), cue_sha256=sha(cue),
                  screenshot_sha256=sha(screenshot), fixture_sha256=sha(args.fixture))
    (args.evidence / 'native-soak.json').write_text(json.dumps(result, indent=2), encoding='utf-8')
    print(json.dumps(result))
    assert len(colors) == int(video['nb_read_frames']) >= 17999 and result['duration'] >= 599.96
    assert longest <= 18 and all(item['worst_case_abs_ms'] <= 100 for item in measured), result


if __name__ == '__main__':
    main()
