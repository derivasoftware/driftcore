#include "drift/core/delta/Lives.hpp"

namespace drift {
namespace core {
namespace delta {

std::vector<std::pair<std::uint32_t, std::uint32_t>> Lives::spans(std::uint32_t box) const {
  std::vector<std::pair<std::uint32_t, std::uint32_t>> out;
  for (std::uint32_t i = box == 0 ? 0 : spanEnd_.at(box - 1); i < spanEnd_.at(box); ++i)
    out.emplace_back(spanFrom_[i], spanTo_[i]);
  return out;
}

bool Lives::aliveAt(std::uint32_t box, std::uint32_t step) const {
  for (std::uint32_t i = box == 0 ? 0 : spanEnd_.at(box - 1); i < spanEnd_.at(box); ++i)
    if (spanFrom_[i] <= step && step < spanTo_[i]) return true;
  return false;
}

std::vector<std::pair<std::uint32_t, Happened>> Lives::touched(std::uint32_t step) const {
  std::vector<std::pair<std::uint32_t, Happened>> out;
  for (std::uint32_t i = step == 0 ? 0 : touchEnd_.at(step - 1); i < touchEnd_.at(step); ++i)
    out.emplace_back(touchBox_[i], touchHow_[i]);
  return out;
}

void Lives::write(drift::core::emit::ISink& out_sink) const {
  out_sink.beginRecord();  // fields in byte order, as a sink checks them
  out_sink.field("boxes").beginList();
  for (std::uint32_t box = 0; box < boxes(); ++box) {
    out_sink.beginRecord();
    out_sink.field("key").value(key_[box]);
    out_sink.field("kind").value(kind_[box]);
    out_sink.field("life").beginList();
    for (const auto& span : spans(box)) out_sink.beginList().integer(span.first).integer(span.second).endList();
    out_sink.endList();
    out_sink.field("parent").integer(parent_[box] == none() ? -1 : static_cast<std::int64_t>(parent_[box]));
    if (const auto renamed = was(box); !renamed.empty()) {  // only a renamed box says what it was: [step, key before]
      out_sink.field("was").beginList();
      for (const auto& rename : renamed) out_sink.beginList().integer(rename.first).value(rename.second).endList();
      out_sink.endList();
    }
    out_sink.field("weight").integer(weight_[box]);
    out_sink.endRecord();
  }
  out_sink.endList();
  out_sink.field("steps").beginList();
  for (const std::string& revision : revision_) out_sink.value(revision);
  out_sink.endList();
  out_sink.field("touched").beginList();
  for (std::uint32_t step = 0; step < steps(); ++step) {
    out_sink.beginList();
    for (const auto& touch : touched(step))
      out_sink.beginList().integer(touch.first).value(nameOf(touch.second)).endList();
    out_sink.endList();
  }
  out_sink.endList();
  out_sink.endRecord();
}

std::vector<std::pair<std::uint32_t, std::string_view>> Lives::was(std::uint32_t box) const {
  std::vector<std::pair<std::uint32_t, std::string_view>> out;
  for (std::uint32_t at = box == 0 ? 0 : wasEnd_.at(box - 1); at < wasEnd_.at(box); ++at) out.emplace_back(wasStep_[at], wasKey_[at]);
  return out;
}

int Lives::strength(Happened happened) noexcept {
  switch (happened) {
    case Happened::Removed: return 5;
    case Happened::Added: return 4;
    case Happened::Matched: return 3;
    case Happened::Changed: return 2;
    case Happened::Moved: return 1;
  }
  return 0;
}

std::string_view Lives::nameOf(Happened happened) noexcept {
  switch (happened) {
    case Happened::Added: return "added";
    case Happened::Changed: return "changed";
    case Happened::Moved: return "moved";
    case Happened::Removed: return "removed";
    case Happened::Matched: return "matched";
  }
  return "";
}

}  // namespace delta
}  // namespace core
}  // namespace drift
