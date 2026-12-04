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

    def test_complete_match_series_includes_unfinished_games(self):
        with TemporaryDirectory() as temp:
            root = Path(temp)
            archive = root/'windows-reference'/'matches'
            archive.mkdir(parents=True)
            log = archive/'original-ai.log'
            lines = [f'PASS: original RandomGame Arid Conquest seed{i} at 60.123s result0 attacks5' for i in (1, 2, 4)]
            lines.append('FAIL: original RandomGame Arid Conquest seed3 at 12000.001s result-1 attacks4')
            log.write_text('\n'.join(lines))
            page = refresh(root)
            self.assertNotIn('Native skirmish results', page.read_text())
            log.with_suffix('.exit').write_text('1\n')
            refresh(root)
            self.assertIn('Seed 3 · 200:00</span><b>No winner', page.read_text())
            self.assertIn('won 3 of 4 seeds', page.read_text())
            captured = page.parent/'inputs'/'original-ai-failed.log'
            captured.write_text('\n'.join([*lines, 'GG_CHECKOUT fixture-commit', 'GG_EXIT 1']))
            self.assertIn('fixture-commit', refresh(root).read_text())
            captured.unlink()
            log.write_text('\n'.join(lines[:-1]))
            refresh(root)
            self.assertNotIn('Native skirmish results', page.read_text())

    def test_partial_run_keeps_earlier_evidence_for_unreached_checks(self):
        with TemporaryDirectory() as temp:
            root = Path(temp)
            out = refresh(root).parent
            inputs = out/'inputs'
            done = inputs/'gameplay-suite.log'
            done.write_text('PASS: computer workers shelter during a local raid\nPASS: original AI research gates\nGG_EXIT 0\n')
            failed = inputs/'gameplay-suite-failed.log'
            failed.write_text('FAIL: original AI research gates\nGG_CHECKOUT test-build\nGG_EXIT 124\n')
            rows = {r['id']: r for r in collect(root, out)}
            self.assertEqual((rows['raid']['status'], rows['raid']['file']), ('Verified', str(done)))
            self.assertEqual((rows['escrow']['status'], rows['escrow']['revision']), ('Differs', 'test-build'))
            self.assertIn('gameplay suite reached its time limit', refresh(root).read_text())

    def test_parallel_series_retain_independent_results(self):
        with TemporaryDirectory() as temp:
            root = Path(temp)
            out = refresh(root).parent
            archive = root/'windows-reference'/'roster'
            (archive/'progress').mkdir(parents=True)
            (archive/'report.md').write_text('Recorded trials')
            for index, (series, n) in enumerate([('Retreat', 2), ('Hunting', 3), ('Retreat', 3)]):
                item = dict(check='roster', series=series, passed=n, total=3, partial=True,
                            detail='Observed encounters.', evidence='windows-reference/roster/report.md',
                            recorded_at=f'2026-12-04T01:00:00.{index:06}+01:00', revision='fixture')
                (archive/f'progress/{index}.json').write_text(json.dumps(item))
                row = next(r for r in collect(root, out) if r['id']=='roster')
                self.assertEqual('Differs' if index < 2 else 'Unverified', row['status'])
            self.assertEqual(set(row['series']), {'Retreat', 'Hunting'})
            page = refresh(root)
            totals = json.loads((out/'history.json').read_text())[-1]['trials']
            self.assertEqual([3, 3], totals['Character behavior · Retreat'])
            self.assertIn('Hunting</a> · 3/3', page.read_text())

    def test_completed_and_interrupted_run(self):
        with TemporaryDirectory() as temp:
            path = Path(temp)
            status = record_run('sample', [sys.executable, '-c', 'print("PASS");raise SystemExit(4)'], inputs=path)
            self.assertEqual(status, 4)
            self.assertIn('GG_EXIT 4', (path/'sample-failed.log').read_text())
            with self.assertRaises(subprocess.TimeoutExpired):
                record_run('sample', [sys.executable, '-c', 'import time;time.sleep(2)'], inputs=path, timeout=.05)
            self.assertIn('GG_EXIT 124', (path/'sample-failed.log').read_text())


if __name__ == '__main__':
    unittest.main()
