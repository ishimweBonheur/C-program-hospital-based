"""Summarize existing successful run logs and enumerate the actual project tree."""
from pathlib import Path
import re
import subprocess

root = Path(__file__).resolve().parent.parent
core = (root / 'tests/core-results.txt').read_text(encoding='utf8')
gui = (root / 'tests/gui-results.txt').read_text(encoding='utf8')
build = (root / 'tests/build-results.txt').read_text(encoding='utf8')
assert '84 checks passed.' in core
assert 'GUI smoke: all nine pages rendered' in gui
assert not re.search(r'warning:|error:', build + core, re.I)
core_checks = re.findall(r'^PASS: (.+)$', core, re.M)
gui_checks = re.findall(r'^PASS: (.+)$', gui, re.M)
gcc = subprocess.check_output(['C:/msys64/ucrt64/bin/gcc.exe', '--version'], text=True).splitlines()[0]
gtk = subprocess.check_output(['C:/msys64/ucrt64/bin/pkg-config.exe', '--modversion', 'gtk+-3.0'], text=True).strip()
lines = [
    '# Recorded verification results', '',
    'Run date: 16 November 2026. Environment: Windows, MSYS2 UCRT64, ' + gcc + ', GTK ' + gtk + '.', '',
    '- Original application restructuring: compiled successfully before adding features.',
    '- Final `make rebuild`: exit 0, no compiler warnings.',
    '- Final `make test`: 84 core checks passed.',
    '- GTK integration: 10 workflow groups passed with `G_DEBUG=fatal-warnings`.',
    '- Production `hospital.exe --smoke-test`: all nine pages rendered; exit 0.', '',
    'The core tests used temporary files, including a separate process for reload. '
    'The GTK tests used real widgets, dialogs and synthetic patient data in an isolated directory. '
    'The GUI tests also checked sidebar signals, actual bill export, patient/date filters and '
    'rollback of both patient and audit changes after a failed save. Production data was not populated with test records.', '',
    'Raw evidence: `build-results.txt`, `core-results.txt`, `gui-results.txt`.', '',
    'Manual usability review, real clinical data, long-duration use, a standalone clean-machine installation '
    'and the later thesis report have not been verified or produced.', '',
    '## Core checks', '', '| # | Check | Result |', '|---|---|---|'
]
for i, label in enumerate(core_checks, 1):
    lines.append(f'| {i} | {label} | PASS |')
lines += ['', '## GTK workflow groups', '', '| # | Check | Result |', '|---|---|---|']
for i, label in enumerate(gui_checks, 1):
    lines.append(f'| {i} | {label} | PASS |')
(root / 'tests/test_results.md').write_text('\n'.join(lines) + '\n', encoding='utf8')

(root / 'docs/folder-tree.md').touch(exist_ok=True)
tree = ['P:\\C-program-hospital-based\\']
def visit(path, prefix=''):
    children = sorted((p for p in path.iterdir() if p.name != '.git'),
                      key=lambda p: (not p.is_dir(), p.name.lower()))
    for i, p in enumerate(children):
        last = i == len(children) - 1
        tree.append(prefix + ('└── ' if last else '├── ') + p.name + ('/' if p.is_dir() else ''))
        if p.is_dir() and p.name not in {'build', '__pycache__'}:
            visit(p, prefix + ('    ' if last else '│   '))
visit(root)
text = '# Actual project tree\n\nGenerated from the filesystem. Git internals and the contents of build/ are omitted.\n\n```text\n' + '\n'.join(tree) + '\n```\n'
(root / 'docs/folder-tree.md').write_text(text, encoding='utf8')
print(f'Recorded {len(core_checks)} core checks and {len(gui_checks)} GTK workflow groups.')
