import json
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
            inputs.mkdir()
            for result, state in [('PASS', 'Verified'), ('FAIL', 'Differs')]:
                (inputs/'gameplay-suite.log').write_text(f'{result}: computer workers shelter during a local raid\n')
                refresh(research)
                self.assertEqual(state, next(r for r in collect(research, out) if r['id']=='raid')['status'])
            refresh(research)
            self.assertEqual(3, len(json.loads((out/'history.json').read_text())))
            self.assertNotIn('{{', page.read_text())
            self.assertEqual(10, page.read_text().count('<details id='))


if __name__ == '__main__':
    unittest.main()
