#include <gtest/gtest.h>

#include <random>
#include <regex>
#include <string>

#include "drift/core/render/MemberLine.hpp"

namespace {

using drift::core::render::MemberLine;

/// A member's line as its parts (DS-817).
class TestMemberLine : public ::testing::Test {
 protected:
  /// What the regular expressions that read the line before say of it, as one text.
  static std::string asRegex(const std::string& line) {
    static const std::regex head(R"(^\s*([+\-#~])?\s*((?:(?:abstract|static|const)\s+)*)(.*)$)");
    static const std::regex method(R"(^([^\s(]+)\s*\((.*)\)\s*(?:->\s*(.+))?$)");
    static const std::regex attribute(R"(^([^\s:]+)\s*:\s*([^=]+?)(?:\s*=\s*(.+))?$)");
    std::smatch m, p;
    if (!std::regex_match(line, m, head)) return "unread";
    std::string body = m[3].str();
    const auto from = body.find_first_not_of(' ');
    body = from == std::string::npos ? "" : body.substr(from, body.find_last_not_of(' ') - from + 1);
    const std::string start = "[" + m[1].str() + "][" + m[2].str() + "][" + body + "]";
    const auto third = [&p] { return p[3].matched ? "[" + p[3].str() + "]" : std::string("-"); };
    if (std::regex_match(body, p, method)) return start + "M[" + p[1].str() + "][" + p[2].str() + "]" + third();
    if (std::regex_match(body, p, attribute)) return start + "A[" + p[1].str() + "][" + p[2].str() + "]" + third();
    return start;
  }

  static std::string asRead(const std::string& line) {
    const MemberLine m = MemberLine::of(line);
    if (!m.read) return "unread";
    const std::string start = "[" + (m.visibility ? std::string(1, m.visibility) : std::string()) + "][" + m.modifiers + "][" + m.body + "]";
    if (m.form == MemberLine::Form::Method)
      return start + "M[" + m.name + "][" + m.parameters + "]" + (m.typed ? "[" + m.type + "]" : "-");
    if (m.form == MemberLine::Form::Attribute)
      return start + "A[" + m.name + "][" + m.type + "]" + (m.defaulted ? "[" + m.defaultValue + "]" : "-");
    return start;
  }
};

TEST_F(TestMemberLine, AMethodAnAttributeAndAnyOtherTextAreToldApart) {
  EXPECT_EQ(asRead("+ abstract run(model: Model) -> list<Finding>"),
            "[+][abstract ][run(model: Model) -> list<Finding>]M[run][model: Model][list<Finding>]");
  EXPECT_EQ(asRead("- items: list<T> = 0"), "[-][][items: list<T> = 0]A[items][list<T>][0]");
  EXPECT_EQ(asRead("Open"), "[][][Open]");
  EXPECT_EQ(asRead("a\nb"), "unread");
}

TEST_F(TestMemberLine, RandomLinesAreReadAsTheRegularExpressionsReadThem) {
  const char* const pieces[] = {"+", "-", "#", "~", " ", "  ", "\t", "\n", "\r", "\f", "abstract", "static", "const", "constx", "f", "g1",
                                "(", ")", "()", ":", "::", "=", "==", "->", "-", ">", ",", "a: int", "T<U>", "\xC3\xB1", " -> ", " = "};
  std::mt19937 rng(817);
  for (int i = 0; i < 200000; ++i) {
    std::string line;
    for (unsigned n = rng() % 12; n > 0; --n) line += pieces[rng() % (sizeof(pieces) / sizeof(pieces[0]))];
    ASSERT_EQ(asRead(line), asRegex(line)) << "line " << i << ": '" << line << "'";
  }
}

TEST_F(TestMemberLine, ALineOfAMillionCharactersIsRead) {
  const std::string name(1000000, 'x');
  EXPECT_EQ(MemberLine::of("+ run(" + name + ": int) -> T").parameters, name + ": int");
  EXPECT_EQ(MemberLine::of("- " + name + ": int").name, name);
  EXPECT_EQ(MemberLine::of(std::string(1000000, ' ') + "x").body, "x");
  EXPECT_EQ(MemberLine::of("f(" + std::string(1000000, ')') + "x").form, MemberLine::Form::Other);
}

}  // namespace
