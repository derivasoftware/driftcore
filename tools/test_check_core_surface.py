"""check_core_surface's comparison, on designs written for the test (DS-656): no ds is run."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from check_core_surface import differences  # noqa: E402

CORE = {
    "driftcore@drift@core::parse::Parser": {"kind": "class"},
    "driftcore@drift@core::parse::Parser::parseFile(path)": {"kind": "method", "fields": {"params": "path: std::string", "returns": "ParsedFile"}},
}


def declared(**over):
    base = {
        "driftcore@drift@core::parse::Parser": {"kind": "class", "location": {"file": "design/hld.ds", "line": 3}},
        "driftcore@drift@core::parse::Parser::parseFile(path)": {"kind": "method", "fields": {"params": "path: std::string", "returns": "ParsedFile"}},
        "driftcause@dc::Api": {"kind": "class"},  # the consumer's own: never compared
    }
    base.update(over)
    return base


class TestCheckCoreSurface(unittest.TestCase):
    def test_a_surface_driftcore_declares_as_written_differs_in_nothing(self):
        self.assertEqual(differences(declared(), CORE), [])

    def test_an_entity_driftcore_does_not_declare_is_told_with_where_it_is_declared(self):
        found = differences(declared(**{"driftcore@drift@core::parse::Lexer": {"kind": "class", "location": {"file": "design/hld.ds", "line": 9}}}), CORE)
        self.assertEqual(found, ["design/hld.ds:9  driftcore@drift@core::parse::Lexer is declared here and not in driftcore's design"])

    def test_another_kind_or_another_signature_is_told(self):
        kind = differences(declared(**{"driftcore@drift@core::parse::Parser": {"kind": "dataclass"}}), CORE)
        self.assertEqual(len(kind), 1)
        self.assertIn("is a dataclass here and a class in driftcore's design", kind[0])
        sig = differences(declared(**{"driftcore@drift@core::parse::Parser::parseFile(path)": {"kind": "method", "fields": {"params": "path: std::string", "returns": "void"}}}), CORE)
        self.assertEqual(len(sig), 1)
        self.assertIn("returns is 'void' here and 'ParsedFile'", sig[0])

    def test_a_failure_driftcore_reaches_from_the_operation_may_be_written_on_it(self):
        method = "driftcore@drift@core::parse::Parser::parseFile(path)"
        mine = declared(**{method: {"kind": "method", "fields": {"params": "path: std::string", "returns": "ParsedFile", "fails": "unreadable"}}})
        self.assertEqual(differences(mine, CORE, lambda ident: {"unreadable"} if ident == method else set()), [])
        self.assertEqual(len(differences(mine, CORE)), 1)  # one it does not reach is told


if __name__ == "__main__":
    unittest.main()
