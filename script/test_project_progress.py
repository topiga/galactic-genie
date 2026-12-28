import json
import os
import subprocess
import sys
from progress_capture import record_run
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest import mock
from xml.etree import ElementTree

from project_progress import collect, refresh


class ProgressTest(unittest.TestCase):
    def test_farm_link_uses_latest_complete_report_without_awarding_credit(self):
        with TemporaryDirectory() as temp:
            root = Path(temp)
            folder = root/'native-reliability-local'
            for i in (1, 2, 3):
                report = folder/f'Windows-{i}'
                report.mkdir(parents=True)
                page = report/'index.html'
                page.write_text('observations')
                os.utime(page, (i, i))
                if i < 3:
                    (report/'farm-sites.csv').touch()
            text = refresh(root).read_text()
            self.assertIn('href="../native-reliability-local/Windows-2/index.html"', text)
            self.assertNotIn('Windows-3/', text)
            self.assertNotIn('Windows-1/', text)
            (folder/'Windows-1/farm-sites.csv').unlink()
            (folder/'Windows-2/farm-sites.csv').unlink()
            self.assertNotIn('Farm assignments ↗', refresh(root).read_text())

    def test_stale_png_is_not_linked_if_renderer_is_unavailable(self):
        with TemporaryDirectory() as temp:
            root = Path(temp)
            out = root/'Project progress'
            out.mkdir()
            png = out/'progress-chart.png'
            png.write_bytes(b'old snapshot')
            os.utime(png, (1, 1))
            with mock.patch('project_progress.shutil.which', return_value=None):
                html = refresh(root).read_text()
            self.assertNotIn('href="progress-chart.png"', html)
            self.assertIn('href="progress.svg"', html)
            self.assertEqual(png.read_bytes(), b'old snapshot')

    def test_exported_chart_tracks_the_same_checks_as_the_dashboard(self):
        with TemporaryDirectory() as temp:
            root = Path(temp)
            page = refresh(root)
            chart = page.with_name('progress.svg')
            ns = {'s': 'http://www.w3.org/2000/svg'}
            def labels():
                return [t.text for t in ElementTree.parse(chart).findall('.//s:text', ns)]
            self.assertEqual(len(ElementTree.parse(chart).findall('s:g', ns)), 10)
            self.assertIn('0/40 Clone Campaigns checks verified · 0%', labels())
            self.assertIn('Expanding Fronts (separate)', labels())
            (page.parent/'inputs/gameplay-suite.log').write_text('PASS: computer workers shelter during a local raid\nGG_EXIT 0\n')
            refresh(root)
            self.assertIn('1/40 Clone Campaigns checks verified · 2.5%', labels())
            self.assertIn('href="progress.svg"', page.read_text())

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
            self.assertEqual(10, page.read_text().count('<span class="name">'))

    def test_area_links_only_include_open_base_checks(self):
        with TemporaryDirectory() as temp:
            root = Path(temp)
            page = refresh(root)
            (page.parent/'inputs'/'gameplay-suite.log').write_text(
                'PASS: computer workers shelter during a local raid\n')
            body = refresh(root).read_text()
            self.assertEqual(3, body.count('<details id="area-'))
            self.assertIn('1/17 verified', body)
            self.assertIn('0/15 verified', body)
            self.assertIn('0/8 verified', body)
            self.assertEqual(39, body.count('href="#check-'))
            for row in collect(root, page.parent):
                self.assertEqual(body.count(f'id="check-{row["id"]}"'), 1)
                expected = row['status'] != 'Verified' and row['subsystem'] != 'Expanding Fronts'
                self.assertEqual(body.count(f'href="#check-{row["id"]}"'), int(expected))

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

    def test_rng_chart_uses_comparable_measured_runs(self):
        with TemporaryDirectory() as temp:
            root = Path(temp)
            folder = root/'windows-reference/full-seed2-474-a-2026-12-01'
            folder.mkdir(parents=True)
            report = ('Original steps 52068 native steps 52068 compared 52068 native end 3910134\n'
                      'Paired RNG exact 6032 first miss 453136 work exact 49999 first miss 1088829\n'
                      'FINISH original [(3910134, 2, 1)] native []\n')
            (folder/'comparison-123abcd.txt').write_text(report)
            (folder/'comparison-234abcd.txt').write_text(report.replace('6032 first miss 453136','6000 first miss None'))
            (folder/'comparison-345abcd.txt').write_text(report.replace('3910134, 2, 1','30000, 2, 1'))
            html = refresh(root).read_text()
            self.assertIn('7:33.136', html)
            self.assertIn('11.6% of the Windows match clock', html)
            self.assertIn('1 recorded comparison', html)
            (folder/'comparison-456abcd.txt').write_text(report.replace('6032 first miss 453136','52068 first miss None'))
            html = refresh(root).read_text()
            self.assertIn('matched through the Windows finish', html)
            self.assertIn('100.0% of the Windows match clock', html)

    def test_paired_outcomes_accept_an_early_win_and_reject_truncated_runs(self):
        with TemporaryDirectory() as temp:
            root = Path(temp)
            two = root/'windows-reference/full-seed2-474-a-2026-12-01'
            four = root/'windows-reference/full-seed4-607-a-2026-12-02'
            for folder in (two, four):
                folder.mkdir(parents=True)
            original = 'Original steps 52068 native steps 52068 compared 52068 native end 3910134\n'
            finish = 'FINISH original [(3910134, 2, 1)] native []\n'
            (two/'comparison-123abcd.txt').write_text(original + finish)
            (two/'comparison-234abcd.txt').write_text(original.replace('native end 3910134', 'native end 3000') + finish)
            (four/'comparison-345abcd.txt').write_text("original finish ['WIN', '3743103', '2', '1'] native "
                "['RESULT', '3275071', '0', 'P2=0', 'P3=1', 'pop=11/55'] steps 49843 43609\n")
            page = refresh(root).read_text()
            for expected in ('No winner by Windows finish', '54:35.071', '7:48.032 earlier', '123abcd', '345abcd'):
                self.assertIn(expected, page)
            self.assertNotIn('234abcd', page)
            extension = two/'continuation-123abcd.log'
            measured = 'WINDOWS_END 3910134 123abcd\nRESULT 5665040 0 P2=0 P3=1 pop=4/48\nLAST 5665040\n'
            extension.write_text(measured.replace('LAST 5665040', 'LAST 5600000'))
            self.assertIn('No winner by Windows finish', refresh(root).read_text())
            sample = ('WINDOWS_END 3910134 123abcd\nMATCH_STATE 4800003 attacks=2449 '
                      'centers=1/1 workers=30/30 population=61/58\nOBSERVED_TO 4800003\n')
            extension.write_text(sample)
            self.assertIn('Both Command Centers standing at 1:20:00.003', refresh(root).read_text())
            extension.write_text(sample.replace('OBSERVED_TO 4800003', 'OBSERVED_TO 1'))
            self.assertIn('No winner by Windows finish', refresh(root).read_text())
            extension.write_text(measured)
            extended = refresh(root).read_text()
            self.assertIn('P3 · 1:34:25.040', extended)
            self.assertIn('29:14.906 later', extended)
            self.assertIn('Native clock after Windows finish', extended)
            seed = next(r for r in collect(root, root/'Project progress') if r['id'] == 'seed2')
            self.assertEqual((seed['status'], seed['revision']), ('Differs', '123abcd'))
            self.assertIn('P3 won at 1:34:25.040', seed['detail'])
            win = finish.replace('native []', "native [['3910134', '0', 'P2=0', 'P3=1', 'pop=1/10']]")
            (two/'comparison-456abcd.txt').write_text(original + win)
            seed = next(r for r in collect(root, root/'Project progress') if r['id'] == 'seed2')
            self.assertEqual((seed['status'], seed['revision']), ('Verified', '456abcd'))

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

    def test_successful_subset_preserves_previous_failure_until_retested(self):
        with TemporaryDirectory() as temp:
            root = Path(temp)
            out = refresh(root).parent
            archive = root/'windows-reference'/'baseline'
            archive.mkdir(parents=True)
            older = archive/'gameplay-suite.log'
            older.write_text('FAIL: original AI research gates\nGG_CHECKOUT older\nGG_EXIT 1\n')
            subset = out/'inputs'/'gameplay-suite.log'
            subset.write_text('PASS: computer workers shelter during a local raid\nGG_CHECKOUT newer\nGG_EXIT 0\n')
            rows = {r['id']: r for r in collect(root, out)}
            self.assertEqual((rows['escrow']['status'], rows['escrow']['file']), ('Differs', str(older)))
            self.assertEqual((rows['raid']['status'], rows['raid']['revision']), ('Verified', 'newer'))
            subset.write_text('PASS: original AI research gates\nGG_CHECKOUT retested\nGG_EXIT 0\n')
            rows = {r['id']: r for r in collect(root, out)}
            self.assertEqual((rows['escrow']['status'], rows['escrow']['revision']), ('Verified', 'retested'))

    def test_newer_failed_retry_explains_the_changed_status(self):
        with TemporaryDirectory() as temp:
            root = Path(temp)
            out = refresh(root).parent
            archive = root/'windows-reference'/'restarts'
            (archive/'progress').mkdir(parents=True)
            for i, name in enumerate(['full', 'Empire', 'Tutorial']):
                (archive/name).write_text('Evidence')
                item = dict(check='campaign', passed=int(i != 1), total=1,
                            detail=name + ' result', evidence='windows-reference/restarts/' + name,
                            recorded_at=f'2026-12-04T01:00:0{i}+01:00', revision=name)
                if i:
                    item['series'] = name
                (archive/'progress'/(name + '.json')).write_text(json.dumps(item))
            row = next(r for r in collect(root, out) if r['id']=='campaign')
            self.assertEqual(row['status'], 'Differs')
            self.assertIn('Empire result', row['detail'])
            self.assertIn('full result', row['detail'])
            self.assertEqual(row['revision'], 'full')

    def test_recent_trials_precede_older_summary_without_replacing_it(self):
        with TemporaryDirectory() as temp:
            root = Path(temp)
            out = refresh(root).parent
            (root/'trial.txt').write_text('Evidence')
            (out/'observations').mkdir(exist_ok=True)
            for i, name in enumerate(['Roster', 'Archers', 'Scouts']):
                item = dict(check='roster', passed=int(i != 0), total=1,
                            detail=name + ' result', evidence='trial.txt',
                            recorded_at=f'2026-12-04T01:00:0{i}+01:00', revision=name)
                if i:
                    item['series'] = name
                (out/'observations'/(name + '.json')).write_text(json.dumps(item))
            block = refresh(root).read_text().split('id="check-roster"', 1)[1].split('</li>', 1)[0]
            self.assertLess(block.index('Scouts result'), block.index('Archers result'))
            self.assertLess(block.index('Archers result'), block.index('Roster result'))
            self.assertIn('<em>Differs</em>', block)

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
            self.assertIn('<span class="name">Character behavior</span>', page.read_text())

    def test_campaign_coverage_keeps_native_and_paired_runs_separate(self):
        with TemporaryDirectory() as temp:
            root = Path(temp).resolve()
            page = refresh(root)
            self.assertNotIn('<h2>Campaign missions</h2>', page.read_text())
            observations = page.parent/'observations'
            observations.mkdir(exist_ok=True)
            for name, count, label in [
                    ('Native campaign victories across builds', 57, 'Native victories across builds'),
                    ('Original missions completed in paired playthroughs', 4, 'Completed on both macOS and Windows')]:
                evidence = f'{count} missions.log'
                (root/evidence).touch()
                item = dict(check='campaign', partial=True, series=name, passed=count, tested=count,
                            total=57, recorded_at='2026-12-23T09:00:00+01:00', evidence=evidence, detail=name)
                (observations/f'{count}.json').write_text(json.dumps(item))
                html = refresh(root).read_text()
                self.assertIn(f'href="../{count}%20missions.log">{label}</a><strong>{count} / 57</strong>', html)
                self.assertIn('0/17 verified', html)
            self.assertIn('Native victories across builds', html)
            self.assertNotIn('<h2>Latest measurements</h2>', html)
            (root/'4 missions.log').unlink()
            html = refresh(root).read_text()
            self.assertIn('Native victories across builds', html)
            self.assertNotIn('Completed on both macOS and Windows', html)

    def test_campaign_sequences_count_only_latest_matching_profile_evidence(self):
        with TemporaryDirectory() as temp:
            root = Path(temp).resolve()
            out = refresh(root).parent
            observations = out/'observations'
            observations.mkdir(exist_ok=True)
            for i, (name, count, size) in enumerate([
                    ('Confederacy', 7, 7), ('Chewbacca', 1, 7), ('Chewbacca', 2, 7),
                    ('Rebel Alliance', 7, 7), ('Other', 7, 7)]):
                evidence = f'run {i}.log'
                (root/evidence).touch()
                item = dict(check='campaign', partial=True,
                            series=f'{name} victories on one persistent profile',
                            passed=count, tested=count, total=size, detail=name,
                            recorded_at=f'2026-12-23T09:0{i}:00+01:00', evidence=evidence)
                (observations/f'{i}.json').write_text(json.dumps(item))
            html = refresh(root).read_text()
            self.assertIn('Campaign progress across restarts', html)
            self.assertIn('9 / 57', html)
            self.assertIn('1 of 8 campaigns complete', html)
            self.assertIn('Chewbacca 2/7</a><small>5 left to verify', html)
            self.assertIn('Confederacy 7/7</a><small>Complete', html)
            self.assertIn('Rebel Alliance 0/8</span><small>No sequence verified', html)
            self.assertEqual(html.count('No sequence verified'), 6)
            self.assertIn('href="../run%202.log">Chewbacca 2/7</a>', html)
            self.assertIn('0/17 verified', html)
            receipt = observations/'2.json'
            record = json.loads(receipt.read_text())
            self.assertNotIn('class="retry-note"', html)
            record['tested'] = 3
            record['detail'] = 'Landing failed <west> & east.'
            receipt.write_text(json.dumps(record))
            html = refresh(root).read_text()
            self.assertIn('Chewbacca 2/7</a><small>1 to retry · 4 untested', html)
            self.assertIn('1 to retry · 47 untested', html)
            self.assertEqual(html.count('class="retry-note"'), 1)
            self.assertIn('class="retry-note">Landing failed &lt;west&gt; &amp; east.', html)
            self.assertIn('9 / 57', html)
            self.assertIn('0/17 verified', html)
            (root/'run 2.log').unlink()
            restored = refresh(root).read_text()
            self.assertIn('8 / 57', restored)
            self.assertNotIn('class="retry-note"', restored)

    def test_measurements_show_regression_and_scope_without_awarding_credit(self):
        with TemporaryDirectory() as temp:
            root = Path(temp)
            out = refresh(root).parent
            (out/'observations').mkdir(exist_ok=True)
            (root/'trial.txt').write_text('Evidence')
            for i, (n, tested, total, label) in enumerate([
                    (3, 3, 5, 'First measurement'), (2, 4, 5, '-1 matched'),
                    (4, 4, 5, '+2 matched'), (6, 6, 6, 'Scope changed from 5 trials')]):
                item = dict(check='save', series='Load & resume', passed=n, total=total,
                            tested=tested, detail='Fixture', evidence='trial.txt',
                            recorded_at=f'2026-12-04T01:0{i}+01:00')
                (out/'observations'/'save.json').write_text(json.dumps(item))
                html = refresh(root).read_text()
                self.assertIn('Load &amp; resume', html)
                self.assertIn(f'{label} · {tested-n} differ · {total-tested} untested', html)
                self.assertIn('0 of 40 Clone Campaigns checks verified', html)

    def test_unplayed_missions_do_not_count_as_failed_comparisons(self):
        with TemporaryDirectory() as temp:
            root = Path(temp)
            out = refresh(root).parent
            archive = root/'windows-reference'/'tutorial'
            (archive/'progress').mkdir(parents=True)
            (archive/'report.md').write_text('First tutorial verified')
            item = dict(check='campaign', partial=True, series='Paired missions', passed=1, total=57,
                        detail='First tutorial completed.', evidence='windows-reference/tutorial/report.md',
                        recorded_at='2026-12-04T01:00+01:00')
            for tested, status in [(1, 'Unverified'), (2, 'Differs')]:
                (archive/'progress'/'result.json').write_text(json.dumps(dict(item, tested=tested)))
                row = next(r for r in collect(root, out) if r['id']=='campaign')
                self.assertEqual(row['status'], status)
                self.assertIn(f'{57-tested} untested', refresh(root).read_text())

    @unittest.skipUnless(os.name == 'posix', 'uses POSIX process groups')
    def test_timeout_stops_children_that_hold_the_log_open(self):
        with TemporaryDirectory() as temp:
            path = Path(temp)
            child = "import time; time.sleep(2); print('LATE CHILD OUTPUT', flush=True)"
            parent = ("import subprocess, sys, time; "
                      "subprocess.Popen([sys.executable, '-c', sys.argv[1]]); "
                      "print('child started', flush=True); time.sleep(10)")
            with self.assertRaises(subprocess.TimeoutExpired):
                record_run('sample', [sys.executable, '-c', parent, child], inputs=path, timeout=1)
            log = (path/'sample-failed.log').read_text()
            self.assertIn('child started', log)
            self.assertNotIn('LATE CHILD OUTPUT', log)
            self.assertIn('GG_EXIT 124', log)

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
