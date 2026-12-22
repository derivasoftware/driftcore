"""The live page's tabs (DS-1162): the shell written with a tool of the tests' own."""

from __future__ import annotations

import os
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "..", "support", "python"))

from notes_tool import Folder  # noqa: E402

from drift_core.live.live_page import shell  # noqa: E402


class TestLiveTabs(unittest.TestCase):
    def test_the_lists_are_tabs_of_their_own_and_the_palette_opens_from_the_shell(self):
        Folder()
        page = shell("notes", "/w")
        for pane in ("reqs:uc", "reqs:req", "reqs:ver", "reqs:cst", "reqs:dia", "tours", "conv", "rules", "find", "cov"):
            self.assertIn(f'data-pane="{pane}"', page, pane)
        self.assertNotIn('data-pane="hist"', page)  # what changed is delta's, each reload its uncommitted step
        self.assertIn('id="psel"', page)  # the tabs as one list where they do not fit
        self.assertIn("{ds:'palette'}", page)  # Ctrl+K in the shell opens the viewer's palette

    def test_a_rule_pressed_on_a_box_of_the_viewer_opens_its_card_in_the_rules_tab(self):
        page = shell("notes", "/w")  # what the viewer tells its page, and what the page does with it (DS-1375)
        self.assertIn("e.data.ds==='rule'", page)
        opens = page[page.index("function openRule(id)"):page.index("function activate(id)")]
        for step in ("ACTIVE=id", "FILTER='all'", "pane('rules',true)", "scrollIntoView"):
            self.assertIn(step, opens, step)
        viewer = open(os.path.join(os.path.dirname(__file__), "..", "..", "..", "..", "viewer", "scene.html"), encoding="utf-8").read()
        self.assertIn("parent.postMessage({ds:'rule',id},'*')", viewer)

    def test_the_rules_tab_tells_a_diagnostic_from_a_rule_and_never_says_it_holds(self):
        page = shell("notes", "/w")  # REQ-01789-1 (DS-1379)
        cards = page[page.index("function rules(){"):page.index("document.querySelector('.tabs').onclick")]
        self.assertIn("[...RULES.filter(r=>!dg(r)),...RULES.filter(dg)]", cards)
        state = cards[cards.index("dg(r)?`"):cards.index("✓ holds")]  # decided before a rule's holds is reached
        for said in ("' found'", "'not run'", "'none found'"):
            self.assertIn(said, state, said)


if __name__ == "__main__":
    unittest.main()

    def test_the_conversation_folds_opens_marks_seen_and_hides_the_seen_notes_at_once(self):
        """REQ-00102-1: the notes all at once, from the conversation's own pane."""
        page = shell("notes", "/w")
        pane = page[page.index('data-pane="conv"><'):]
        for control in ('id="nfold"', 'id="nopen"', 'id="nseen"', 'id="nhide"'):
            self.assertIn(control, pane[:pane.index('id="conv"')])
        for wired in ("$('nfold').onclick", "$('nopen').onclick", "$('nseen').onclick", "$('nhide').onclick", "fetch('/seen'"):
            self.assertIn(wired, page)
