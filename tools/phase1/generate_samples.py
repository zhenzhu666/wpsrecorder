"""Generate synthetic Phase 1 inputs with the reference FFmpeg CLI, not the product."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess

p = argparse.ArgumentParser()
p.add_argument('--ffmpeg-root', type=Path, required=True)
a = p.parse_args()
root = Path(__file__).resolve().parents[2]
run = root / 'work/runs/phase1'
media = run / 'media'
media.mkdir(parents=True, exist_ok=False)
ffmpeg = str(a.ffmpeg_root.resolve() / 'bin/ffmpeg.exe')
results = []
for extension in ('mp4', 'mov', 'avi', 'flv', 'wav'):
    target = media / f'synthetic.{extension}'
    command = [ffmpeg, '-hide_banner', '-nostdin', '-n']
    if extension != 'wav':
        command += ['-f', 'lavfi', '-i', 'testsrc2=size=640x360:rate=30:duration=10']
    command += ['-f', 'lavfi', '-i', 'sine=frequency=880:sample_rate=48000:duration=10']
    if extension != 'wav':
        command += ['-c:v', 'mpeg4' if extension == 'avi' else 'libx264', '-b:v', '1000k']
        if extension != 'avi':
            command += ['-preset', 'veryfast', '-pix_fmt', 'yuv420p']
    command += ['-c:a', 'pcm_s16le' if extension in ('avi', 'wav') else 'aac', str(target)]
    result = subprocess.run(command, capture_output=True, text=True, timeout=90)
    (run / f'generate-{extension}.log').write_text(result.stdout + result.stderr, encoding='utf-8')
    row = {'format': extension, 'command': command, 'exit_code': result.returncode}
    results.append(row)
    if result.returncode != 0:
        (run / 'generation.json').write_text(json.dumps(results, indent=2), encoding='utf-8')
        raise SystemExit(f'FFmpeg {extension} generation failed; see log')
    row['sha256'] = hashlib.sha256(target.read_bytes()).hexdigest()
    row['bytes'] = target.stat().st_size
(run / 'generation.json').write_text(json.dumps(results, indent=2) + '\n', encoding='utf-8')
print(f'Generated {len(results)} synthetic reference samples; no screen/audio device capture')
