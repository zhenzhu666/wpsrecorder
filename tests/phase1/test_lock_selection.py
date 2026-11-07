"""Regression: hash validation must follow actual selected dependencies, not old hints."""
import argparse
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

p = argparse.ArgumentParser()
p.add_argument('--build-dir', type=Path, required=True)
p.add_argument('--ffmpeg-root', type=Path, required=True)
p.add_argument('--qt-prefix', type=Path, required=True)
a = p.parse_args()
root = Path(__file__).resolve().parents[2]


class LockSelection(unittest.TestCase):
    def run_lock_check(self, selected):
        return subprocess.run([sys.executable, '-B', str(Path(__file__).with_name('test_build_contract.py')),
            '--build-dir', str(a.build_dir), '--ffmpeg-root', str(selected), '--qt-prefix', str(a.qt_prefix),
            '--media-dir', str(root / 'work/runs/phase1/media'),
            'DependencyContract.test_dependency_inputs_match_pinned_hashes'],
            capture_output=True, text=True, timeout=30)

    def test_wrong_selected_dependency_directory_is_rejected(self):
        selected = Path(tempfile.mkdtemp(prefix='wrong-dependency-', dir=root / 'work/runs/phase1'))
        result = self.run_lock_check(selected)
        self.assertNotEqual(result.returncode, 0, 'Checker trusted old lock roots despite a different selected directory')

    def test_modified_selected_dependency_is_rejected(self):
        selected = Path(tempfile.mkdtemp(prefix='modified-dependency-', dir=root / 'work/runs/phase1'))
        lock = json.loads((root / 'docs/dependencies.lock.json').read_text(encoding='utf-8-sig'))
        entry = next(item for item in lock['files'] if item['root'] == 'ffmpeg')
        changed = selected / entry['path']
        changed.parent.mkdir(parents=True, exist_ok=True)
        changed.write_bytes(b'controlled altered dependency input')
        result = self.run_lock_check(selected)
        self.assertNotEqual(result.returncode, 0, 'Checker ignored a modified selected dependency')


unittest.main(argv=['test_lock_selection.py'], verbosity=2)
