"""memory_coverage's reading of what llvm-cov shows (DS-1136), on lines written for the test from a real run: no
compiler and no llvm-cov is run. A count shown with any suffix llvm-cov prints is read, and a wrapped negative ('18.4E',
a count llvm-cov derived below 0) is a side that ran, named, never a 0 that makes a branch one-way."""
import sys
import unittest
from collections import defaultdict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import memory_coverage  # noqa: E402
from memory_coverage import number, read_shown, taken  # noqa: E402

ARENA = str(memory_coverage.ROOT / "src/drift/core/memory/Arena.cpp")
# as test_integration_memory's run showed them on 2026-12-12 (clang 18, the memory-coverage job's flags)
SHOWN = f"""{ARENA}:
   21|      5|  if (pad > size - used || bytes > size - used - pad) {{
  |  Branch (21:7): [True: 18.4E, False: 124k]
   95|  55.3k|    const std::size_t standing = k < current_ ? chunks_[k].filled : k == current_ ? used_ : 0;
  |  Branch (95:34): [True: 12.4k, False: 54.8k]
  |  Branch (95:69): [True: 55.3k, False: 18.4E]
   96|  9.2E|    live = end <= standing;
"""


def read(shown: str):
    counts, branches, text, wrapped = defaultdict(float), defaultdict(lambda: [0.0, 0.0]), {}, set()
    read_shown(shown, defaultdict(list), counts, branches, text, wrapped)
    return counts, branches, wrapped


class TestNumber(unittest.TestCase):
    def test_every_suffix_llvm_cov_prints_is_read(self):
        self.assertEqual(number("12"), 12)
        self.assertEqual(number("55.3k"), 55300)
        self.assertEqual(number("1.5M"), 1.5e6)
        self.assertEqual(number("2G"), 2e9)
        self.assertEqual(number("3T"), 3e12)
        self.assertEqual(number("4P"), 4e15)
        self.assertAlmostEqual(number("18.4E") / 1e18, 18.4)

    def test_a_count_past_two_to_the_63_is_a_wrapped_negative_read_as_one_run(self):
        self.assertEqual(taken("18.4E"), (1.0, True))
        self.assertEqual(taken("9.2E"), (1.0, True))  # 2^63 as llvm-cov shows it
        self.assertEqual(taken("0"), (0.0, False))
        self.assertEqual(taken("124k"), (124000.0, False))


class TestReadShown(unittest.TestCase):
    def test_a_branch_side_shown_wrapped_is_taken_and_named(self):
        _, branches, wrapped = read(SHOWN)
        rel = "src/drift/core/memory/Arena.cpp"
        self.assertEqual(branches[(rel, 21, 7)], [1.0, 124000.0])  # before: the line was skipped, the side read 0
        self.assertEqual(branches[(rel, 95, 69)], [55300.0, 1.0])
        self.assertEqual(branches[(rel, 95, 34)], [12400.0, 54800.0])
        self.assertIn((rel, 21, 7, "true"), wrapped)
        self.assertIn((rel, 95, 69, "false"), wrapped)
        self.assertNotIn((rel, 95, 34, "true"), wrapped)

    def test_a_line_count_shown_wrapped_is_a_line_that_ran_and_is_named(self):
        counts, _, wrapped = read(SHOWN)
        rel = "src/drift/core/memory/Arena.cpp"
        self.assertEqual(counts[(rel, 96)], 1.0)
        self.assertEqual(counts[(rel, 95)], 55300.0)
        self.assertIn((rel, 96, 0, "line"), wrapped)

    def test_nothing_shown_wrapped_names_nothing(self):
        _, _, wrapped = read(f"{ARENA}:\n   95|      2|    x;\n  |  Branch (95:69): [True: 2, False: 0]\n")
        self.assertEqual(wrapped, set())


if __name__ == "__main__":
    unittest.main()
