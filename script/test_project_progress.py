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

    def test_passing_subset_leaves_the_full_criterion_open(self):
        with TemporaryDirectory() as temp:
            root = Path(temp)
            out = refresh(root).parent
            archive = root/'windows-reference'/'movement'
            (archive/'progress').mkdir(parents=True)
            (archive/'cases.csv').write_text('matching,expected\n534,534\n')
            item = dict(check='landwater', passed=534, total=534, partial=True,
                        recorded_at='2026-12-04T01:00:00+01:00', revision='local',
                        evidence='windows-reference/movement/cases.csv', detail='All open water routes matched.')
            (archive/'progress/landwater.json').write_text(json.dumps(item))
            row = next(r for r in collect(root, out) if r['id']=='landwater')
            self.assertEqual(row['status'], 'Unverified')
            self.assertEqual(row['detail'], item['detail'])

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
