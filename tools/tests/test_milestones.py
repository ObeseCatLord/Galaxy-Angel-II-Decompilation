import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from progress import gameplay_schedule


class Milestones(unittest.TestCase):
    def test_boundaries(self):
        done = []
        for pct, count in [(50, 3690), (75, 5535), (100, 7380)]:
            for n in (count - 1, count):
                schedule = gameplay_schedule(n, 7380, done)
                self.assertEqual([m['percent'] for m in schedule if m['status'] == 'due'],
                                 [pct] if n == count else [])
                self.assertEqual(schedule[len(done)]['remaining'], count - n)
            done.append(pct)
        self.assertTrue(all(m['status'] == 'completed' for m in gameplay_schedule(7380, 7380, done)))

    def test_rounding_and_backlog(self):
        self.assertEqual(gameplay_schedule(10000, 20001, [])[0]['status'], 'scheduled')
        self.assertEqual([m['status'] for m in gameplay_schedule(7380, 7380, [])],
                         ['due', 'scheduled', 'scheduled'])

    def test_invalid_history(self):
        for completed in ([75], [50, 100], [50, 50], [50, 75, 100, 100]):
            with self.assertRaises(ValueError):
                gameplay_schedule(7380, 7380, completed)
        with self.assertRaises(ValueError):
            gameplay_schedule(3689, 7380, [50])


if __name__ == '__main__':
    unittest.main()
