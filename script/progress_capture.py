"""Publish completed desktop test output to the local project dashboard."""
import os
from pathlib import Path
import signal
import subprocess
import sys
import tempfile


def _run(command, cwd, timeout, **streams):
    if timeout is None or os.name != 'posix':
        return subprocess.run(command, cwd=cwd, timeout=timeout, **streams).returncode
    # Children can inherit the log pipe. Stop the entire timed job before waiting for tee.
    with subprocess.Popen(command, cwd=cwd, start_new_session=True, **streams) as job:
        try:
            return job.wait(timeout)
        except BaseException:
            try:
                os.killpg(job.pid, signal.SIGKILL)
            except ProcessLookupError:
                pass
            raise


def record_run(name, command, *, cwd=None, timeout=None, inputs=None):
    if inputs is None:
        inputs = Path.home()/'Library/Application Support/Galactic Genie/Research/Project progress/inputs'
    if not inputs.is_dir():
        return _run(command, cwd, timeout)
    try:
        with tempfile.NamedTemporaryFile(dir=inputs, delete=False) as tmp:
            pending = Path(tmp.name)
    except OSError as exc:
        print(f'Progress log unavailable: {exc}', file=sys.stderr)
        return _run(command, cwd, timeout)
    try:
        rev = subprocess.run(['git', 'rev-parse', '--short', 'HEAD'], cwd=Path(__file__).resolve().parents[1],
                             capture_output=True, text=True)
        timed_out = None
        # tee keeps diagnostics visible and the previous complete run readable.
        with subprocess.Popen(['tee', str(pending)], stdin=subprocess.PIPE) as tee:
            try:
                status = _run(command, cwd, timeout, stdout=tee.stdin, stderr=subprocess.STDOUT)
            except subprocess.TimeoutExpired as exc:
                timed_out = exc
                status = 124
            finally:
                tee.stdin.close()
            copied = tee.wait()
        if copied == 0:
            try:
                with pending.open('a') as log:
                    if rev.returncode == 0:
                        log.write(f'\nGG_CHECKOUT {rev.stdout.strip()} (checkout at run start)\n')
                    log.write(f'GG_EXIT {status}\n')
                suffix = '.log' if status == 0 else '-failed.log'
                os.replace(pending, inputs/(name+suffix))
            except OSError as exc:
                print(f'Could not publish progress log: {exc}', file=sys.stderr)
        if timed_out:
            raise timed_out
        return status
    finally:
        pending.unlink(missing_ok=True)


if __name__ == '__main__':
    sys.exit(record_run('desktop-smoke', sys.argv[1:]))
