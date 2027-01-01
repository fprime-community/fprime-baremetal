#ifndef CONFIG_FILESELECTION_HPP
#define CONFIG_FILESELECTION_HPP

#include <fprime-baremetal/Os/Baremetal/LittleFs/Osal/File.hpp>

namespace Os {
namespace Selected {
using File = Baremetal::LittleFsOsal::File;
}
}  // namespace Os

#endif
