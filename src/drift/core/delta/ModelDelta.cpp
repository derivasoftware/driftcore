#include "drift/core/delta/ModelDelta.hpp"

namespace drift {
namespace core {
namespace delta {

bool ModelDelta::unchanged() const noexcept {
  return added.empty() && removed.empty() && changed.empty() && relationsAdded.empty() && relationsRemoved.empty() &&
         findingsAdded.empty() && findingsRemoved.empty();
}

void ModelDelta::keys(drift::core::emit::ISink& sink, const std::vector<std::string>& keys) {
  sink.beginList();
  for (const std::string& key : keys) sink.value(key);
  sink.endList();
}

void ModelDelta::relations(drift::core::emit::ISink& sink, const std::vector<RelationChange>& relations) {
  sink.beginList();
  for (const RelationChange& r : relations) {
    sink.beginRecord();
    sink.field("count").integer(r.count);
    sink.field("derived").boolean(r.derived);
    sink.field("from").value(r.from);
    sink.field("kind").value(r.kind);
    sink.field("qualifier").value(r.qualifier);
    sink.field("to").value(r.to);
    sink.endRecord();
  }
  sink.endList();
}

void ModelDelta::findings(drift::core::emit::ISink& sink, const std::vector<FindingChange>& findings) {
  sink.beginList();
  for (const FindingChange& f : findings) {
    sink.beginRecord();
    sink.field("bound");
    keys(sink, f.bound);
    sink.field("code").value(f.code);
    sink.field("count").integer(f.count);
    sink.field("message").value(f.message);
    sink.field("severity").value(f.severity);
    sink.field("subject").value(f.subject);
    sink.endRecord();
  }
  sink.endList();
}

void ModelDelta::emit(drift::core::emit::ISink& sink) const {
  sink.beginRecord();
  sink.field("entities").beginRecord();
  sink.field("added");
  keys(sink, added);
  sink.field("changed").beginList();
  for (const EntityChange& c : changed) {
    sink.beginRecord();
    sink.field("fields");
    keys(sink, c.fields);
    sink.field("key").value(c.key);
    sink.field("kind").value(c.kind);
    sink.endRecord();
  }
  sink.endList();
  sink.field("moved");
  keys(sink, moved);
  sink.field("removed");
  keys(sink, removed);
  sink.endRecord();
  sink.field("findings").beginRecord();
  sink.field("added");
  findings(sink, findingsAdded);
  sink.field("removed");
  findings(sink, findingsRemoved);
  sink.endRecord();
  sink.field("relations").beginRecord();
  sink.field("added");
  relations(sink, relationsAdded);
  sink.field("removed");
  relations(sink, relationsRemoved);
  sink.endRecord();
  sink.endRecord();
}

}  // namespace delta
}  // namespace core
}  // namespace drift
