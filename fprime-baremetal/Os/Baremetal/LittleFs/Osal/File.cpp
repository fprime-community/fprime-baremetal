#include <fprime-baremetal/Os/Baremetal/LittleFs/Osal/File.hpp>
#include <fprime-baremetal/Os/Baremetal/LittleFs/Osal/LittleFsContext.hpp>

#include <Fw/Types/Assert.hpp>
#include <cstring>
#include <limits>

namespace {

constexpr FwIndexType FILE_SLOT_COUNT = 8;
constexpr FwSizeType FILE_CACHE_SIZE = 256;
constexpr FwSizeType PATH_BUFFER_SIZE = 256;

struct FileSlot {
    lfs_file_t file{};
    lfs_file_config config{};
    U8 cache[FILE_CACHE_SIZE]{};
    char path[PATH_BUFFER_SIZE]{};
    Os::FileInterface::Mode mode{Os::FileInterface::OPEN_NO_MODE};
    Os::FileInterface::OverwriteType overwrite{Os::FileInterface::NO_OVERWRITE};
    bool inUse{false};
};

FileSlot s_fileSlots[FILE_SLOT_COUNT]{};

Os::FileInterface::Status mapFileError(int error) {
    switch (error) {
        case LFS_ERR_OK:
            return Os::FileInterface::OP_OK;
        case LFS_ERR_NOENT:
            return Os::FileInterface::DOESNT_EXIST;
        case LFS_ERR_NOSPC:
            return Os::FileInterface::NO_SPACE;
        case LFS_ERR_EXIST:
            return Os::FileInterface::FILE_EXISTS;
        case LFS_ERR_NOMEM:
            return Os::FileInterface::NO_MORE_RESOURCES;
        case LFS_ERR_INVAL:
            return Os::FileInterface::INVALID_ARGUMENT;
        default:
            return Os::FileInterface::OTHER_ERROR;
    }
}

int makeFlags(Os::FileInterface::Mode mode, Os::FileInterface::OverwriteType overwrite) {
    switch (mode) {
        case Os::FileInterface::OPEN_READ:
            return LFS_O_RDONLY;
        case Os::FileInterface::OPEN_WRITE:
        case Os::FileInterface::OPEN_SYNC_WRITE:
            return LFS_O_WRONLY | LFS_O_CREAT;
        case Os::FileInterface::OPEN_CREATE:
            return LFS_O_WRONLY | LFS_O_CREAT | LFS_O_TRUNC |
                   ((overwrite == Os::FileInterface::NO_OVERWRITE) ? LFS_O_EXCL : 0);
        case Os::FileInterface::OPEN_APPEND:
            return LFS_O_WRONLY | LFS_O_CREAT | LFS_O_APPEND;
        default:
            return -1;
    }
}

Os::FileInterface::Mode copyOpenMode(Os::FileInterface::Mode mode) {
    // OPEN_CREATE and its NO_OVERWRITE variant truncate or require a missing
    // destination.  Reopening an existing open file must use a non-destructive
    // mode while preserving the source handle position.
    return mode == Os::FileInterface::OPEN_READ ? Os::FileInterface::OPEN_READ : Os::FileInterface::OPEN_WRITE;
}

}  // namespace

