#ifndef CONFIG_FILESYSTEMSELECTION_HPP
#define CONFIG_FILESYSTEMSELECTION_HPP

#include <fprime-baremetal/Os/Baremetal/LittleFs/Osal/FileSystem.hpp>

namespace Os {
namespace Selected {
using FileSystem = Baremetal::LittleFsOsal::FileSystem;
}
}  // namespace Os

#endif
