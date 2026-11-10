"""Extract the actual ZIP, start installed binaries and use test drivers for isolated flows."""
import argparse
import ctypes
from ctypes import wintypes
import json
import os
from pathlib import Path
import shutil
import subprocess
import time
import zipfile

from test_recording import probe, run


def window_for(pid):
    win = ctypes.windll.user32
    callback = ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
    win.GetWindowThreadProcessId.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.DWORD)]
    win.GetWindowTextW.argtypes = [wintypes.HWND, wintypes.LPWSTR, ctypes.c_int]
    found = []

    @callback
    def each(hwnd, _):
        owner = wintypes.DWORD()
        win.GetWindowThreadProcessId(hwnd, ctypes.byref(owner))
        if owner.value == pid:
            title = ctypes.create_unicode_buffer(80)
            win.GetWindowTextW(hwnd, title, len(title))
            if title.value == 'wpsrecorder':
                found.append(hwnd)
                return False
        return True

    win.EnumWindows(each, 0)
    return found[0] if found else None


def main():
    parser = argparse.ArgumentParser()
    for name in ('archive', 'build', 'ffmpeg', 'evidence'):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    args.evidence.mkdir(parents=True, exist_ok=True)
    extracted = (args.evidence / 'extracted').resolve()
    extracted.mkdir()
    with zipfile.ZipFile(args.archive) as archive:
        assert all((extracted / name).resolve().is_relative_to(extracted) for name in archive.namelist())
        assert archive.testzip() is None
        archive.extractall(extracted)
    folder = extracted / 'exe_cli'
    system = Path(os.environ['SystemRoot'])
    env = {k: v for k, v in os.environ.items() if not k.upper().startswith(('QT_', 'QML', 'WPSRECORDER_'))}
    env['PATH'] = os.pathsep.join(map(str, (system / 'System32', system)))
    cli = folder / 'wpsrecorder_cli.exe'
    version = subprocess.check_output([str(cli), '--version'], cwd=extracted, env=env,
                                      text=True, timeout=12).strip()
    state = json.loads(subprocess.check_output([str(cli), '--status'], cwd=extracted,
                                                env=env, timeout=12))
    assert state['state'] == 'idle'
    startup = subprocess.STARTUPINFO()
    startup.dwFlags |= subprocess.STARTF_USESHOWWINDOW
    startup.wShowWindow = subprocess.SW_HIDE
    gui = subprocess.Popen([str(folder / 'wpsrecorder.exe')], cwd=extracted, env=env,
                           startupinfo=startup)
    try:
        until = time.monotonic() + 10
        hwnd = None
        while hwnd is None and time.monotonic() < until and gui.poll() is None:
            hwnd = window_for(gui.pid)
            time.sleep(0.05)
        assert hwnd is not None and gui.poll() is None
        post = ctypes.windll.user32.PostMessageW
        post.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM]
        assert post(hwnd, 0x10, 0, 0)
        assert gui.wait(timeout=8) == 0
    finally:
        if gui.poll() is None:
            gui.terminate()
            gui.wait(timeout=5)

    fixtures = ['cli_test_driver.exe', 'playback_test_driver.exe', 'gui_test_driver.exe',
                'plugins/platforms/qoffscreen.dll']
    samples = []
    copied = []
    ff = args.ffmpeg / 'bin'
    try:
        for name in fixtures:
            target = folder / name
            assert not target.exists()
            shutil.copy2(args.build / name, target)
            copied.append(target)
        synth = dict(env, WPSRECORDER_TEST_NAMESPACE='installed')
        for extension in ('mp4', 'mov', 'avi', 'flv'):
            path = (args.evidence / f'installed.{extension}').resolve()
            subprocess.run([str(folder / fixtures[0]), '--record', '--duration', '1',
                            '--res', '320x240', '--fps', '15', '--audio', 'mix', '--output', str(path)],
                           cwd=extracted, env=synth, check=True, timeout=18)
            run(ff / 'ffmpeg.exe', '-v', 'error', '-xerror', '-i', path, '-f', 'null', '-')
            samples.append(path)
        offscreen = dict(env, QT_QPA_PLATFORM='offscreen')
        playback = json.loads(subprocess.check_output([str(folder / fixtures[1]), *map(str, samples)],
                                                       cwd=extracted, env=offscreen, timeout=25))
        assert len(playback) == 4 and all(v['audio_bytes'] > 0 for v in playback.values())
        cut = (args.evidence / 'installed-cut.mp4').resolve()
        subprocess.run([str(folder / fixtures[2]), '--editor-smoke', str(samples[0]), str(cut)],
                       cwd=extracted, env=offscreen, check=True, timeout=20)
        assert int(probe(ff, cut)['streams'][0]['nb_read_frames']) == 9
    finally:
        for target in copied:
            target.unlink(missing_ok=True)
    report = dict(version=version, cli_state=state['state'], gui_started_and_closed=True,
                  path=env['PATH'], formats=[p.suffix for p in samples],
                  playback=playback, cut_frames=9)
    (args.evidence / 'package-smoke.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
    print(json.dumps(report))


if __name__ == '__main__':
    main()
