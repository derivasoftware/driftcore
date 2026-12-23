"""The decorator a live session's test cites its verification with: it changes nothing of the test it decorates."""

from __future__ import annotations

import os
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "..", "support", "python"))

from citations import verifies  # noqa: E402

__covers__ = (verifies,)


def _case(cite):
    """One test that passes, one that fails and one skipped, each decorated with ``cite``."""

    class Case(unittest.TestCase):
        @cite
        def test_passes(self):
            """what it says of itself"""

        @cite
        def test_fails(self):
            self.fail("as it should")

        @cite
        @unittest.skip("not now")
        def test_skipped(self):
            self.fail("never run")

    return Case


def _run(case):
    result = unittest.TestResult()
    tests = unittest.defaultTestLoader.loadTestsFromTestCase(case)
    said = [(t._testMethodName, t.shortDescription()) for t in tests]
    tests.run(result)
    return said, result.testsRun, [t._testMethodName for t, _ in result.failures], [w for _, w in result.skipped], result.errors


class TestCitations(unittest.TestCase):
    def test_the_decorated_test_is_the_same_object(self):
        def test():
            pass

        self.assertIs(verifies("VER-00001-1", "VER-00002-1")(test), test)

    def test_a_case_runs_alike_with_the_citations_and_without(self):
        plain = _run(_case(lambda test: test))
        self.assertEqual(_run(_case(verifies("VER-00001-1"))), plain)
        self.assertEqual(plain[1:], (3, ["test_fails"], ["not now"], []))


if __name__ == "__main__":
    unittest.main()
