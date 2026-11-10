"""Verify scoped capture and both screenshot entry points with one synthetic source."""
import argparse
import json
from pathlib import Path
import subprocess
import tempfile
import time

from test_recording import pixels, probe, sha


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('driver', type=Path)
    parser.add_argument('ffmpeg', type=Path)
    parser.add_argument('evidence', type=Path)
    args = parser.parse_args()
    args.evidence.mkdir(parents=True, exist_ok=True)
    ff = args.ffmpeg / 'bin'
    region = ('--region', '36,8,20,16')

    def call(*flags, success=True):
        result = subprocess.run([str(args.driver), *map(str, flags)],
                                text=True, capture_output=True, timeout=20)
        assert (result.returncode == 0) == success, result
        return result

    with tempfile.TemporaryDirectory(dir=args.evidence) as tmp:
        scratch = Path(tmp)
        idle = scratch / 'idle.png'
        active = scratch / 'active.png'
        video = scratch / 'region.mp4'
        call('--snapshot', *region, '--output', idle)
        call('--start', *region, '--res', '40x32', '--fps', '15', '--output', video)
        try:
            time.sleep(0.45)
            call('--active-shot', '--output', active)
            assert json.loads(call('--status').stdout)['state'] == 'recording'
        finally:
            call('--stop')
        before = sha(active)
        error = call('--snapshot', *region, '--output', active, success=False)
        assert 'refusing to overwrite' in error.stderr and sha(active) == before
        rejected = scratch / 'outside.png'
        call('--snapshot', '--region', '50,0,20,20', '--output', rejected, success=False)
        assert not rejected.exists()

        def verify(path, width, height):
            stream = probe(ff, path)['streams'][0]
            assert (stream['width'], stream['height']) == (width, height), stream
            colors = pixels(ff, path)
            assert colors and all(r < 90 and g > 145 and b < 90
                                  for r, g, b in zip(colors[::3], colors[1::3], colors[2::3])), colors
            return len(colors) // 3

        verify(idle, 20, 16)
        verify(active, 20, 16)
        frames = verify(video, 40, 32)
        assert frames >= 5
        result = dict(region=[36, 8, 20, 16], png_size=[20, 16], output_size=[40, 32],
                      decoded_video_frames=frames, png_sha256=before, overwrite_rejected=True)
        for path in (idle, active, video):
            path.replace(args.evidence / path.name)
        (args.evidence / 'scope.json').write_text(json.dumps(result, indent=2), encoding='utf-8')
        print(json.dumps(result))


if __name__ == '__main__':
    main()
