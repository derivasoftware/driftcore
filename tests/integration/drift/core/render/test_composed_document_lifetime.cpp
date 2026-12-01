#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <type_traits>
#include <utility>

#include "sketch/Notation.hpp"
#include "sketch/Palette.hpp"
#include "drift/core/render/BoxesSvgComposer.hpp"
#include "drift/core/render/BoxesTextComposer.hpp"
#include "drift/core/render/ComposerFactory.hpp"
#include "drift/core/render/Figure.hpp"
#include "drift/core/render/IComposer.hpp"
#include "drift/core/render/Ir.hpp"
#include "drift/core/render/Layout.hpp"
#include "drift/core/render/SequenceComposer.hpp"
#include "drift/core/render/TableComposer.hpp"
#include "drift/core/theme/Theme.hpp"

namespace {

using drift::core::render::Figure;
using drift::core::render::IrDocument;

const drift::core::theme::Theme kTheme{sketch::palette()};

/// Whether a composer of type C composes a document of the value category D (a temporary when D is not a reference).
template <typename C, typename D, typename = void>
struct Composes : std::false_type {};
template <typename C, typename D>
struct Composes<C, D, std::void_t<decltype(std::declval<const C&>().compose(std::declval<D>(), 0))>> : std::true_type {};

// A temporary document is refused where it is written (DS-725): through the interface and through each composer,
// those that draw a document as it is and the box composers that keep their own copy.
static_assert(Composes<drift::core::render::IComposer, const IrDocument&>::value, "a held document is composed");
static_assert(!Composes<drift::core::render::IComposer, IrDocument>::value, "a temporary document is not composed");
static_assert(!Composes<drift::core::render::SequenceComposer, IrDocument>::value, "a temporary document is not composed");
static_assert(!Composes<drift::core::render::TableComposer, IrDocument>::value, "a temporary document is not composed");
static_assert(!Composes<drift::core::render::BoxesSvgComposer, IrDocument>::value, "a temporary document is not composed");
static_assert(!Composes<drift::core::render::BoxesTextComposer, IrDocument>::value, "a temporary document is not composed");

drift::core::render::IrNode lifeline(const std::string& id, const std::string& label) {
  drift::core::render::IrNode n;
  n.id = id;
  n.kind = "lifeline";
  n.label = label;
  n.classifier = "participant";
  return n;
}

drift::core::render::IrEdge message(const std::string& from, const std::string& to, const std::string& label, int order) {
  drift::core::render::IrEdge e;
  e.from = from;
  e.to = to;
  e.kind = "message";
  e.label = label;
  e.order = order;
  return e;
}

/// Two lifelines and two messages inside an alt frame with an else.
IrDocument twoLanes() {
  IrDocument doc;
  doc.title = "SEQ_Two";
  drift::core::render::IrNode frame;
  frame.id = "f0";
  frame.kind = "frame";
  frame.classifier = "alt";
  frame.label = "alt ready";
  frame.span = {0, 1};
  frame.dividers = {{1, "else"}};
  doc.nodes = {lifeline("a", "Caller"), lifeline("b", "Callee"), frame};
  doc.edges = {message("a", "b", "run()", 0), message("b", "b", "check()", 1)};
  return doc;
}

}  // namespace

/// A sequence composed through the factory, from a document its caller holds: every lane, message and frame the figure
/// reads points into that document, and reads its text while the figure lives.
TEST(TestComposedDocumentLifetime, ASequenceFigureReadsOnlyTheDocumentItsCallerHolds) {
  const drift::core::render::Metrics m = drift::core::render::Metrics::svg(kTheme.measures(drift::core::theme::Sink::svg));
  const IrDocument doc = twoLanes();
  const Figure figure = drift::core::render::ComposerFactory::of("sequence", "svg", m, sketch::notation())->compose(doc, 0);
  EXPECT_EQ(&figure.document(), &doc);
  ASSERT_TRUE(figure.sequence.has_value());
  const drift::core::render::SequenceLayout& s = *figure.sequence;
  ASSERT_EQ(s.lanes.size(), 2u);
  EXPECT_EQ(s.lanes[0].node, &doc.nodes[0]);
  EXPECT_EQ(s.lanes[1].node->label, "Callee");
  ASSERT_EQ(s.messages.size(), 2u);
  EXPECT_EQ(s.messages[0], &doc.edges[0]);
  EXPECT_EQ(s.messages[1]->label, "check()");
  ASSERT_EQ(s.frames.size(), 1u);
  EXPECT_EQ(s.frames[0].node, &doc.nodes[2]);
  EXPECT_EQ(s.frames[0].node->label, "alt ready");
  ASSERT_EQ(s.frames[0].dividers.size(), 1u);
  EXPECT_EQ(s.frames[0].dividers[0].label, "else");
}
