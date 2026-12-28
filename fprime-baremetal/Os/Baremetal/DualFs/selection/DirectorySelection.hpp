// ======================================================================
// \title fprime-baremetal/Os/Baremetal/DualFs/selection/DirectorySelection.hpp
// \brief selects the MicroFs + littlefs Os::Directory; placed at config/DirectorySelection.hpp when chosen
// ======================================================================
#ifndef CONFIG_DIRECTORYSELECTION_HPP
#define CONFIG_DIRECTORYSELECTION_HPP

#include <fprime-baremetal/Os/Baremetal/DualFs/Directory.hpp>

namespace Os {
namespace Selected {
using Directory = Baremetal::DualFs::Directory;
}  // namespace Selected
}  // namespace Os

#endif  // CONFIG_DIRECTORYSELECTION_HPP
