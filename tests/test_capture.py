import sys
import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"tools"))
from extract_codes import extract

class CaptureTests(unittest.TestCase):
    def setUp(self):
        self.log=(ROOT/"data/capture_log.txt").read_text()
        self.rows,self.frames=extract(self.log)

    def test_counts(self):
        self.assertEqual(len(self.rows),53)
        self.assertEqual(len(self.frames),62)
        self.assertEqual(sum(r["status"]=="READY_TO_TEST" for r in self.rows),49)

    def test_ambiguous_keys(self):
        self.assertEqual({r["button"] for r in self.rows if r["status"]=="RECAPTURE"},
                         {"1","4","INFO","HOME"})

    def test_known_values(self):
        m={r["button"]:r["candidates"] for r in self.rows}
        self.assertEqual(m["POWER"],["0xAB054F"])
        self.assertEqual(m["HOME"],["0xC303CF","0xEF010F"])
        self.assertEqual(m["FAST_FORWARD"],["0xC7038F"])

    def test_raw_corruption_rejected(self):
        # Change the first data space without changing its reported bit value.
        import re
        broken=re.sub(r"(\+\s*\d+,\s*-)(2000|1950)",r"\g<1>1000",self.log,count=1)
        self.assertNotEqual(broken,self.log)
        with self.assertRaises(ValueError): extract(broken)

if __name__=="__main__": unittest.main()
