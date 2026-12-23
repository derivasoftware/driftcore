// @verifies VER-00327-3
#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "sketch/Severities.hpp"
#include "FixtureLanguage.hpp"
#include "drift/core/finding/Catalogue.hpp"
#include "drift/core/finding/CodeId.hpp"

namespace {

using drift::core::finding::Location;
using fixture::Code;
using fixture::Severity;

// the message a catalogue's construction throws, or "" when it is made
std::string whyNotMade(std::vector<fixture::Row> rows) {
  try {
    fixture::Catalogue catalogue(std::move(rows), fixture::Language::severities());
  } catch (const std::invalid_argument& error) {
    return error.what();
  }
  return "";
}

/// A language's catalogue (the fixture language: three severities of its own, one of them note) holds its rows, with the column its own row adds, and its own severity table.
TEST(TestFindingsCatalogue, ALanguagesCatalogueHoldsItsRowsAndItsSeverities) {
  const fixture::Catalogue catalogue(fixture::Language::rows(), fixture::Language::severities());
  ASSERT_EQ(catalogue.rows().size(), 3U);
  EXPECT_EQ(catalogue.rows()[2].code, "N-HINT");
  EXPECT_EQ(catalogue.rows()[2].phase, fixture::Phase::checking);
  EXPECT_EQ(catalogue.severities().size(), 3U);
  const drift::core::finding::SeverityRow& note = catalogue.severityOf(Severity::note);
  EXPECT_EQ(note.name, "note");
  EXPECT_FALSE(note.fails);  // a note informs and fails nothing
  EXPECT_TRUE(catalogue.severityOf(Severity::error).fails);
}

/// rowOf reads a code's row by its place; codeOf finds a row by its printed code, or says there is none.
TEST(TestFindingsCatalogue, ARowIsFoundByItsCodeAndByItsPrintedCode) {
  const fixture::Catalogue catalogue(fixture::Language::rows(), fixture::Language::severities());
  EXPECT_EQ(catalogue.rowOf(Code::W_ODD).code, "W-ODD");
  EXPECT_EQ(catalogue.rowOf(Code::W_ODD).phase, fixture::Phase::checking);
  EXPECT_EQ(catalogue.rowOf(Code::E_BROKEN).severity, Severity::error);
  const fixture::Row* found = catalogue.codeOf("N-HINT");
  ASSERT_NE(found, nullptr);
  EXPECT_EQ(found->id, Code::N_HINT);
  EXPECT_EQ(found, &catalogue.rowOf(Code::N_HINT));
  EXPECT_EQ(catalogue.codeOf("W-UNKNOWN"), nullptr);
  EXPECT_EQ(catalogue.codeOf(""), nullptr);
}

/// A finding takes its printed code and its severity from its code's row; its subject is "" unless it is given one.
TEST(TestFindingsCatalogue, AFindingTakesItsCodeAndSeverityFromItsRow) {
  const fixture::Catalogue catalogue(fixture::Language::rows(), fixture::Language::severities());
  const drift::core::finding::Finding plain = catalogue.finding(Code::N_HINT, "say it better", Location{"a.fx", 3, 5, 3, 9});
  EXPECT_EQ(plain.code, "N-HINT");
  EXPECT_EQ(plain.severity, Severity::note);
  EXPECT_EQ(catalogue.severityOf(plain.severity).name, "note");
  EXPECT_EQ(plain.message, "say it better");
  EXPECT_EQ(plain.location.file, "a.fx");
  EXPECT_EQ(plain.location.line, 3);
  EXPECT_EQ(plain.location.column, 5);
  EXPECT_EQ(plain.location.endColumn, 9);
  EXPECT_EQ(plain.subject, "");

  const drift::core::finding::Finding about = catalogue.finding(Code::E_BROKEN, "it is broken", Location{"b.fx", 1, 1}, "p@m::C");
  EXPECT_EQ(about.code, "E-BROKEN");
  EXPECT_EQ(about.severity, Severity::error);
  EXPECT_EQ(about.subject, "p@m::C");
  EXPECT_EQ(about.location.endLine, 0);
}

/// A code the catalogue has no row for stops it being made, naming where the row is missing.
TEST(TestFindingsCatalogue, ACatalogueMissingARowIsNotMade) {
  std::vector<fixture::Row> rows = fixture::Language::rows();
  rows.erase(rows.begin() + 1);
  EXPECT_EQ(whyNotMade(rows), "the catalogue has no row for Code value 1 (after E-BROKEN)");
  rows = fixture::Language::rows();
  rows.pop_back();
  EXPECT_EQ(whyNotMade(rows), "the catalogue has no row for Code value 2 (after W-ODD)");
  rows = fixture::Language::rows();
  rows.push_back(rows[0]);
  EXPECT_EQ(whyNotMade(rows), "the catalogue has two rows for one Code: E-BROKEN and E-BROKEN");
}

/// A row out of Code's order stops the catalogue being made: a code's row is read by its place.
TEST(TestFindingsCatalogue, ACatalogueWithARowOutOfOrderIsNotMade) {
  std::vector<fixture::Row> rows = fixture::Language::rows();
  std::swap(rows[0], rows[1]);
  EXPECT_EQ(whyNotMade(rows), "the catalogue is out of the order of Code at W-ODD: it is row 0, its Code value is 1");
}

/// A row whose severity the language's table does not hold stops the catalogue being made.
TEST(TestFindingsCatalogue, ACatalogueNamingASeverityOutsideItsTableIsNotMade) {
  std::vector<fixture::Row> rows = fixture::Language::rows();
  rows[1].severity = drift::core::finding::SeverityId{3};
  EXPECT_EQ(whyNotMade(rows), "the catalogue's row W-ODD names severity 3, outside its table of 3 severities");
}

/// Two codes printed alike could not be told apart by codeOf: the catalogue is not made.
TEST(TestFindingsCatalogue, ACatalogueThatPrintsTwoCodesAlikeIsNotMade) {
  std::vector<fixture::Row> rows = fixture::Language::rows();
  rows[2].code = "W-ODD";
  EXPECT_EQ(whyNotMade(rows), "the catalogue prints two codes as W-ODD");
}

/// A language that takes another's severities (sketch's, handed as data) and says nothing more of a code than the
/// core's columns: its findings are as that language's.
TEST(TestFindingsCatalogue, ALanguageMayTakeTheCoresRowAndAnotherLanguagesSeverities) {
  std::vector<drift::core::finding::CodeRow<Code>> rows;
  for (const fixture::Row& row : fixture::Language::rows()) rows.push_back(row);
  const drift::core::finding::Catalogue<Code> catalogue(rows, sketch::severities());
  const drift::core::finding::Finding found = catalogue.finding(Code::N_HINT, "covered", Location{"c.fx", 2, 1});
  const drift::core::finding::SeverityRow& note = catalogue.severityOf(found.severity);
  EXPECT_EQ(note.name, "note");
  EXPECT_FALSE(note.fails);
  EXPECT_TRUE(note.keptApart);
  EXPECT_EQ(note.editor, "hint");
  EXPECT_TRUE(catalogue.severityOf(catalogue.rowOf(Code::E_BROKEN).severity).fails);
}

// A language whose codes are data (a domain read from a file declares them, DS-598): rows made at run time, each code
// its place, over the fixture language's severities.
using DataRow = drift::core::finding::CodeRow<drift::core::finding::CodeId>;
using DataCatalogue = drift::core::finding::Catalogue<drift::core::finding::CodeId>;

std::vector<DataRow> rowsRead(const std::vector<std::pair<std::size_t, std::string>>& read) {
  std::vector<DataRow> rows;
  for (const auto& [place, code] : read)
    rows.push_back({drift::core::finding::CodeId{place}, code, code[0] == 'E' ? Severity::error : Severity::warning, "read", ""});
  return rows;
}

std::string whyDataNotMade(const std::vector<std::pair<std::size_t, std::string>>& read) {
  try {
    DataCatalogue catalogue(rowsRead(read), fixture::Language::severities());
  } catch (const std::invalid_argument& error) {
    return error.what();
  }
  return "";
}

/// A language with no Code enum hands rows it read at run time: its codes are as many as its rows, each found by its
/// place and by its printed code, and its findings are made as an enum's are.
// @verifies VER-00900-1
TEST(TestFindingsCatalogue, ALanguageWhoseCodesAreDataHasACatalogueOfItsRows) {
  const DataCatalogue catalogue(rowsRead({{0, "W-REQ-NO-VER"}, {1, "E-ATTR-TYPE"}, {2, "W-FROZEN"}}), fixture::Language::severities());
  ASSERT_EQ(catalogue.rows().size(), 3U);
  EXPECT_EQ(catalogue.rowOf(drift::core::finding::CodeId{1}).code, "E-ATTR-TYPE");
  const DataRow* found = catalogue.codeOf("W-FROZEN");
  ASSERT_NE(found, nullptr);
  EXPECT_EQ(found->id, drift::core::finding::CodeId{2});
  const drift::core::finding::Finding made =
      catalogue.finding(drift::core::finding::CodeId{0}, "REQ-00002-1 is approved and nothing verifies it", Location{"errors.argos", 4}, "argos:REQ-00002-1");
  EXPECT_EQ(made.code, "W-REQ-NO-VER");
  EXPECT_EQ(catalogue.severityOf(made.severity).name, "warning");
  EXPECT_EQ(made.subject, "argos:REQ-00002-1");
}

/// A catalogue of codes that are data is checked as an enum's is: each row at its place, no printed code twice, no row
/// past its last.
// @verifies VER-00900-1
TEST(TestFindingsCatalogue, ACatalogueOfCodesThatAreDataRefusesWhatAnEnumsRefuses) {
  EXPECT_EQ(whyDataNotMade({{0, "W-A"}, {1, "W-B"}}), "");
  EXPECT_EQ(whyDataNotMade({{1, "W-B"}, {0, "W-A"}}), "the catalogue is out of the order of Code at W-B: it is row 0, its Code value is 1");
  EXPECT_EQ(whyDataNotMade({{0, "W-A"}, {1, "W-A"}}), "the catalogue prints two codes as W-A");
  EXPECT_EQ(whyDataNotMade({{0, "W-A"}, {2, "W-C"}}), "the catalogue's row W-C names a Code past its last row");
}

/// A code that is data can be handed past the rows (an enum's cannot): asking its row or a finding of it is refused,
/// naming its place, and nothing past the rows is read.
// @verifies VER-00900-1
TEST(TestFindingsCatalogue, ACodeThatIsDataPastTheRowsIsRefusedNotRead) {
  const DataCatalogue catalogue(rowsRead({{0, "W-A"}, {1, "E-B"}}), fixture::Language::severities());
  EXPECT_EQ(catalogue.rowOf(drift::core::finding::CodeId{1}).code, "E-B");
  try {
    catalogue.rowOf(drift::core::finding::CodeId{2});
    ADD_FAILURE() << "a code past the rows was read";
  } catch (const std::out_of_range& error) {
    EXPECT_EQ(std::string(error.what()), "the catalogue holds no code at place 2: it has 2 rows");
  }
  EXPECT_THROW(catalogue.finding(drift::core::finding::CodeId{7}, "m", Location{"a", 1}), std::out_of_range);
}

}  // namespace
