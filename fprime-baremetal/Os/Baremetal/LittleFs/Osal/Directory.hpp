#ifndef OS_BAREMETAL_LITTLEFS_DIRECTORY_HPP
#define OS_BAREMETAL_LITTLEFS_DIRECTORY_HPP

#include <fprime-baremetal/Os/Baremetal/LittleFs/third_party/littlefs/lfs.h>
#include <Os/Interfaces/DirectoryInterface.hpp>

namespace Os {
namespace Baremetal {
namespace LittleFsOsal {

class Directory final : public Os::DirectoryInterface {
  public:
    Directory();
    Directory(const Directory&) = delete;
    Directory& operator=(const Directory&) = delete;
    Os::DirectoryHandle* getHandle() override;
    Status open(const char* path, OpenMode mode) override;
    Status rewind() override;
    Status read(char* fileNameBuffer, FwSizeType bufferSize) override;
    void close() override;

  private:
    static constexpr FwIndexType INVALID_SLOT = -1;
    //! Index into the statically allocated lfs_dir_t pool
    FwIndexType m_slot{INVALID_SLOT};
    Os::DirectoryHandle m_handle{};
};

}  // namespace LittleFsOsal
}  // namespace Baremetal
}  // namespace Os

#endif
