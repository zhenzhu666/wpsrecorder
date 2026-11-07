"""Phase 1 dependency boundary checks; this does not test a recorder."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile
import unittest

parser = argparse.ArgumentParser()
parser.add_argument('--build-dir', type=Path, required=True)
parser.add_argument('--ffmpeg-root', type=Path, required=True)
parser.add_argument('--media-dir', type=Path, required=True)
parser.add_argument('--qt-prefix', type=Path, required=True)
args, test_names = parser.parse_known_args()


class DependencyContract(unittest.TestCase):
    def test_dependency_inputs_match_pinned_hashes(self):
        root = Path(__file__).resolve().parents[2]
        path = root / 'docs/dependencies.lock.json'
        self.assertTrue(path.is_file(), 'Dependency hash lock has not been recorded')
        lock = json.loads(path.read_text(encoding='utf-8-sig'))
        self.assertGreater(len(lock['files']), 10)
        selected_roots = {'ffmpeg': args.ffmpeg_root.resolve(), 'qt_gtest': args.qt_prefix.resolve()}
        for entry in lock['files']:
            source = selected_roots[entry['root']] / entry['path']
            self.assertTrue(source.is_file(), f'Pinned dependency missing from selected root: {source}')
            self.assertEqual(hashlib.sha256(source.read_bytes()).hexdigest(), entry['sha256'], str(source))

    def test_ffmpeg_library_decodes_seeks_and_hands_frames_to_qt(self):
        executable = args.build_dir / 'Release/ffmpeg_decode_probe.exe'
        self.assertTrue(executable.is_file(), 'FFmpeg-to-Qt decode probe has not been built')
        run = Path(tempfile.mkdtemp(prefix='native-decode-', dir=args.media_dir.parent))
        for extension in ('mp4', 'mov', 'avi', 'flv'):
            with self.subTest(format=extension):
                preview = run / f'{extension}.png'
                result = subprocess.run([str(executable), str((args.media_dir / f'synthetic.{extension}').resolve()),
                    str(preview.resolve())], capture_output=True, text=True, timeout=30)
                (run / f'{extension}.json').write_text(result.stdout, encoding='utf-8')
                self.assertEqual(result.returncode, 0, result.stderr + result.stdout)
                info = json.loads(result.stdout)
                self.assertEqual(info['video_frames'], 300)
                self.assertGreaterEqual(info['audio_samples'], 480000)
                self.assertGreaterEqual(info['seek_seconds'], 4.95)
                self.assertLessEqual(info['seek_seconds'], 5.1)
                self.assertGreater(preview.stat().st_size, 1000)

    def test_msvc_can_call_qt_and_ffmpeg_in_one_process(self):
        executable = args.build_dir / 'Release/dependency_probe.exe'
        self.assertTrue(executable.is_file(), 'Native dependency probe has not been built')
        result = subprocess.run([str(executable)], capture_output=True, text=True, timeout=20)
        self.assertEqual(result.returncode, 0, result.stderr)
        info = json.loads(result.stdout)
        self.assertEqual(info['qt'], '5.15.11')
        self.assertEqual(info['avcodec_runtime'], info['avcodec_headers'])
        self.assertTrue(info['h264_encoder'])
        self.assertTrue(info['aac_encoder'])
        self.assertEqual(info['muxers'], ['mp4', 'mov', 'avi', 'flv', 'wav'])

    def test_five_synthetic_formats_have_expected_streams_and_decode(self):
        profiles = {'mp4': ('h264', 'aac'), 'mov': ('h264', 'aac'),
                    'avi': ('mpeg4', 'pcm_s16le'), 'flv': ('h264', 'aac'),
                    'wav': (None, 'pcm_s16le')}
        for extension, (video, audio) in profiles.items():
            with self.subTest(format=extension):
                media = args.media_dir / f'synthetic.{extension}'
                self.assertTrue(media.is_file(), f'Synthetic {extension} sample has not been generated')
                probe = subprocess.run([str(args.ffmpeg_root / 'bin/ffprobe.exe'), '-v', 'error',
                    '-show_streams', '-show_format', '-of', 'json', str(media)],
                    capture_output=True, text=True, timeout=20)
                self.assertEqual(probe.returncode, 0, probe.stderr)
                info = json.loads(probe.stdout)
                streams = {s['codec_type']: s for s in info['streams']}
                self.assertAlmostEqual(float(info['format']['duration']), 10.0, delta=0.25)
                self.assertEqual(streams['audio']['codec_name'], audio)
                if video:
                    self.assertEqual(streams['video']['codec_name'], video)
                    self.assertEqual((streams['video']['width'], streams['video']['height']), (640, 360))
                    self.assertEqual(streams['video']['avg_frame_rate'], '30/1')
                else:
                    self.assertNotIn('video', streams)
                decode = subprocess.run([str(args.ffmpeg_root / 'bin/ffmpeg.exe'), '-hide_banner',
                    '-v', 'error', '-xerror', '-i', str(media), '-f', 'null', '-'],
                    capture_output=True, text=True, timeout=30)
                self.assertEqual(decode.returncode, 0, decode.stderr)
                self.assertEqual(decode.stderr.strip(), '')


unittest.main(argv=['test_build_contract.py', *test_names], verbosity=2)
