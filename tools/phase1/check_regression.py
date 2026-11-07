"""Phase 1 document/native-workflow regression and scope check, not product tests."""
import hashlib
import json
from pathlib import Path
import re

root = Path(__file__).resolve().parents[2]
feature = root / 'specs/001-recording-mvp'
documents = [root / item for item in ('README.md', 'AGENTS.md', 'PROJECT_WORKFLOW.md', '.specify/memory/constitution.md')]
documents += sorted((root / 'docs').glob('*.md')) + sorted(feature.rglob('*.md'))
links = 0
for path in documents:
    content = path.read_text(encoding='utf-8-sig')
    assert content.strip(), f'Empty document: {path}'
    assert not re.search(r'\[PROJECT_NAME\]|\[FEATURE NAME\]|\[###|\$ARGUMENTS|NEEDS CLARIFICATION|ACTION REQUIRED', content), path
    for target in re.findall(r'\]\(([^)]+)\)', content):
        if '://' in target or target.startswith('#'):
            continue
        assert (path.parent / target.split('#')[0]).exists(), f'Broken link {path}: {target}'
        links += 1
expected = {f'FR-{n:03}' for n in range(1, 25)} | {f'AR-{n:03}' for n in range(1, 7)}
spec = (feature / 'spec.md').read_text(encoding='utf-8')
assert set(re.findall(r'^\| ((?:FR|AR)-\d{3}) \|', spec, re.M)) == expected
acceptance = (root / 'docs/acceptance.md').read_text(encoding='utf-8')
mapped = set(re.findall(r'(?:FR|AR)-\d{3}', acceptance))
for prefix, first, last in re.findall(r'(FR|AR)-(\d{3})\.\.(\d{3})', acceptance):
    mapped.update(f'{prefix}-{n:03}' for n in range(int(first), int(last) + 1))
assert expected <= mapped, f'Unmapped: {expected - mapped}'
tasks = re.findall(r'^- \[(.)\] T(\d{3}) ', (feature / 'tasks.md').read_text(encoding='utf-8'), re.M)
assert [int(n) for _, n in tasks] == list(range(1, 37))
assert all(mark == ' ' for mark, n in tasks if int(n) > 2), 'A later Phase has been marked complete'
manifest = json.loads((root / 'docs/upstream-manifest.json').read_text(encoding='utf-8-sig'))
for item in manifest:
    assert hashlib.sha256((root / item['path']).read_bytes()).hexdigest() == item['sha256'], item['path']
assert not (root / 'openspec').exists()
assert not (root / 'src/recording').exists(), 'Phase 2 product code unexpectedly exists'
result = {'scope': 'Phase 1 documents and stage boundary only', 'documents': len(documents),
    'local_links': links, 'requirements_mapped': len(expected), 'tasks': len(tasks),
    'later_tasks_unchecked': True, 'upstream_unchanged': len(manifest), 'result': 'PASS'}
(root / 'work/runs/phase1/document-regression.json').write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
print(json.dumps(result))
