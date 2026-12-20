#ifndef DRIFTCORE_SCENE_ROLE_HPP
#define DRIFTCORE_SCENE_ROLE_HPP

namespace drift {
namespace core {
namespace scene {

/// What an element is for, whatever its tool calls it: the selector role of the presentation layer (DS-1335). A
/// container holds boxes, a contract is what others fulfil, a type has an identity, a value is a closed set of values
/// or a record of them, a function is a free function and a member is a row of a box.
enum class Role { Container, Contract, Type, Value, Function, Member };

}  // namespace scene
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_SCENE_ROLE_HPP
