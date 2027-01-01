// ======================================================================
// \title fprime-baremetal/Os/Baremetal/DualFs/File.cpp
// \brief Os::File implementation routing to MicroFs or littlefs by path
// ======================================================================
#include <fprime-baremetal/Os/Baremetal/DualFs/File.hpp>
#include <fprime-baremetal/Os/Baremetal/DualFs/Route.hpp>

#include <Fw/Types/Assert.hpp>

namespace Os {
namespace Baremetal {
namespace DualFs {

File& File::operator=(const File& other) {
    if (this != &other) {
        this->close();
        this->m_ram = other.m_ram;
        this->m_flash = other.m_flash;
        this->m_useRam = other.m_useRam;
        this->m_open = other.m_open;
    }
    return *this;
}

Os::FileInterface& File::active() {
    if (this->m_useRam) {
        return this->m_ram;
    }
    return this->m_flash;
}

File::Status File::open(const char* path, Mode mode, OverwriteType overwrite) {
    FW_ASSERT(path != nullptr);
    if (this->m_open) {
        return INVALID_ARGUMENT;
    }
    if (!isSupportedPath(path)) {
        return INVALID_ARGUMENT;
    }
    this->m_useRam = isRamPath(path);
    const Status status = this->active().open(this->m_useRam ? path : flashPath(path), mode, overwrite);
    if (status == OP_OK) {
        this->m_open = true;
    }
    return status;
}

void File::close() {
    this->active().close();
    this->m_useRam = false;
    this->m_open = false;
}

File::Status File::size(FwSizeType& size_result) {
    return this->active().size(size_result);
}

File::Status File::position(FwSizeType& position_result) {
    return this->active().position(position_result);
}

File::Status File::preallocate(FwSizeType offset, FwSizeType length) {
    return this->active().preallocate(offset, length);
}

File::Status File::seek(FwSignedSizeType offset, SeekType seekType) {
    return this->active().seek(offset, seekType);
}

File::Status File::flush() {
    return this->active().flush();
}

File::Status File::read(U8* buffer, FwSizeType& size, WaitType wait) {
    return this->active().read(buffer, size, wait);
}

File::Status File::write(const U8* buffer, FwSizeType& size, WaitType wait) {
    return this->active().write(buffer, size, wait);
}

Os::FileHandle* File::getHandle() {
    return this->active().getHandle();
}

}  // namespace DualFs
}  // namespace Baremetal
}  // namespace Os
