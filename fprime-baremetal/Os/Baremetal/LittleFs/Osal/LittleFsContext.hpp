#ifndef OS_BAREMETAL_LITTLEFS_CONTEXT_HPP
#define OS_BAREMETAL_LITTLEFS_CONTEXT_HPP

#include <fprime-baremetal/Os/Baremetal/LittleFs/LittleFs.hpp>

namespace Os {
namespace Baremetal {
namespace LittleFsOsal {

void configure(LittleFs::FileSystem& filesystem);
LittleFs::FileSystem* getFilesystem();

}  // namespace LittleFsOsal
}  // namespace Baremetal
}  // namespace Os

#endif
