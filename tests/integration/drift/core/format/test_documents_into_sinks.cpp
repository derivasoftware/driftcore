#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "drift/core/emit/NotImplemented.hpp"
#include "drift/core/emit/Sink.hpp"
#include "drift/core/emit/SinkFactory.hpp"
#include "drift/core/format/Description.hpp"
#include "drift/core/format/Format.hpp"
#include "drift/core/text/Text.hpp"

namespace {

/// A document a tool would describe: a card, its structure a record of its title, its presentation a paragraph, and a
/// note it has already written in text, handed over as it is.
class Card : public drift::core::format::ADescription {
 public:
  explicit Card(bool verbatimNote = false) : verbatimNote_(verbatimNote) {}
  std::string name() const override { return "card"; }

 private:
  void say(drift::core::emit::ISink& out_sink) const override {
    out_sink.beginRecord().field("title").value("a cart").endRecord();
    out_sink.paragraph("card: a cart");
    if (verbatimNote_) out_sink.verbatim("<pre>as written</pre>");
  }
  bool verbatimNote_;
};

/// A document with nothing but its presentation.
class Notice : public drift::core::format::ADescription {
 public:
  std::string name() const override { return "notice"; }

 private:
  void say(drift::core::emit::ISink& out_sink) const override { out_sink.paragraph("nothing to say"); }
};

/// driftcore's documents through the sinks of emit (REQ-00202-3, REQ-00204-1, REQ-00300-1, REQ-00311-1): a description
/// of format, the sinks the factory of emit makes by name, the text helpers they write with.
class TestDocumentsIntoSinks : public ::testing::Test {};

// @verifies VER-00344-1
TEST_F(TestDocumentsIntoSinks, EachTechnologyIsMadeByItsNameAndOneWithNoSinkFailsNamingWhatThereIs) {
  for (const auto& technology : drift::core::emit::SinkFactory::names()) EXPECT_NE(drift::core::emit::SinkFactory::of(technology, false), nullptr);
  try {
    drift::core::emit::SinkFactory::of("yaml", false);
    FAIL() << "a technology with no sink made one";
  } catch (const drift::core::emit::NotImplemented& e) {
    EXPECT_EQ(e.technology(), "yaml");
    for (const auto& technology : drift::core::emit::SinkFactory::names())  // what there is, named in what it says
      EXPECT_NE(std::string(e.what()).find(technology), std::string::npos) << e.what();
  }
}

// @verifies VER-00346-1
// @verifies VER-00352-1
TEST_F(TestDocumentsIntoSinks, OneDescriptionIsWrittenAsItsStructureInJsonAndAsItsPresentationInText) {
  const Card card;
  const auto json = drift::core::emit::SinkFactory::of("json", false);
  card.describe(*json);
  EXPECT_EQ(json->result(), R"({"title":"a cart"})");
  const auto text = drift::core::emit::SinkFactory::of("text", false);
  card.describe(*text);
  EXPECT_EQ(text->result(), "card: a cart\n");
}

// @verifies VER-00346-1
TEST_F(TestDocumentsIntoSinks, ADocumentASinkAcceptedNothingOfFailsNotImplementedNamingIt) {
  const auto json = drift::core::emit::SinkFactory::of("json", false);
  try {
    Notice().describe(*json);
    FAIL() << "a notice was written in JSON as an empty document";
  } catch (const drift::core::emit::NotImplemented& e) {
    EXPECT_EQ(e.document(), "notice");
    EXPECT_EQ(e.technology(), "json");
  }
}

// @verifies VER-00347-1
TEST_F(TestDocumentsIntoSinks, AVerbatimTextIsWrittenAsItIsInTextAndRefusedInJson) {
  const auto text = drift::core::emit::SinkFactory::of("text", false);
  Card(true).describe(*text);
  EXPECT_EQ(text->result(), "card: a cart\n<pre>as written</pre>");
  const auto json = drift::core::emit::SinkFactory::of("json", false);
  EXPECT_THROW(Card(true).describe(*json), drift::core::emit::NotImplemented);
}

// @verifies VER-00352-1
TEST_F(TestDocumentsIntoSinks, APackedTextIsBase64ThatComesBackWhole) {
  const std::string page = "<html>" + std::string(2000, 'x') + "é</html>";
  const std::string packed = drift::core::format::common::Packing::pack(page);
  EXPECT_LT(packed.size(), page.size());
  EXPECT_FALSE(drift::core::text::fromBase64(packed).empty());  // written in base64, which the text helpers read back
  EXPECT_EQ(drift::core::format::common::Packing::unpack(packed), page);
}

}  // namespace
