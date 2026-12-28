#include <fprime-baremetal/Os/Baremetal/LittleFs/Osal/FileSystem.hpp>
#include <fprime-baremetal/Os/Baremetal/LittleFs/Osal/LittleFsContext.hpp>

#include <cstring>

namespace {

Os::Baremetal::LittleFs::FileSystem* s_filesystem = nullptr;

Os::FileSystemInterface::Status mapFilesystemError(int error) {
    switch (error) {
        case LFS_ERR_OK:
            return Os::FileSystemInterface::OP_OK;
        case LFS_ERR_NOENT:
            return Os::FileSystemInterface::DOESNT_EXIST;
        case LFS_ERR_NOSPC:
            return Os::FileSystemInterface::NO_SPACE;
        case LFS_ERR_EXIST:
            return Os::FileSystemInterface::ALREADY_EXISTS;
        case LFS_ERR_NOTDIR:
            return Os::FileSystemInterface::NOT_DIR;
        case LFS_ERR_ISDIR:
            return Os::FileSystemInterface::IS_DIR;
        case LFS_ERR_NOTEMPTY:
            return Os::FileSystemInterface::NOT_EMPTY;
        case LFS_ERR_NOMEM:
            return Os::FileSystemInterface::FILE_LIMIT;
        case LFS_ERR_INVAL:
            return Os::FileSystemInterface::INVALID_PATH;
        default:
            return Os::FileSystemInterface::OTHER_ERROR;
    }
}

lfs_t* getHandle() {
    return (s_filesystem == nullptr) ? nullptr : s_filesystem->getHandle();
}

}  // namespace

namespace Os {
namespace Baremetal {
namespace LittleFsOsal {

void configure(LittleFs::FileSystem& filesystem) {
    s_filesystem = &filesystem;
}

LittleFs::FileSystem* getFilesystem() {
    return s_filesystem;
}

Os::FileSystemHandle* FileSystem::getHandle() {
    return &this->m_handle;
}

FileSystem::Status FileSystem::_removeDirectory(const char* path) {
    lfs_t* const handle = ::getHandle();
    return handle == nullptr ? OTHER_ERROR : mapFilesystemError(lfs_remove(handle, path));
}

FileSystem::Status FileSystem::_removeFile(const char* path) {
    return this->_removeDirectory(path);
}

FileSystem::Status FileSystem::_rename(const char* sourcePath, const char* destPath) {
    lfs_t* const handle = ::getHandle();
    return handle == nullptr ? OTHER_ERROR : mapFilesystemError(lfs_rename(handle, sourcePath, destPath));
}

FileSystem::Status FileSystem::_getFreeSpace(const char* path, FwSizeType& totalBytes, FwSizeType& freeBytes) {
    (void)path;
    lfs_t* const handle = ::getHandle();
    if (handle == nullptr) {
        return OTHER_ERROR;
    }
    const lfs_ssize_t usedBlocks = lfs_fs_size(handle);
    if (usedBlocks < 0) {
        return mapFilesystemError(static_cast<int>(usedBlocks));
    }
    const FwSizeType blockSize = handle->cfg->block_size;
    const FwSizeType blockCount = handle->cfg->block_count;
    totalBytes = blockSize * blockCount;
    const FwSizeType usedBytes = static_cast<FwSizeType>(usedBlocks) * blockSize;
    freeBytes = totalBytes - usedBytes;
    return OP_OK;
}

FileSystem::Status FileSystem::_getPathType(const char* path, PathType& pathType) {
    lfs_t* const handle = ::getHandle();
    if (handle == nullptr) {
        return OTHER_ERROR;
    }
    lfs_info info{};
    const int result = lfs_stat(handle, path, &info);
    if (result != LFS_ERR_OK) {
        return mapFilesystemError(result);
    }
    pathType = (info.type == LFS_TYPE_DIR) ? DIRECTORY : FILE;
    return OP_OK;
}

FileSystem::Status FileSystem::_getWorkingDirectory(char* path, FwSizeType bufferSize) {
    if (path == nullptr || bufferSize == 0) {
        return BUFFER_TOO_SMALL;
    }
    if (bufferSize < 2) {
        return BUFFER_TOO_SMALL;
    }
    path[0] = '/';
    path[1] = '\0';
    return OP_OK;
}

FileSystem::Status FileSystem::_changeWorkingDirectory(const char* path) {
    return (path != nullptr && (std::strcmp(path, "/") == 0 || path[0] == '\0')) ? OP_OK : NOT_SUPPORTED;
}

}  // namespace LittleFsOsal
}  // namespace Baremetal
}  // namespace Os
