// ======================================================================
// \title fprime-baremetal/Os/Baremetal/selection/FileSelection.hpp
// \brief selects the baremetal implementation of Os::File; placed at config/FileSelection.hpp when chosen
// ======================================================================
#ifndef CONFIG_FILESELECTION_HPP
#define CONFIG_FILESELECTION_HPP

#include <fprime-baremetal/Os/Baremetal/File.hpp>

namespace Os {
namespace Selected {
using File = Baremetal::File::BaremetalFile;
}  // namespace Selected
}  // namespace Os

#endif  // CONFIG_FILESELECTION_HPP
