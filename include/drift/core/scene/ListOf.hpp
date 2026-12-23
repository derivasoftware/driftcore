#ifndef DRIFTCORE_SCENE_LISTOF_HPP
#define DRIFTCORE_SCENE_LISTOF_HPP

namespace drift {
namespace core {
namespace scene {

/// What a list of the reader's page holds, whatever the tool calls it (REQ-01826-1); a contract is an artefact with its
/// outcomes, which the boxes realise; the conversation is the live page's, which adds it last when no panel places it.
enum class ListOf { Contents, Ports, Relations, Artefacts, Contracts, Proofs, Rules, Diagrams, Tours, Findings, Coverage, Conversation };

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_LISTOF_HPP
