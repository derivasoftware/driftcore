"""The live page's tabs (DS-1162): the shell written with a tool of the tests' own."""

from __future__ import annotations

import os
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "..", "support", "python"))

from citations import verifies  # noqa: E402
import notes_tool  # noqa: E402
from notes_tool import Folder  # noqa: E402

from drift_core.live.live_page import shell  # noqa: E402


class TestLiveTabs(unittest.TestCase):
    @verifies("VER-01705-1", "VER-01826-1")
    def test_the_bar_is_the_viewers_and_the_shell_adds_the_conversation_alone(self):
        Folder()
        page = shell("notes", "/w")
        self.assertNotIn('data-pane="', page.replace('data-pane="${', "").replace('[data-pane="', ""))  # no tab is written in the shell (REQ-01826-1)
        self.assertIn("const CONV={name:'conv',title:'conversation'", page)
        self.assertIn("ps.some(p=>p.of==='conversation')?ps:[...ps,CONV]", page)  # last, when no panel places it
        self.assertIn('id="psel"', page)  # the tabs as one list where they do not fit
        self.assertIn("{ds:'palette'}", page)  # Ctrl+K in the shell opens the viewer's palette

    @verifies("VER-01826-1")
    def test_what_a_tool_says_of_itself_is_the_shells_and_one_that_says_nothing_is_live(self):
        folder = Folder()
        self.addCleanup(folder.close)
        self.assertIn("<title>live · notes</title>", shell("notes", "/w"))
        notes_tool.Notes.session = staticmethod(lambda: {"name": "Notes", "words": ["note"], "ids": "N-\\d+"})
        self.addCleanup(lambda: delattr(notes_tool.Notes, "session"))
        page = shell("notes", "/w")
        self.assertIn("<title>Notes · notes</title>", page)
        self.assertIn('const SAID={"words": ["note"], "ids": "N-\\\\d+"}', page)

    @verifies("VER-01778-1")
    def test_a_rule_pressed_on_a_box_of_the_viewer_opens_its_card_in_the_rules_tab(self):
        page = shell("notes", "/w")  # what the viewer tells its page, and what the page does with it (DS-1375)
        self.assertIn("e.data.ds==='rule'", page)
        opens = page[page.index("function openRule(id)"):page.index("function activate(id)")]
        for step in ("ACTIVE=id", "FILTER='all'", "pane(p.name,true)", "scrollIntoView"):
            self.assertIn(step, opens, step)
        viewer = open(os.path.join(os.path.dirname(__file__), "..", "..", "..", "..", "viewer", "scene.html"), encoding="utf-8").read()
        self.assertIn("parent.postMessage({ds:'rule',id},'*')", viewer)

    @verifies("VER-01789-1")
    def test_the_rules_tab_tells_a_diagnostic_from_a_rule_and_never_says_it_holds(self):
        page = shell("notes", "/w")  # REQ-01789-1 (DS-1379)
        cards = page[page.index("function rules(){"):page.index("document.querySelector('.tabs').onclick")]
        self.assertIn("[...ALL.filter(r=>!dg(r)),...ALL.filter(dg)]", cards)
        state = cards[cards.index("dg(r)?`"):cards.index("✓ holds")]  # decided before a rule's holds is reached
        for said in ("' found'", "'not run'", "'none found'"):
            self.assertIn(said, state, said)


if __name__ == "__main__":
    unittest.main()

    def test_the_conversation_folds_opens_marks_seen_and_hides_the_seen_notes_at_once(self):
        """The notes all at once, from the conversation's own pane."""
        page = shell("notes", "/w")
        pane = page[page.index('data-of="conversation"><'):]
        for control in ('id="nfold"', 'id="nopen"', 'id="nseen"', 'id="nhide"'):
            self.assertIn(control, pane[:pane.index('id="conv"')])
        for wired in ("$('nfold').onclick", "$('nopen').onclick", "$('nseen').onclick", "$('nhide').onclick", "fetch('/seen'"):
            self.assertIn(wired, page)
