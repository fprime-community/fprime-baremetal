// ======================================================================
// \title fprime-baremetal/Os/Baremetal/DualFs/Directory.cpp
// \brief Os::Directory implementation routing to MicroFs or littlefs by path
// ======================================================================
#include <fprime-baremetal/Os/Baremetal/DualFs/Directory.hpp>
#include <fprime-baremetal/Os/Baremetal/DualFs/Route.hpp>

#include <Fw/Types/Assert.hpp>

namespace Os {
namespace Baremetal {
namespace DualFs {

Os::DirectoryInterface& Directory::active() {
    if (this->m_useRam) {
        return this->m_ram;
    }
    return this->m_flash;
}

Os::DirectoryHandle* Directory::getHandle() {
    return this->active().getHandle();
}

Directory::Status Directory::open(const char* path, OpenMode mode) {
    FW_ASSERT(path != nullptr);
    this->m_useRam = isRamPath(path);
    return this->active().open(this->m_useRam ? path : flashPath(path), mode);
}

Directory::Status Directory::rewind() {
    return this->active().rewind();
}

Directory::Status Directory::read(char* fileNameBuffer, FwSizeType bufferSize) {
    return this->active().read(fileNameBuffer, bufferSize);
}

void Directory::close() {
    this->active().close();
    this->m_useRam = false;
}

}  // namespace DualFs
}  // namespace Baremetal
}  // namespace Os
