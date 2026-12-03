// ======================================================================
// \title Os/Baremetal/error.cpp
// \brief implementation for baremetal errno conversion
// ======================================================================
#include "fprime-baremetal/Os/Baremetal/error.hpp"
#include <cerrno>

namespace Os {
namespace Baremetal {

FileInterface::Status errno_to_file_status(int errno_input) {
    FileInterface::Status status = FileInterface::Status::OP_OK;
    switch (errno_input) {
        case 0:
            status = FileInterface::Status::OP_OK;
            break;
        // Fallthrough intended
        case ENOSPC:
        case EFBIG:
            status = FileInterface::Status::NO_SPACE;
            break;
        case ENOENT:
            status = FileInterface::Status::DOESNT_EXIST;
            break;
        // Fallthrough intended
        case EPERM:
        case EACCES:
            status = FileInterface::Status::NO_PERMISSION;
            break;
        case EEXIST:
            status = FileInterface::Status::FILE_EXISTS;
            break;
        case EBADF:
            status = FileInterface::Status::NOT_OPENED;
            break;
        // Fallthrough intended
        case ENOSYS:
        case EOPNOTSUPP:
            status = FileInterface::Status::NOT_SUPPORTED;
            break;
        case EINVAL:
            status = FileInterface::Status::INVALID_ARGUMENT;
            break;
        default:
            status = FileInterface::Status::OTHER_ERROR;
            break;
    }
    return status;
}

FileSystemInterface::Status errno_to_filesystem_status(int errno_input) {
    FileSystemInterface::Status status = FileSystemInterface::Status::OP_OK;
    switch (errno_input) {
        case 0:
            status = FileSystemInterface::Status::OP_OK;
            break;
        // All fall through are intended to fallback on OTHER_ERROR
        case EACCES:
            status = FileSystemInterface::Status::NO_PERMISSION;
            break;
        case EPERM:
        case EROFS:
        case EFAULT:
            status = FileSystemInterface::Status::NO_PERMISSION;
            break;
        case EEXIST:
            status = FileSystemInterface::Status::ALREADY_EXISTS;
            break;
        case ELOOP:
        case ENOENT:
            status = FileSystemInterface::Status::DOESNT_EXIST;
            break;
        case ENAMETOOLONG:
            status = FileSystemInterface::Status::INVALID_PATH;
            break;
        case ENOTDIR:
            status = FileSystemInterface::Status::NOT_DIR;
            break;
        case EDQUOT:
            status = FileSystemInterface::Status::NO_SPACE;
            break;
        case EMLINK:
            status = FileSystemInterface::Status::FILE_LIMIT;
            break;
        case ENOSPC:
        case EFBIG:
            status = FileSystemInterface::Status::NO_SPACE;
            break;
        case ENOSYS:
        case EOPNOTSUPP:
            status = FileSystemInterface::Status::NOT_SUPPORTED;
            break;
        case ERANGE:
            status = FileSystemInterface::Status::BUFFER_TOO_SMALL;
            break;
        case EXDEV:
            status = FileSystemInterface::Status::EXDEV_ERROR;
            break;
        default:
            status = FileSystemInterface::Status::OTHER_ERROR;
            break;
    }
    return status;
}

DirectoryInterface::Status errno_to_directory_status(int errno_input) {
    DirectoryInterface::Status status = DirectoryInterface::Status::OP_OK;
    switch (errno_input) {
        case 0:
            status = DirectoryInterface::Status::OP_OK;
            break;
        case ENOENT:
            status = DirectoryInterface::Status::DOESNT_EXIST;
            break;
        case EACCES:
            status = DirectoryInterface::Status::NO_PERMISSION;
            break;
        case ENOTDIR:
            status = DirectoryInterface::Status::NOT_DIR;
            break;
        case EEXIST:
            status = DirectoryInterface::Status::ALREADY_EXISTS;
            break;
        default:
            status = DirectoryInterface::Status::OTHER_ERROR;
            break;
    }
    return status;
}

RawTimeInterface::Status errno_to_rawtime_status(int errno_input) {
    RawTimeInterface::Status status = RawTimeInterface::Status::OP_OK;
    switch (errno_input) {
        case 0:
            status = RawTimeInterface::Status::OP_OK;
            break;
        case EINVAL:
            status = RawTimeInterface::Status::INVALID_PARAMS;
            break;
        default:
            status = RawTimeInterface::Status::OTHER_ERROR;
            break;
    }
    return status;
}

TaskInterface::Status baremetal_status_to_task_status(int baremetal_status) {
    TaskInterface::Status status = TaskInterface::Status::OP_OK;
    switch (baremetal_status) {
        case 0:
            status = TaskInterface::Status::OP_OK;
            break;
        case EINVAL:
            status = TaskInterface::Status::INVALID_PARAMS;
            break;
        case EPERM:
            status = TaskInterface::Status::ERROR_PERMISSION;
            break;
        case EAGAIN:
            status = TaskInterface::Status::ERROR_RESOURCES;
            break;
        default:
            status = TaskInterface::Status::UNKNOWN_ERROR;
            break;
    }
    return status;
}
}  // namespace Baremetal
}  // namespace Os
