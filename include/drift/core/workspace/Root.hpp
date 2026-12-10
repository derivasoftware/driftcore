#ifndef DRIFTCORE_WORKSPACE_ROOT_HPP
#define DRIFTCORE_WORKSPACE_ROOT_HPP

#include <string>
#include <utility>
#include <vector>

#include "drift/core/workspace/File.hpp"

namespace drift {
namespace core {
namespace workspace {

/// One workspace a tool reads (DS-1006): the name its things are written under from outside (`name:`) and the folder
/// its files are in; or, handed (DS-1038), no folder and the files the caller gives it, a version read from git or a
/// save, read from memory and never from the disk.
struct Root {
  std::string name;
  std::string folder;        ///< "" for a handed root
  std::vector<File> files;   ///< a handed root's files; none for a folder
  bool handed = false;       ///< its files are the ones given, with no folder behind them

  /// A root of the files given, with no folder.
  static Root of(std::string name, std::vector<File> files) { return Root{std::move(name), "", std::move(files), true}; }
};

}  // namespace workspace
}  // namespace core
}  // namespace drift

#endif  // DRIFTCORE_WORKSPACE_ROOT_HPP