namespace Os {
namespace Baremetal {
namespace LittleFsOsal {

File::File(const File& other) : Os::FileInterface(), m_handle{} {
    if (other.m_handle.slot < 0 || other.m_handle.slot >= FILE_SLOT_COUNT) {
        return;
    }
    FileSlot& source = s_fileSlots[other.m_handle.slot];
    const Status status = this->open(source.path, copyOpenMode(source.mode), source.overwrite);
    if (status == OP_OK) {
        FwSizeType position = 0;
        if (this->position(position) == OP_OK) {
            const lfs_soff_t sourcePosition = lfs_file_tell(getFilesystem()->getHandle(), &source.file);
            const Status seekStatus = this->seek(static_cast<FwSignedSizeType>(sourcePosition), SeekType::ABSOLUTE);
            if (sourcePosition < 0 || seekStatus != OP_OK) {
                this->close();
            }
        } else {
            this->close();
        }
    }
}

File& File::operator=(const File& other) {
    if (this != &other) {
        this->close();
        if (other.m_handle.slot >= 0 && other.m_handle.slot < FILE_SLOT_COUNT) {
            FileSlot& source = s_fileSlots[other.m_handle.slot];
            if (this->open(source.path, copyOpenMode(source.mode), source.overwrite) == OP_OK) {
                const lfs_soff_t sourcePosition = lfs_file_tell(getFilesystem()->getHandle(), &source.file);
                Status seekStatus = OTHER_ERROR;
                if (sourcePosition >= 0) {
                    seekStatus = this->seek(static_cast<FwSignedSizeType>(sourcePosition), SeekType::ABSOLUTE);
                }
                if (seekStatus != OP_OK) {
                    this->close();
                }
            }
        }
    }
    return *this;
}

File::~File() {
    this->close();
}

File::Status File::open(const char* path, Mode mode, OverwriteType overwrite) {
    LittleFs::FileSystem* const filesystem = getFilesystem();
    lfs_t* const handle = (filesystem == nullptr) ? nullptr : filesystem->getHandle();
    if (path == nullptr || handle == nullptr || this->m_handle.slot != INVALID_SLOT) {
        return (handle == nullptr) ? OTHER_ERROR : INVALID_ARGUMENT;
    }
    const int flags = makeFlags(mode, overwrite);
    if (flags < 0) {
        return INVALID_MODE;
    }
    const FwSizeType pathLength = static_cast<FwSizeType>(std::strlen(path));
    if (pathLength == 0 || pathLength >= PATH_BUFFER_SIZE) {
        return BAD_SIZE;
    }

    for (FwIndexType index = 0; index < FILE_SLOT_COUNT; ++index) {
        FileSlot& slot = s_fileSlots[index];
        if (!slot.inUse) {
            if (handle->cfg->cache_size > FILE_CACHE_SIZE) {
                return NO_MORE_RESOURCES;
            }
            slot.config = {};
            slot.config.buffer = slot.cache;
            const int result = lfs_file_opencfg(handle, &slot.file, path, flags, &slot.config);
            if (result != LFS_ERR_OK) {
                return mapFileError(result);
            }
            std::memcpy(slot.path, path, pathLength + 1);
            slot.mode = mode;
            slot.overwrite = overwrite;
            slot.inUse = true;
            this->m_handle.slot = index;
            return OP_OK;
        }
    }
    return NO_MORE_RESOURCES;
}

void File::close() {
    if (this->m_handle.slot == INVALID_SLOT) {
        return;
    }
    LittleFs::FileSystem* const filesystem = getFilesystem();
    lfs_t* const handle = (filesystem == nullptr) ? nullptr : filesystem->getHandle();
    FileSlot& slot = s_fileSlots[this->m_handle.slot];
    if (handle != nullptr && slot.inUse) {
        (void)lfs_file_close(handle, &slot.file);
    }
    slot.inUse = false;
    slot.mode = OPEN_NO_MODE;
    slot.path[0] = '\0';
    this->m_handle.slot = INVALID_SLOT;
}

File::Status File::size(FwSizeType& size_result) {
    if (this->m_handle.slot == INVALID_SLOT) {
        return NOT_OPENED;
    }
    LittleFs::FileSystem* const filesystem = getFilesystem();
    lfs_t* const handle = (filesystem == nullptr) ? nullptr : filesystem->getHandle();
    const lfs_soff_t size =
        (handle == nullptr) ? LFS_ERR_INVAL : lfs_file_size(handle, &s_fileSlots[this->m_handle.slot].file);
    if (size < 0) {
        return mapFileError(static_cast<int>(size));
    }
    size_result = static_cast<FwSizeType>(size);
    return OP_OK;
}

File::Status File::position(FwSizeType& position_result) {
    if (this->m_handle.slot == INVALID_SLOT) {
        return NOT_OPENED;
    }
    LittleFs::FileSystem* const filesystem = getFilesystem();
    lfs_t* const handle = (filesystem == nullptr) ? nullptr : filesystem->getHandle();
    const lfs_soff_t position =
        (handle == nullptr) ? LFS_ERR_INVAL : lfs_file_tell(handle, &s_fileSlots[this->m_handle.slot].file);
    if (position < 0) {
        return mapFileError(static_cast<int>(position));
    }
    position_result = static_cast<FwSizeType>(position);
    return OP_OK;
}

File::Status File::preallocate(FwSizeType offset, FwSizeType length) {
    (void)offset;
    (void)length;
    return NOT_SUPPORTED;
}

File::Status File::seek(FwSignedSizeType offset, SeekType seekType) {
    if (this->m_handle.slot == INVALID_SLOT) {
        return NOT_OPENED;
    }
    if (offset < std::numeric_limits<lfs_soff_t>::min() || offset > std::numeric_limits<lfs_soff_t>::max() ||
        (seekType == ABSOLUTE && offset < 0)) {
        return INVALID_ARGUMENT;
    }
    LittleFs::FileSystem* const filesystem = getFilesystem();
    lfs_t* const handle = (filesystem == nullptr) ? nullptr : filesystem->getHandle();
    if (handle == nullptr) {
        return OTHER_ERROR;
    }
    const int whence = (seekType == ABSOLUTE) ? LFS_SEEK_SET : LFS_SEEK_CUR;
    const lfs_soff_t result =
        lfs_file_seek(handle, &s_fileSlots[this->m_handle.slot].file, static_cast<lfs_soff_t>(offset), whence);
    return result < 0 ? mapFileError(static_cast<int>(result)) : OP_OK;
}

File::Status File::flush() {
    if (this->m_handle.slot == INVALID_SLOT) {
        return NOT_OPENED;
    }
    LittleFs::FileSystem* const filesystem = getFilesystem();
    lfs_t* const handle = (filesystem == nullptr) ? nullptr : filesystem->getHandle();
    return handle == nullptr ? OTHER_ERROR
                             : mapFileError(lfs_file_sync(handle, &s_fileSlots[this->m_handle.slot].file));
}

File::Status File::read(U8* buffer, FwSizeType& size, WaitType wait) {
    (void)wait;
    if (this->m_handle.slot == INVALID_SLOT) {
        size = 0;
        return NOT_OPENED;
    }
    LittleFs::FileSystem* const filesystem = getFilesystem();
    lfs_t* const handle = (filesystem == nullptr) ? nullptr : filesystem->getHandle();
    if (buffer == nullptr || handle == nullptr ||
        size > static_cast<FwSizeType>(std::numeric_limits<lfs_size_t>::max())) {
        size = 0;
        return INVALID_ARGUMENT;
    }
    const lfs_ssize_t result =
        lfs_file_read(handle, &s_fileSlots[this->m_handle.slot].file, buffer, static_cast<lfs_size_t>(size));
    if (result < 0) {
        size = 0;
        return mapFileError(static_cast<int>(result));
    }
    size = static_cast<FwSizeType>(result);
    return OP_OK;
}

File::Status File::write(const U8* buffer, FwSizeType& size, WaitType wait) {
    if (this->m_handle.slot == INVALID_SLOT) {
        size = 0;
        return NOT_OPENED;
    }
    if (s_fileSlots[this->m_handle.slot].mode == OPEN_READ) {
        size = 0;
        return INVALID_MODE;
    }
    LittleFs::FileSystem* const filesystem = getFilesystem();
    lfs_t* const handle = (filesystem == nullptr) ? nullptr : filesystem->getHandle();
    if (buffer == nullptr || handle == nullptr ||
        size > static_cast<FwSizeType>(std::numeric_limits<lfs_size_t>::max())) {
        size = 0;
        return INVALID_ARGUMENT;
    }
    const lfs_ssize_t result =
        lfs_file_write(handle, &s_fileSlots[this->m_handle.slot].file, buffer, static_cast<lfs_size_t>(size));
    if (result < 0) {
        size = 0;
        return mapFileError(static_cast<int>(result));
    }
    size = static_cast<FwSizeType>(result);
    return (wait == WAIT || s_fileSlots[this->m_handle.slot].mode == OPEN_SYNC_WRITE)
               ? mapFileError(lfs_file_sync(handle, &s_fileSlots[this->m_handle.slot].file))
               : OP_OK;
}

Os::FileHandle* File::getHandle() {
    return &this->m_handle;
}

}  // namespace LittleFsOsal
}  // namespace Baremetal
}  // namespace Os
