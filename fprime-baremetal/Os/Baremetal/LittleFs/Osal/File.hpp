#ifndef OS_BAREMETAL_LITTLEFS_FILE_HPP
#define OS_BAREMETAL_LITTLEFS_FILE_HPP

#include <fprime-baremetal/Os/Baremetal/LittleFs/third_party/littlefs/lfs.h>
#include <Os/Interfaces/FileInterface.hpp>

namespace Os {
namespace Baremetal {
namespace LittleFsOsal {

struct FileHandle final : public Os::FileHandle {
    FwIndexType slot{-1};
};

class File final : public Os::FileInterface {
  public:
    File() = default;
    File(const File& other);
    File& operator=(const File& other);
    ~File() override;

    Status open(const char* path, Mode mode, OverwriteType overwrite) override;
    void close() override;
    Status size(FwSizeType& size_result) override;
    Status position(FwSizeType& position_result) override;
    Status preallocate(FwSizeType offset, FwSizeType length) override;
    Status seek(FwSignedSizeType offset, SeekType seekType) override;
    Status flush() override;
    Status read(U8* buffer, FwSizeType& size, WaitType wait) override;
    Status write(const U8* buffer, FwSizeType& size, WaitType wait) override;
    Os::FileHandle* getHandle() override;

  private:
    static constexpr FwIndexType INVALID_SLOT = -1;
    FileHandle m_handle{};
};

}  // namespace LittleFsOsal
}  // namespace Baremetal
}  // namespace Os

#endif
