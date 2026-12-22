import gzip
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from compare_object_samples import compare

HEADER = 'sample seed=3 reads_per_ms=32 seconds=1\n'
ACTOR = ('object frame=30 id=2 owner=1 unit=4 x=0x1p+1 y=0x1p+1 hp=0x1p+1 shield=0x0p+0 '
         'cargo=0x0p+0 supply=0x0p+0 gather=0 attack=0 refs=0\n')
END = 'frame=30 reads=100 population=1 food=0 carbon=0 ore=0 nova=0 result=-1\n'


class ComparisonTest(unittest.TestCase):
    def setUp(self):
        tmp = TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.left = Path(tmp.name)/'left'
        self.right = Path(tmp.name)/'right.gz'
        self.left.write_text(HEADER + ACTOR + END)

    def check_right(self, text):
        with gzip.open(self.right, 'wt') as stream:
            stream.write(text)
        return compare(self.left, self.right)

    def test_local_clock_rounds_up_and_rejects_mixed_clocks(self):
        local = HEADER.rstrip() + ' step_ms=75\n' + (ACTOR + END).replace('frame=30', 'frame=14')
        with self.assertRaisesRegex(ValueError, 'simulation step'):
            self.check_right(local)
        self.left.write_text(local)
        self.assertEqual(self.check_right(local), (None, 1, 1))
        with self.assertRaisesRegex(ValueError, 'Unsupported'):
            self.check_right(local.replace('step_ms=75', 'step_ms=0'))

    def test_recorded_intervals_must_match_in_order(self):
        local = HEADER.rstrip() + ' host_steps=51,50,100\n' + (ACTOR + END).replace('frame=30', 'frame=3')
        self.left.write_text(local)
        self.assertEqual(self.check_right(local), (None, 1, 1))
        for bad in ('50,51,100', '51,49,100', '51,50,101', '51,50,', '51,50,100 step_ms=75'):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                self.check_right(local.replace('51,50,100', bad))

    def test_clock_phase_changes_budget_timing_only(self):
        def sample(phase):
            return HEADER.rstrip() + f' clock_phase={phase}\n' + ACTOR + END
        self.assertEqual(self.check_right(sample(31)), (None, 1, 1))
        for phase in ('-1', '32', '1.5', '0 clock_phase=1'):
            with self.subTest(phase=phase), self.assertRaises(ValueError):
                self.check_right(sample(phase))

    def test_only_object_state_counts(self):
        text = HEADER.replace('=32', '=64') + 'gather frame=1 event=queued\n' + ACTOR + END.replace('=100', '=150')
        self.assertEqual(self.check_right(text), (None, 1, 1))

    def test_farm_transitions_are_optional(self):
        transitions = ('farm frame=1 worker=2 target=9 phase=4\n'
                       'farm frame=2 worker=2 target=0 phase=-1\n')
        self.assertEqual(self.check_right(HEADER.rstrip()+' farm_trace=1\n'+transitions+ACTOR+END), (None, 1, 1))

    def test_explicit_session_seed_and_legacy_default(self):
        def sample(seed):
            return HEADER.rstrip() + f' session_seed={seed}\n' + ACTOR + END
        self.assertEqual(self.check_right(sample(3)), (None, 1, 1))
        with self.assertRaisesRegex(ValueError, 'session seed'):
            self.check_right(sample(0))
        self.left.write_text(sample(0))
        self.assertEqual(self.check_right(sample(0)), (None, 1, 1))

    def test_reject_truncated_or_unknown_result_on_final_frame(self):
        for result in ('-', '-2', '9'):
            with self.subTest(result=result), self.assertRaisesRegex(ValueError, 'match result'):
                self.check_right(HEADER + ACTOR + END.replace('result=-1', 'result=' + result))

    def test_changed_target_and_missing_actor(self):
        changed = ACTOR.replace('gather=0', 'gather=8')
        self.assertEqual(self.check_right(HEADER+changed+END)[0], 'Frame 30, object 2, gather=0 vs 8')
        self.assertIn('only in left', self.check_right(HEADER+ACTOR.replace('id=2','id=4')+END)[0])

    def test_reject_incomplete_or_incompatible_inputs(self):
        for text in (HEADER+END, HEADER+ACTOR, HEADER+ACTOR*2+END, HEADER+ACTOR.replace('id=2','id=0')+END, HEADER+ACTOR+END+END,
                     HEADER+ACTOR.replace(' refs=0','')+END, HEADER.replace('seed=3','seed=4')+ACTOR+END,
                     HEADER+ACTOR.replace('frame=30','frame=29')+END):
            with self.subTest(text=text), self.assertRaises(ValueError):
                self.check_right(text)


if __name__ == '__main__':
    unittest.main()
