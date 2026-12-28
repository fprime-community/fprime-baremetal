#ifndef OS_BAREMETAL_LITTLEFS_FILESYSTEM_HPP
#define OS_BAREMETAL_LITTLEFS_FILESYSTEM_HPP

#include <Os/Interfaces/FileSystemInterface.hpp>

namespace Os {
namespace Baremetal {
namespace LittleFsOsal {

class FileSystem final : public Os::FileSystemInterface {
  public:
    Os::FileSystemHandle* getHandle() override;
    Status _removeDirectory(const char* path) override;
    Status _removeFile(const char* path) override;
    Status _rename(const char* sourcePath, const char* destPath) override;
    Status _getFreeSpace(const char* path, FwSizeType& totalBytes, FwSizeType& freeBytes) override;
    Status _getPathType(const char* path, PathType& pathType) override;
    Status _getWorkingDirectory(char* path, FwSizeType bufferSize) override;
    Status _changeWorkingDirectory(const char* path) override;

  private:
    Os::FileSystemHandle m_handle{};
};

}  // namespace LittleFsOsal
}  // namespace Baremetal
}  // namespace Os

#endif
