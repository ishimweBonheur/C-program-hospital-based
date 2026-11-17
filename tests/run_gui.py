"""Run the real GTK integration test without touching application data."""
from pathlib import Path
import argparse
import os
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parent.parent
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--log', default='gui-results.txt', help='Log filename inside tests/')
parser.add_argument('--executable', default='dist/windows/hospital.exe', help='Application executable to smoke-test')
args = parser.parse_args()
if Path(args.log).name != args.log:
    parser.error('--log must be a filename, without directories')
log_path = root / 'tests' / args.log
env = os.environ.copy()
env['PATH'] = 'C:/msys64/ucrt64/bin;' + env.get('PATH', '')
env['G_DEBUG'] = 'fatal-warnings'
with tempfile.TemporaryDirectory(prefix='hospital-gui-') as directory:
    shutil.copytree(root / 'assets', Path(directory) / 'assets')
    try:
        result = subprocess.run([str(root / 'build/test_gui.exe')], cwd=directory,
                                env=env, capture_output=True, text=True, timeout=20)
    except subprocess.TimeoutExpired as exc:
        def decode(value):
            return value.decode(errors='replace') if isinstance(value, bytes) else (value or '')
        log = decode(exc.stdout) + decode(exc.stderr)
        log_path.write_text(log, encoding='utf8')
        print(log[-5000:])
        raise SystemExit('GUI test timed out')
    log = result.stdout + result.stderr
    log_path.write_text(log, encoding='utf8')
    print(log)
    if result.returncode:
        raise SystemExit(result.returncode)
    # Also exercise the production entry point and GtkApplication lifecycle.
    smoke = subprocess.run([str(root / args.executable), '--smoke-test'],
                           cwd=directory, env=env, capture_output=True, text=True, timeout=40)
    smoke_log = smoke.stdout + smoke.stderr
    with log_path.open('a', encoding='utf8') as output:
        output.write(smoke_log)
    print(smoke_log)
    raise SystemExit(smoke.returncode)
