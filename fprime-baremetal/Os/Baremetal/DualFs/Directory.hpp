// ======================================================================
// \title fprime-baremetal/Os/Baremetal/DualFs/Directory.hpp
// \brief Os::Directory implementation routing to MicroFs or littlefs by path
// ======================================================================
#ifndef OS_BAREMETAL_DUALFS_DIRECTORY_HPP
#define OS_BAREMETAL_DUALFS_DIRECTORY_HPP

#include <Os/Interfaces/DirectoryInterface.hpp>
#include <fprime-baremetal/Os/Baremetal/Directory.hpp>
#include <fprime-baremetal/Os/Baremetal/LittleFs/Osal/Directory.hpp>

namespace Os {
namespace Baremetal {
namespace DualFs {

class Directory final : public Os::DirectoryInterface {
  public:
    Directory() = default;
    Directory(const Directory&) = delete;
    Directory& operator=(const Directory&) = delete;
    ~Directory() override = default;

    Os::DirectoryHandle* getHandle() override;
    Status open(const char* path, OpenMode mode) override;
    Status rewind() override;
    Status read(char* fileNameBuffer, FwSizeType bufferSize) override;
    void close() override;

  private:
    Os::DirectoryInterface& active();

    Os::Baremetal::Directory::BaremetalDirectory m_ram{};
    Os::Baremetal::LittleFsOsal::Directory m_flash{};
    bool m_useRam{false};
    bool m_open{false};
};

}  // namespace DualFs
}  // namespace Baremetal
}  // namespace Os

#endif
