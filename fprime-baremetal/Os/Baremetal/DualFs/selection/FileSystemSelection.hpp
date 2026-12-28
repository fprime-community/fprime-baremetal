// ======================================================================
// \title fprime-baremetal/Os/Baremetal/DualFs/selection/FileSystemSelection.hpp
// \brief selects the MicroFs + littlefs Os::FileSystem; placed at config/FileSystemSelection.hpp when chosen
// ======================================================================
#ifndef CONFIG_FILESYSTEMSELECTION_HPP
#define CONFIG_FILESYSTEMSELECTION_HPP

#include <fprime-baremetal/Os/Baremetal/DualFs/FileSystem.hpp>

namespace Os {
namespace Selected {
using FileSystem = Baremetal::DualFs::FileSystem;
}  // namespace Selected
}  // namespace Os

#endif  // CONFIG_FILESYSTEMSELECTION_HPP
