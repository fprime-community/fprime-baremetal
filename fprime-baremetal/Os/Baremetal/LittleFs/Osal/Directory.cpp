#include <fprime-baremetal/Os/Baremetal/LittleFs/Osal/Directory.hpp>
#include <fprime-baremetal/Os/Baremetal/LittleFs/Osal/LittleFsContext.hpp>

#include <cstring>

namespace {

constexpr FwIndexType DIRECTORY_SLOT_COUNT = 4;

struct DirectorySlot {
    lfs_dir_t directory{};
    bool inUse{false};
};

DirectorySlot s_directorySlots[DIRECTORY_SLOT_COUNT]{};

bool isDotEntry(const char* name) {
    return std::strcmp(name, ".") == 0 || std::strcmp(name, "..") == 0;
}

Os::DirectoryInterface::Status mapDirectoryError(int error) {
    switch (error) {
        case LFS_ERR_OK:
            return Os::DirectoryInterface::OP_OK;
        case LFS_ERR_NOENT:
            return Os::DirectoryInterface::DOESNT_EXIST;
        case LFS_ERR_EXIST:
            return Os::DirectoryInterface::ALREADY_EXISTS;
        case LFS_ERR_NOTDIR:
            return Os::DirectoryInterface::NOT_DIR;
        case LFS_ERR_NOMEM:
            return Os::DirectoryInterface::FILE_LIMIT;
        default:
            return Os::DirectoryInterface::OTHER_ERROR;
    }
}

}  // namespace

namespace Os {
namespace Baremetal {
namespace LittleFsOsal {

Directory::Directory() : Os::DirectoryInterface(), m_slot(INVALID_SLOT), m_handle{} {}

Os::DirectoryHandle* Directory::getHandle() {
    return &this->m_handle;
}

Directory::Status Directory::open(const char* path, OpenMode mode) {
    LittleFs::FileSystem* const filesystem = getFilesystem();
    lfs_t* const handle = (filesystem == nullptr) ? nullptr : filesystem->getHandle();
    if (path == nullptr || handle == nullptr || this->m_slot != INVALID_SLOT) {
        return OTHER_ERROR;
    }
    FwIndexType slot = INVALID_SLOT;
    for (FwIndexType index = 0; index < DIRECTORY_SLOT_COUNT; ++index) {
        if (!s_directorySlots[index].inUse) {
            slot = index;
            break;
        }
    }
    if (slot == INVALID_SLOT) {
        return FILE_LIMIT;
    }

    if (mode == CREATE_IF_MISSING || mode == CREATE_EXCLUSIVE) {
        const int createResult = lfs_mkdir(handle, path);
        if (createResult != LFS_ERR_OK && (mode == CREATE_EXCLUSIVE || createResult != LFS_ERR_EXIST)) {
            return mapDirectoryError(createResult);
        }
    } else if (mode != READ) {
        return OTHER_ERROR;
    }

    const int result = lfs_dir_open(handle, &s_directorySlots[slot].directory, path);
    if (result == LFS_ERR_OK) {
        s_directorySlots[slot].inUse = true;
        this->m_slot = slot;
    }
    return mapDirectoryError(result);
}

Directory::Status Directory::rewind() {
    if (this->m_slot == INVALID_SLOT) {
        return NOT_OPENED;
    }
    LittleFs::FileSystem* const filesystem = getFilesystem();
    lfs_t* const handle = (filesystem == nullptr) ? nullptr : filesystem->getHandle();
    return handle == nullptr ? OTHER_ERROR
                             : mapDirectoryError(lfs_dir_rewind(handle, &s_directorySlots[this->m_slot].directory));
}

Directory::Status Directory::read(char* fileNameBuffer, FwSizeType bufferSize) {
    if (this->m_slot == INVALID_SLOT) {
        return NOT_OPENED;
    }
    if (fileNameBuffer == nullptr || bufferSize == 0) {
        return OTHER_ERROR;
    }
    LittleFs::FileSystem* const filesystem = getFilesystem();
    lfs_t* const handle = (filesystem == nullptr) ? nullptr : filesystem->getHandle();
    if (handle == nullptr) {
        return OTHER_ERROR;
    }

    lfs_info info{};
    int result = 0;
    // littlefs reports "." and ".." which other Os::Directory implementations skip
    do {
        result = lfs_dir_read(handle, &s_directorySlots[this->m_slot].directory, &info);
    } while (result > 0 && isDotEntry(info.name));
    if (result <= 0) {
        return result == 0 ? NO_MORE_FILES : mapDirectoryError(result);
    }
    const char* const terminator = static_cast<const char*>(std::memchr(info.name, '\0', sizeof(info.name)));
    if (terminator == nullptr) {
        return OTHER_ERROR;
    }
    const FwSizeType nameLength = static_cast<FwSizeType>(terminator - info.name);
    if (nameLength >= bufferSize) {
        fileNameBuffer[0] = '\0';
        return OTHER_ERROR;
    }
    std::memcpy(fileNameBuffer, info.name, nameLength + 1);
    return OP_OK;
}

void Directory::close() {
    if (this->m_slot == INVALID_SLOT) {
        return;
    }
    LittleFs::FileSystem* const filesystem = getFilesystem();
    lfs_t* const handle = (filesystem == nullptr) ? nullptr : filesystem->getHandle();
    if (handle != nullptr) {
        (void)lfs_dir_close(handle, &s_directorySlots[this->m_slot].directory);
    }
    s_directorySlots[this->m_slot].inUse = false;
    this->m_slot = INVALID_SLOT;
}

}  // namespace LittleFsOsal
}  // namespace Baremetal
}  // namespace Os
