"""wasm_syntax's choice of files and its command, on entries written for the test (DS-1069): no compiler is run."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from wasm_syntax import syntax_only  # noqa: E402


class TestSyntaxOnly(unittest.TestCase):
    def test_a_source_of_its_own_compiles_for_syntax_only_with_no_object(self):
        entry = {"directory": "/b", "file": "/s/src/drift/core/delta/Patch.cpp",
                 "command": "em++ -I/s/include -O3 -o obj/Patch.cpp.o -c /s/src/drift/core/delta/Patch.cpp"}
        self.assertEqual(syntax_only(entry), ["em++", "-I/s/include", "-O3", "/s/src/drift/core/delta/Patch.cpp", "-fsyntax-only"])

    def test_the_arguments_form_is_read_as_the_command_form(self):
        entry = {"directory": "/b", "file": "/s/src/a.cpp", "arguments": ["em++", "-c", "/s/src/a.cpp", "-o", "a.o"]}
        self.assertEqual(syntax_only(entry), ["em++", "/s/src/a.cpp", "-fsyntax-only"])

    def test_third_party_sources_and_c_files_are_not_compiled(self):
        for file in ("/b/_deps/tree_sitter-src/lib/src/lib.c", "/b/_deps/miniz-src/src/miniz.cpp", "/s/tests/unit/test_a.cpp"):
            self.assertIsNone(syntax_only({"directory": "/b", "file": file, "command": f"em++ -c {file}"}), file)


if __name__ == "__main__":
    unittest.main()
