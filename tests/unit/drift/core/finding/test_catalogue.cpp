#include <gtest/gtest.h>

#include <stdexcept>
#include <vector>

#include "drift/core/finding/Catalogue.hpp"
#include "driftspec/Severities.hpp"

namespace {

using drift::core::finding::Location;
using drift::core::finding::SeverityId;
using drift::core::finding::SeverityTable;

enum class Code { A, B, last_ = B };

using Row = drift::core::finding::CodeRow<Code>;
using Catalogue = drift::core::finding::Catalogue<Code>;

std::vector<Row> rows() {
  return {{Code::A, "E-A", SeverityId{0}, "a", "fix a"}, {Code::B, "W-B", SeverityId{1}, "b", "fix b"}};
}

/// rowOf is one slot by the code's place; codeOf searches the printed codes and answers nullptr for none.
TEST(TestCatalogue, RowOfAndCodeOfReadTheSameRows) {
  const Catalogue catalogue(rows(), driftspec::severities());
  EXPECT_EQ(&catalogue.rowOf(Code::B), &catalogue.rows()[1]);
  EXPECT_EQ(catalogue.codeOf("E-A"), &catalogue.rowOf(Code::A));
  EXPECT_EQ(catalogue.codeOf("E-C"), nullptr);
  EXPECT_EQ(&catalogue.severityOf(SeverityId{1}), &catalogue.severities().rows()[1]);
}

/// finding copies the row's printed code and severity id, and moves in what it is handed.
TEST(TestCatalogue, FindingIsMadeFromTheRowOfItsCode) {
  const Catalogue catalogue(rows(), driftspec::severities());
  const drift::core::finding::Finding a = catalogue.finding(Code::B, "m", Location{"f", 1, 2});
  EXPECT_EQ(a.code, "W-B");
  EXPECT_EQ(a.severity, SeverityId{1});
  EXPECT_EQ(a.subject, "");
  EXPECT_EQ(catalogue.finding(Code::A, "m", Location{}, "s").subject, "s");
}

/// The table is the catalogue's own copy: the one it was made from may go.
TEST(TestCatalogue, TheCatalogueKeepsItsOwnTable) {
  const Catalogue catalogue = [] {
    const SeverityTable table({{"error", true, false, "error"}, {"note", false, false, "hint"}});
    return Catalogue(rows(), table);
  }();
  EXPECT_EQ(catalogue.severityOf(SeverityId{1}).name, "note");
}

/// A row past Code::last_ and two rows of one code are refused before the order is looked at.
TEST(TestCatalogue, RowsThatAreNotOnePerCodeAreRefused) {
  std::vector<Row> more = rows();
  more.push_back({static_cast<Code>(2), "W-C", SeverityId{1}, "c", "fix c"});
  EXPECT_THROW(Catalogue(more, driftspec::severities()), std::invalid_argument);
  std::vector<Row> twice = rows();
  twice[1].id = Code::A;
  EXPECT_THROW(Catalogue(twice, driftspec::severities()), std::invalid_argument);
}

}  // namespace
