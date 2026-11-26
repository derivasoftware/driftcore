#ifndef DRIFTCORE_TESTS_FINDING_FIXTURELANGUAGE_HPP
#define DRIFTCORE_TESTS_FINDING_FIXTURELANGUAGE_HPP

#include <string>
#include <vector>

#include "drift/core/finding/Catalogue.hpp"
#include "drift/core/finding/CodeRow.hpp"
#include "drift/core/finding/SeverityId.hpp"
#include "drift/core/finding/SeverityTable.hpp"

// A language of the tests, not DriftSpec: three severities of its own, one of them note (it informs and fails nothing),
// three codes, and a row that says one thing more of a code than the core's columns (the phase that reports it), as
// causa's does.
namespace fixture {

enum class Code { E_BROKEN, W_ODD, N_HINT, last_ = N_HINT };

enum class Phase { parsing, checking };

struct Severity {
  static constexpr drift::core::finding::SeverityId error{0};
  static constexpr drift::core::finding::SeverityId warning{1};
  static constexpr drift::core::finding::SeverityId note{2};
};

struct Row : drift::core::finding::CodeRow<Code> {
  Phase phase;
};

using Catalogue = drift::core::finding::Catalogue<Code, Row>;

struct Language {
  static drift::core::finding::SeverityTable severities() {
    return drift::core::finding::SeverityTable({
        {"error", true, false, "error"},
        {"warning", false, false, "warning"},
        {"note", false, false, "information"},
    });
  }

  static std::vector<Row> rows() {
    return {
        {{Code::E_BROKEN, "E-BROKEN", Severity::error, "Something is broken.", "Mend it."}, Phase::parsing},
        {{Code::W_ODD, "W-ODD", Severity::warning, "Something is odd.", "Look at it."}, Phase::checking},
        {{Code::N_HINT, "N-HINT", Severity::note, "Something could be said better.", "Say it so, or leave it."},
         Phase::checking},
    };
  }
};

}  // namespace fixture

#endif  // DRIFTCORE_TESTS_FINDING_FIXTURELANGUAGE_HPP
