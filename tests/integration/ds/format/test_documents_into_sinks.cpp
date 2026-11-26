#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "ds/emit/NotImplemented.hpp"
#include "ds/emit/Sink.hpp"
#include "ds/emit/SinkFactory.hpp"
#include "ds/format/Description.hpp"
#include "ds/format/Format.hpp"
#include "ds/text/Text.hpp"

namespace {

/// A document a tool would describe: a card, its structure a record of its title, its presentation a paragraph, and a
/// note it has already written in text, handed over as it is.
class Card : public ds::format::ADescription {
 public:
  explicit Card(bool verbatimNote = false) : verbatimNote_(verbatimNote) {}
  std::string name() const override { return "card"; }

 private:
  void say(ds::emit::ISink& out_sink) const override {
    out_sink.beginRecord().field("title").value("a cart").endRecord();
    out_sink.paragraph("card: a cart");
    if (verbatimNote_) out_sink.verbatim("<pre>as written</pre>");
  }
  bool verbatimNote_;
};

/// A document with nothing but its presentation.
class Notice : public ds::format::ADescription {
 public:
  std::string name() const override { return "notice"; }

 private:
  void say(ds::emit::ISink& out_sink) const override { out_sink.paragraph("nothing to say"); }
};

/// driftcore's documents through the sinks of emit (REQ-00202-3, REQ-00204-1, REQ-00300-1, REQ-00311-1): a description
/// of format, the sinks the factory of emit makes by name, the text helpers they write with.
class TestDocumentsIntoSinks : public ::testing::Test {};

TEST_F(TestDocumentsIntoSinks, EachTechnologyIsMadeByItsNameAndOneWithNoSinkFailsNamingWhatThereIs) {
  for (const auto& technology : ds::emit::SinkFactory::names()) EXPECT_NE(ds::emit::SinkFactory::of(technology, false), nullptr);
  try {
    ds::emit::SinkFactory::of("yaml", false);
    FAIL() << "a technology with no sink made one";
  } catch (const ds::emit::NotImplemented& e) {
    EXPECT_EQ(e.technology(), "yaml");
    for (const auto& technology : ds::emit::SinkFactory::names())  // what there is, named in what it says
      EXPECT_NE(std::string(e.what()).find(technology), std::string::npos) << e.what();
  }
}

TEST_F(TestDocumentsIntoSinks, OneDescriptionIsWrittenAsItsStructureInJsonAndAsItsPresentationInText) {
  const Card card;
  const auto json = ds::emit::SinkFactory::of("json", false);
  card.describe(*json);
  EXPECT_EQ(json->result(), R"({"title":"a cart"})");
  const auto text = ds::emit::SinkFactory::of("text", false);
  card.describe(*text);
  EXPECT_EQ(text->result(), "card: a cart\n");
}

TEST_F(TestDocumentsIntoSinks, ADocumentASinkAcceptedNothingOfFailsNotImplementedNamingIt) {
  const auto json = ds::emit::SinkFactory::of("json", false);
  try {
    Notice().describe(*json);
    FAIL() << "a notice was written in JSON as an empty document";
  } catch (const ds::emit::NotImplemented& e) {
    EXPECT_EQ(e.document(), "notice");
    EXPECT_EQ(e.technology(), "json");
  }
}

TEST_F(TestDocumentsIntoSinks, AVerbatimTextIsWrittenAsItIsInTextAndRefusedInJson) {
  const auto text = ds::emit::SinkFactory::of("text", false);
  Card(true).describe(*text);
  EXPECT_EQ(text->result(), "card: a cart\n<pre>as written</pre>");
  const auto json = ds::emit::SinkFactory::of("json", false);
  EXPECT_THROW(Card(true).describe(*json), ds::emit::NotImplemented);
}

TEST_F(TestDocumentsIntoSinks, APackedTextIsBase64ThatComesBackWhole) {
  const std::string page = "<html>" + std::string(2000, 'x') + "é</html>";
  const std::string packed = ds::format::common::Packing::pack(page);
  EXPECT_LT(packed.size(), page.size());
  EXPECT_FALSE(ds::text::fromBase64(packed).empty());  // written in base64, which the text helpers read back
  EXPECT_EQ(ds::format::common::Packing::unpack(packed), page);
}

}  // namespace
