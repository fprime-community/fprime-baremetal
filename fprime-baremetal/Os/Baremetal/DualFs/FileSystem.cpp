// ======================================================================
// \title fprime-baremetal/Os/Baremetal/DualFs/FileSystem.cpp
// \brief Os::FileSystem implementation routing to MicroFs or littlefs by path
// ======================================================================
#include <fprime-baremetal/Os/Baremetal/DualFs/FileSystem.hpp>
#include <fprime-baremetal/Os/Baremetal/DualFs/Route.hpp>

#include <Fw/Types/Assert.hpp>

namespace Os {
namespace Baremetal {
namespace DualFs {

Os::FileSystemHandle* FileSystem::getHandle() {
    return &this->m_handle;
}

FileSystem::Status FileSystem::_removeDirectory(const char* path) {
    FW_ASSERT(path != nullptr);
    if (!isSupportedPath(path)) {
        return INVALID_PATH;
    }
    return isRamPath(path) ? this->m_ram._removeDirectory(path) : this->m_flash._removeDirectory(flashPath(path));
}

FileSystem::Status FileSystem::_removeFile(const char* path) {
    FW_ASSERT(path != nullptr);
    if (!isSupportedPath(path)) {
        return INVALID_PATH;
    }
    return isRamPath(path) ? this->m_ram._removeFile(path) : this->m_flash._removeFile(flashPath(path));
}

FileSystem::Status FileSystem::_rename(const char* sourcePath, const char* destPath) {
    FW_ASSERT(sourcePath != nullptr);
    FW_ASSERT(destPath != nullptr);
    if (isRamPath(sourcePath) != isRamPath(destPath)) {
        return EXDEV_ERROR;
    }
    return isRamPath(sourcePath) ? this->m_ram._rename(sourcePath, destPath)
                                 : this->m_flash._rename(flashPath(sourcePath), flashPath(destPath));
}

FileSystem::Status FileSystem::_getFreeSpace(const char* path, FwSizeType& totalBytes, FwSizeType& freeBytes) {
    FW_ASSERT(path != nullptr);
    // littlefs walks the whole filesystem to count free blocks. Svc::SystemResources asks for "/" every cycle from a
    // guarded port, where interrupts may be masked and flash cannot be read, so flash space is only reported at /flash
    if (std::strcmp(path, "/") == 0) {
        return NOT_SUPPORTED;
    }
    return isRamPath(path) ? this->m_ram._getFreeSpace(path, totalBytes, freeBytes)
                           : this->m_flash._getFreeSpace(flashPath(path), totalBytes, freeBytes);
}

FileSystem::Status FileSystem::_getPathType(const char* path, PathType& pathType) {
    FW_ASSERT(path != nullptr);
    return isRamPath(path) ? this->m_ram._getPathType(path, pathType)
                           : this->m_flash._getPathType(flashPath(path), pathType);
}

FileSystem::Status FileSystem::_getWorkingDirectory(char* path, FwSizeType bufferSize) {
    return this->m_flash._getWorkingDirectory(path, bufferSize);
}

FileSystem::Status FileSystem::_changeWorkingDirectory(const char* path) {
    return this->m_flash._changeWorkingDirectory(path);
}

}  // namespace DualFs
}  // namespace Baremetal
}  // namespace Os
