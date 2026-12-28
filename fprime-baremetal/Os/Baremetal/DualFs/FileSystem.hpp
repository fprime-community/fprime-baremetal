// ======================================================================
// \title fprime-baremetal/Os/Baremetal/DualFs/FileSystem.hpp
// \brief Os::FileSystem implementation routing to MicroFs or littlefs by path
// ======================================================================
#ifndef OS_BAREMETAL_DUALFS_FILESYSTEM_HPP
#define OS_BAREMETAL_DUALFS_FILESYSTEM_HPP

#include <Os/Interfaces/FileSystemInterface.hpp>
#include <fprime-baremetal/Os/Baremetal/FileSystem.hpp>
#include <fprime-baremetal/Os/Baremetal/LittleFs/Osal/FileSystem.hpp>

namespace Os {
namespace Baremetal {
namespace DualFs {

class FileSystem final : public Os::FileSystemInterface {
  public:
    FileSystem() = default;
    ~FileSystem() override = default;

    Os::FileSystemHandle* getHandle() override;
    Status _removeDirectory(const char* path) override;
    Status _removeFile(const char* path) override;
    //! Returns EXDEV_ERROR across RAM and flash so that Os::FileSystem::moveFile copies instead
    Status _rename(const char* sourcePath, const char* destPath) override;
    Status _getFreeSpace(const char* path, FwSizeType& totalBytes, FwSizeType& freeBytes) override;
    Status _getPathType(const char* path, PathType& pathType) override;
    Status _getWorkingDirectory(char* path, FwSizeType bufferSize) override;
    Status _changeWorkingDirectory(const char* path) override;

  private:
    Os::Baremetal::FileSystem::BaremetalFileSystem m_ram{};
    Os::Baremetal::LittleFsOsal::FileSystem m_flash{};
    Os::FileSystemHandle m_handle{};
};

}  // namespace DualFs
}  // namespace Baremetal
}  // namespace Os

#endif
