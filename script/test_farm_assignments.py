import unittest

from farm_assignments import analyze_trace, summarize


def trace(*changes, end=30, result=-1):
    yield 'sample seed=1 reads_per_ms=32 seconds=1\n'
    for frame, worker, target in changes:
        yield f'farm frame={frame} worker={worker} target={target} phase={4 if target else -1}\n'
    yield f'frame={end} reads=10 population=2 food=0 carbon=0 ore=0 nova=0 result={result}\n'


class FarmTests(unittest.TestCase):
    def test_host_intervals_weight_farm_activity(self):
        rows = list(trace((1, 1, 7), (3, 1, 0), end=3))
        rows[0] = 'sample seed=1 reads_per_ms=32 seconds=1 host_steps=51,100,50\n'
        rows[1] = rows[1].replace('phase=4', 'phase=7 depot=0')
        checkpoints, activity = [], []
        analyze_trace(iter(rows), checkpoints=checkpoints, activity=activity)
        self.assertEqual(checkpoints, [(3, .226, .226)])
        self.assertEqual(activity, [(3, .226, 0)])
        with self.assertRaises(ValueError):
            analyze_trace(iter(rows[:-1] + [rows[-1].replace('frame=3', 'frame=2')]))

    def test_recorded_minutes_keep_their_original_boundaries(self):
        # The first report overshoots by 2 ms. The second lands on the minute.
        steps = ['100'] * 399 + ['51', '51'] + ['100'] * 399 + ['99', '50']
        header, claim, end = trace((401, 1, 7), end=802)
        rows = [header.replace('seconds=1', 'seconds=121 host_steps=' + ','.join(steps)),
                claim, end.replace('802', '401'), end.replace('802', '801'), end]
        coverage = []
        analyze_trace(iter(rows), checkpoints=coverage)
        self.assertEqual(coverage, [(401, .076, .076), (801, 59.998, 59.998), (802, .075, .075)])
        with self.assertRaises(ValueError):
            analyze_trace(iter(rows[:3] + rows[4:]))

    def test_sites_follow_live_claims_across_checkpoints(self):
        rows = list(trace((1, 1, 7), (1801, 1, 0), (1801, 2, 8), end=1830))
        rows[0] = 'sample seed=1 reads_per_ms=32 seconds=61 farm_trace=1\n'
        obj = ('object frame=1800 id=7 owner=2 unit=50 x=0x1.6p+2 y=0x1.ap+2 '
               'hp=1 shield=0 cargo=0 supply=1 gather=0 attack=0 refs=1\n')
        worker = obj.replace('id=7', 'id=1').replace('unit=50', 'unit=83')
        rows[2:2] = [worker, obj, rows[-1].replace('1830', '1800')]
        rows.insert(-1, worker.replace('1800', '1830').replace('id=1', 'id=2'))
        rows.insert(-1, obj.replace('1800', '1830').replace('id=7', 'id=8').replace('0x1.6', '0x1.8'))
        sites = []
        self.assertEqual(analyze_trace(iter(rows), sites=sites), ((2, 0, 0), True))
        self.assertEqual(sites, [(1800, [(2, 5.5, 6.5, 7, 1)]),
                                 (1830, [(2, 6.0, 6.5, 8, 2)])])
        with self.assertRaisesRegex(ValueError, 'worker'):
            analyze_trace(iter(rows[:-3] + rows[-2:]), sites=[])
        for bad in (obj, '', rows[-2].replace('unit=50', 'unit=70'),
                    rows[-2].replace('id=8', 'id=7'), rows[-2].replace('0x1.8p+2', 'nan')):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                analyze_trace(iter(rows[:-2] + ([bad] if bad else []) + rows[-1:]), sites=[])

    def test_sites_require_objects_and_confirmed_tracing(self):
        rows = list(trace())
        with self.assertRaises(ValueError):
            analyze_trace(iter(rows), sites=[])
        rows.insert(1, 'object frame=30 id=1 owner=2 unit=109 x=0 y=0 hp=1 shield=0 '
                       'cargo=0 supply=0 gather=0 attack=0 refs=0\n')
        with self.assertRaises(ValueError):
            analyze_trace(iter(rows), sites=[])
        rows[0] = rows[0].rstrip() + ' farm_trace=1\n'
        sites = []
        analyze_trace(iter(rows), sites=sites)
        self.assertEqual(sites, [(30, [])])
        with self.assertRaises(ValueError):
            analyze_trace(iter(rows[:1] + rows[1:2] + rows[1:]), sites=[])

    def test_local_clock_reports_every_800_updates(self):
        rows = list(trace((799, 1, 7), (800, 2, 7), end=814))
        rows[0] = 'sample seed=1 reads_per_ms=32 seconds=61 session_seed=0 step_ms=75\n'
        rows.insert(-1, rows[-1].replace('frame=814', 'frame=800'))
        self.assertEqual(summarize(iter(rows)), (2, 1, 15))
        rows.pop(-2)
        with self.assertRaisesRegex(ValueError, 'Invalid checkpoint'):
            summarize(iter(rows))

    def test_coverage_counts_unique_fields_and_partial_minutes(self):
        rows = list(trace((799, 1, 7), (800, 2, 7), (802, 1, 0), end=804, result=0))
        rows[0] = 'sample seed=1 reads_per_ms=32 seconds=61 step_ms=75\n'
        rows.insert(3, rows[-1].replace('frame=804', 'frame=800').replace('result=0', 'result=-1'))
        coverage = []
        self.assertEqual(summarize(iter(rows), checkpoints=coverage), (2, 1, 2))
        self.assertEqual(coverage, [(800, .225, .15), (804, .375, .3)])

    def test_coverage_handoff_at_start_of_minute(self):
        rows = list(trace((1800, 1, 7), (1801, 1, 0), (1801, 2, 7), end=1830))
        rows[0] = 'sample seed=1 reads_per_ms=32 seconds=61\n'
        rows.insert(2, rows[-1].replace('frame=1830', 'frame=1800'))
        coverage = []
        self.assertEqual(summarize(iter(rows), checkpoints=coverage), (2, 0, 0))
        self.assertEqual(coverage, [(1800, 1 / 30, 1 / 30), (1830, 1, 1)])

    def test_handoff_does_not_count_as_overlap(self):
        self.assertEqual(summarize(trace((1, 1, 7), (2, 2, 7), (2, 1, 0))), (2, 0, 0))

    def test_target_switches_and_early_end(self):
        events = [(1, 1, 7), (2, 2, 7), (5, 2, 8), (6, 2, 7)]
        self.assertEqual(summarize(trace(*events, end=6, result=0)), (4, 2, 4))

    def test_count_fields_with_conflicts_per_frame(self):
        events = [(30, i, 7 if i <= 3 else 8) for i in range(1, 6)]
        self.assertEqual(summarize(trace(*events)), (5, 2, 2))

    def test_invalid_transitions_and_truncation(self):
        for sample in (trace((3, 1, 0)), trace((1, 2, 7), (1, 2, 8)),
                       trace((2, 1, 7), (1, 2, 7)), trace(end=29), iter([])):
            with self.assertRaises(ValueError):
                summarize(sample)

    def test_checkpoint_requires_a_complete_result(self):
        for end, result in ((30, '-'), (30, -2), (2, 9)):
            with self.subTest(end=end, result=result), self.assertRaisesRegex(ValueError, 'match result'):
                summarize(trace((1, 1, 7), end=end, result=result))
        self.assertEqual(summarize(trace((1, 1, 7), end=2, result=2)), (1, 0, 0))

    def test_delivery_keeps_the_same_assignment(self):
        rows = list(trace((1, 2, 7), (2, 2, 7), (3, 2, 7), (4, 2, 0)))
        for i, depot in enumerate((0, 9, 0, 0), 1):
            rows[i] = rows[i].rstrip() + f' depot={depot}\n'
        self.assertEqual(summarize(iter(rows)), (1, 0, 0))
        rows[4] = rows[4].replace('depot=0', 'depot=9')
        with self.assertRaisesRegex(ValueError, 'Invalid farm depot'):
            summarize(iter(rows))

    def test_activity_excludes_depot_and_carries_across_checkpoints(self):
        rows = list(trace((799, 1, 7), (800, 1, 7), (802, 1, 7), (804, 1, 0), end=804, result=0))
        rows[0] = 'sample seed=1 reads_per_ms=32 seconds=61 step_ms=75\n'
        for i, depot in enumerate((0, 9, 0, 0), 1):
            rows[i] = rows[i].replace('phase=4', 'phase=7').rstrip() + f' depot={depot}\n'
        rows.insert(3, rows[-1].replace('frame=804', 'frame=800').replace('result=0', 'result=-1'))
        activity = []
        self.assertEqual(analyze_trace(iter(rows), activity=activity), ((1, 0, 0), True))
        self.assertEqual(activity, [(800, .075, .075), (804, .15, .075)])

    def test_activity_needs_depot_information(self):
        with self.assertRaisesRegex(ValueError, 'depot information'):
            analyze_trace(trace((1, 1, 7)), activity=[])

    def test_traced_zero_and_legacy_samples(self):
        rows = list(trace())
        self.assertEqual(analyze_trace(iter(rows)), ((0, 0, 0), False))
        self.assertEqual(analyze_trace(trace((10, 1, 7))), ((1, 0, 0), True))
        rows[0] = rows[0].rstrip() + ' farm_trace=1\n'
        coverage = []
        self.assertEqual(analyze_trace(iter(rows), checkpoints=coverage), ((0, 0, 0), True))
        self.assertEqual(coverage, [(30, 0, 0)])
        rows[0] = rows[0].replace('farm_trace=1', 'farm_trace=0')
        with self.assertRaisesRegex(ValueError, 'Invalid farm trace marker'):
            analyze_trace(iter(rows))

    def test_no_observed_claims(self):
        self.assertEqual(summarize(trace()), (0, 0, 0))
