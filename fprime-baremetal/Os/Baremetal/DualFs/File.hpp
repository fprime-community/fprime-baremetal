// ======================================================================
// \title fprime-baremetal/Os/Baremetal/DualFs/File.hpp
// \brief Os::File implementation routing to MicroFs or littlefs by path
// ======================================================================
#ifndef OS_BAREMETAL_DUALFS_FILE_HPP
#define OS_BAREMETAL_DUALFS_FILE_HPP

#include <Os/Interfaces/FileInterface.hpp>
#include <fprime-baremetal/Os/Baremetal/File.hpp>
#include <fprime-baremetal/Os/Baremetal/LittleFs/Osal/File.hpp>

namespace Os {
namespace Baremetal {
namespace DualFs {

class File final : public Os::FileInterface {
  public:
    File() = default;
    File(const File& other) = default;
    File& operator=(const File& other);
    ~File() override = default;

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
    //! Delegate of the currently open file; littlefs when closed, which reports NOT_OPENED
    Os::FileInterface& active();

    Os::Baremetal::File::BaremetalFile m_ram{};
    Os::Baremetal::LittleFsOsal::File m_flash{};
    bool m_useRam{false};
    bool m_open{false};
};

}  // namespace DualFs
}  // namespace Baremetal
}  // namespace Os

#endif
