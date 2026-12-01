// ======================================================================
// \title fprime-baremetal/Os/Baremetal/selection/FileSystemSelection.hpp
// \brief selects the baremetal implementation of Os::FileSystem; placed at config/FileSystemSelection.hpp when chosen
// ======================================================================
#ifndef CONFIG_FILESYSTEMSELECTION_HPP
#define CONFIG_FILESYSTEMSELECTION_HPP

#include <fprime-baremetal/Os/Baremetal/FileSystem.hpp>

namespace Os {
namespace Selected {
using FileSystem = Baremetal::FileSystem::BaremetalFileSystem;
}  // namespace Selected
}  // namespace Os

#endif  // CONFIG_FILESYSTEMSELECTION_HPP
