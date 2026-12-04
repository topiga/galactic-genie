import json
import subprocess
import sys
from progress_capture import record_run
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from project_progress import collect, refresh


class ProgressTest(unittest.TestCase):
    def test_follow_evidence_and_keep_history(self):
        with TemporaryDirectory() as temp:
            research = Path(temp)
            page = refresh(research)
            out = page.parent
            inputs = out/'inputs'
            inputs.mkdir(exist_ok=True)
            for result, state in [('PASS', 'Verified'), ('FAIL', 'Differs')]:
                (inputs/'gameplay-suite.log').write_text(f'{result}: computer workers shelter during a local raid\n')
                refresh(research)
                self.assertEqual(state, next(r for r in collect(research, out) if r['id']=='raid')['status'])
            refresh(research)
            self.assertEqual(3, len(json.loads((out/'history.json').read_text())))
            self.assertNotIn('{{', page.read_text())
            self.assertEqual(10, page.read_text().count('<details id='))

    def test_completed_and_interrupted_run(self):
        with TemporaryDirectory() as temp:
            path = Path(temp)
            status = record_run('sample', [sys.executable, '-c', 'print("PASS");raise SystemExit(4)'], inputs=path)
            self.assertEqual(status, 4)
            self.assertIn('GG_EXIT 4', (path/'sample.log').read_text())
            with self.assertRaises(subprocess.TimeoutExpired):
                record_run('sample', [sys.executable, '-c', 'import time;time.sleep(2)'], inputs=path, timeout=.05)
            self.assertIn('GG_EXIT 124', (path/'sample.log').read_text())


if __name__ == '__main__':
    unittest.main()
