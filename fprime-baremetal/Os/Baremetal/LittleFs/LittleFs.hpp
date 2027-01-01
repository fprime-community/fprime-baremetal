// ======================================================================
// Board-independent littlefs mount and block-device interface.
// ======================================================================
#ifndef OS_BAREMETAL_LITTLEFS_HPP
#define OS_BAREMETAL_LITTLEFS_HPP

#ifdef LFS_CONFIG
#error "The bare-metal littlefs backend does not support a custom LFS_CONFIG"
#endif

#include <fprime-baremetal/Os/Baremetal/LittleFs/third_party/littlefs/lfs.h>

namespace Os {
namespace Baremetal {
namespace LittleFs {

//! The device, its buffers, and this object must outlive a mounted filesystem.
class BlockDevice {
  public:
    virtual ~BlockDevice() = default;

    //! Return zero on success or a negative littlefs error.
    virtual int read(lfs_block_t block, lfs_off_t offset, void* buffer, lfs_size_t size) = 0;
    virtual int program(lfs_block_t block, lfs_off_t offset, const void* buffer, lfs_size_t size) = 0;
    virtual int erase(lfs_block_t block) = 0;
    virtual int sync() = 0;
};

struct Geometry {
    lfs_size_t readSize{0};
    lfs_size_t programSize{0};
    lfs_size_t blockSize{0};
    lfs_size_t blockCount{0};
    lfs_size_t cacheSize{0};
    lfs_size_t lookaheadSize{0};
    int32_t blockCycles{0};
};

struct Buffer {
    void* data{nullptr};
    lfs_size_t size{0};
};

struct Buffers {
    Buffer read;
    Buffer program;
    Buffer lookahead;
};

//! Not reentrant. Callers must serialize all operations on the filesystem.
class FileSystem final {
  public:
    FileSystem() = default;
    FileSystem(const FileSystem&) = delete;
    FileSystem& operator=(const FileSystem&) = delete;

    //! Configure an unmounted filesystem. Buffers must not overlap.
    int configure(BlockDevice& device, const Geometry& geometry, const Buffers& buffers);

    //! Mount never formats the device.
    int mount();

    //! Destructive: call only after explicitly authorizing device formatting.
    int format();

    //! Returns LFS_ERR_INVAL unless mounted with all files and directories closed.
    int unmount();

    //! Reports whether mounted filesystem files or directories are open.
    bool hasOpenHandles() const;

    //! Returns nullptr unless mounted. The handle must not outlive this object.
    lfs_t* getHandle();

  private:
    static int readCallback(const lfs_config* config,
                            lfs_block_t block,
                            lfs_off_t offset,
                            void* buffer,
                            lfs_size_t size);
    static int programCallback(const lfs_config* config,
                               lfs_block_t block,
                               lfs_off_t offset,
                               const void* buffer,
                               lfs_size_t size);
    static int eraseCallback(const lfs_config* config, lfs_block_t block);
    static int syncCallback(const lfs_config* config);
    static bool validRange(const lfs_config& config,
                           lfs_block_t block,
                           lfs_off_t offset,
                           lfs_size_t size,
                           lfs_size_t alignment);

    lfs_t m_filesystem{};
    lfs_config m_config{};
    BlockDevice* m_device = nullptr;
    bool m_mounted = false;
};

}  // namespace LittleFs
}  // namespace Baremetal
}  // namespace Os

#endif
