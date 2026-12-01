// ======================================================================
// \title fprime-baremetal/Os/Baremetal/selection/DirectorySelection.hpp
// \brief selects the baremetal implementation of Os::Directory; placed at config/DirectorySelection.hpp when chosen
// ======================================================================
#ifndef CONFIG_DIRECTORYSELECTION_HPP
#define CONFIG_DIRECTORYSELECTION_HPP

#include <fprime-baremetal/Os/Baremetal/Directory.hpp>

namespace Os {
namespace Selected {
using Directory = Baremetal::Directory::BaremetalDirectory;
}  // namespace Selected
}  // namespace Os

#endif  // CONFIG_DIRECTORYSELECTION_HPP
