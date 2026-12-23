"""How a test of the live session names the verification it proves: argos reads the decorator from the text. It is not
pytest's mark because these tests run with the standard library alone."""

from __future__ import annotations


def verifies(*ids: str):
    """The verifications the decorated test proves; the test is returned as it is."""
    return lambda test: test
