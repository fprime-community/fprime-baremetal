// ======================================================================
// \title fprime-baremetal/Os/Baremetal/DualFs/selection/FileSelection.hpp
// \brief selects the MicroFs + littlefs Os::File; placed at config/FileSelection.hpp when chosen
// ======================================================================
#ifndef CONFIG_FILESELECTION_HPP
#define CONFIG_FILESELECTION_HPP

#include <fprime-baremetal/Os/Baremetal/DualFs/File.hpp>

namespace Os {
namespace Selected {
using File = Baremetal::DualFs::File;
}  // namespace Selected
}  // namespace Os

#endif  // CONFIG_FILESELECTION_HPP
