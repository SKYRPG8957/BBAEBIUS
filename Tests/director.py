"""Read-only coordinator tests. No network and no model calls."""
import copy
import json
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "Scripts"))
import Claim
import Director


class Board(unittest.TestCase):
    def setUp(self):
        self.plan = json.loads((ROOT / "Docs/Director.json").read_text(encoding="utf-8"))
        self.board = {"round": Claim.ROUND, "version": 1, "claims": {}}

    def assign(self, seat, state):
        key = f"{list(Claim.JOBS).index(seat):024x}"
        self.board["claims"][seat] = {
            "ticket": key, "branch": Claim.branch_for(seat, key),
            "state": state, "base": "0"*64, "revision": "1"*64
        }

    def test_coverage(self):
        tasks = self.plan["tasks"]
        self.assertEqual(set(tasks), set(Claim.JOBS))
        for attr in ("module", "issue"):
            self.assertEqual(len(set(t[attr] for t in tasks.values())), len(tasks))
        for task in tasks.values():
            self.assertTrue(set(task["depends"]) <= tasks.keys())
            self.assertTrue(all(task[k].strip() for k in ("goal", "accept", "check", "title")))

    def test_fallback(self):
        self.assertEqual(Director.route(None), "UNCHECKED")
        self.assertEqual(Director.route({"status":"SUCCESS", "response":"quota exhausted in an example"}), "NEON")
        for msg in ("quota_exceeded", "usage limit reached", "할당량이 소진됐습니다"):
            self.assertEqual(Director.route({"error": msg}), "GPT_QUOTA")
        for msg in ("429", "Not signed in", "timeout", "", "quota check"):
            self.assertEqual(Director.route(msg), "GPT_UNAVAILABLE")

    def test_review_first_and_read_only(self):
        self.assign("B1", "active")
        self.assign("C2", "review")
        before = copy.deepcopy(self.board)
        out = Director.report(self.board, self.plan, "GPT_QUOTA")
        self.assertLess(out.index("C2 review"), out.index("B1 active"))
        self.assertNotIn(self.board["claims"]["C2"]["ticket"], out)
        self.assertEqual(before, self.board)
        self.board["claims"]["C2"]["revision"] = "bad"
        with self.assertRaises(ValueError):
            Director.report(self.board, self.plan, "NEON")

    def test_full_board(self):
        for seat in Claim.JOBS:
            self.assign(seat, "active")
        self.assertIn("빈 자리 없음", Director.report(self.board, self.plan, "NEON"))
        for seat in Claim.JOBS:
            self.assign(seat, "done")
        self.assertIn("자동 전환 없음", Director.report(self.board, self.plan, "NEON"))
        self.board["round"] = "other"
        with self.assertRaises(ValueError):
            Director.report(self.board, self.plan, "NEON")


if __name__ == "__main__":
    unittest.main()
