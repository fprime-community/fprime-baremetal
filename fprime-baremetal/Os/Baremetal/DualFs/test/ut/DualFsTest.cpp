#include <gtest/gtest.h>

#include <Fw/Types/MallocAllocator.hpp>
#include <Os/Directory.hpp>
#include <Os/File.hpp>
#include <Os/FileSystem.hpp>
#include <fprime-baremetal/Os/Baremetal/LittleFs/LittleFs.hpp>
#include <fprime-baremetal/Os/Baremetal/LittleFs/Osal/LittleFsContext.hpp>
#include <fprime-baremetal/Os/Baremetal/MicroFs/MicroFs.hpp>

#include <algorithm>
#include <array>
#include <cstring>

namespace {

constexpr lfs_size_t BLOCK_SIZE = 4096;
constexpr lfs_size_t BLOCK_COUNT = 16;
constexpr lfs_size_t CACHE_SIZE = 256;
constexpr lfs_size_t LOOKAHEAD_SIZE = 16;

class SimulatedNor final : public Os::Baremetal::LittleFs::BlockDevice {
  public:
    int read(lfs_block_t block, lfs_off_t offset, void* buffer, lfs_size_t size) override {
        std::memcpy(buffer, &this->storage[block * BLOCK_SIZE + offset], size);
        return LFS_ERR_OK;
    }
    int program(lfs_block_t block, lfs_off_t offset, const void* buffer, lfs_size_t size) override {
        std::memcpy(&this->storage[block * BLOCK_SIZE + offset], buffer, size);
        return LFS_ERR_OK;
    }
    int erase(lfs_block_t block) override {
        std::fill_n(&this->storage[block * BLOCK_SIZE], BLOCK_SIZE, 0xff);
        this->eraseCount++;
        return LFS_ERR_OK;
    }
    int sync() override { return LFS_ERR_OK; }

    std::array<uint8_t, BLOCK_SIZE * BLOCK_COUNT> storage{};
    unsigned eraseCount = 0;
};

class DualFsTest : public ::testing::Test {
  protected:
    static void SetUpTestSuite() {
        ASSERT_EQ(Os::Baremetal::MicroFs::registerAlias("/ram/param.db", "/bin0/file0"), Os::Baremetal::MicroFs::VALID);
    }

    void SetUp() override {
        Os::Baremetal::MicroFs::MicroFsConfig config{};
        Os::Baremetal::MicroFs::MicroFsSetCfgBins(config, 1);
        Os::Baremetal::MicroFs::MicroFsAddBin(config, 0, 128, 1);
        Os::Baremetal::MicroFs::MicroFsInit(config, 0, this->allocator);
        ASSERT_EQ(this->flash.configure(this->device, this->geometry, this->buffers), LFS_ERR_OK);
        ASSERT_EQ(this->flash.format(), LFS_ERR_OK);
        ASSERT_EQ(this->flash.mount(), LFS_ERR_OK);
        Os::Baremetal::LittleFsOsal::configure(this->flash);
    }

    void TearDown() override {
        if (this->flash.getHandle() != nullptr) {
            EXPECT_EQ(this->flash.unmount(), LFS_ERR_OK);
        }
        Os::Baremetal::MicroFs::MicroFsCleanup(0, this->allocator);
    }

    static void writeFile(const char* path, const char* text) {
        Os::File file;
        ASSERT_EQ(file.open(path, Os::File::OPEN_CREATE, Os::File::OVERWRITE), Os::File::OP_OK) << path;
        FwSizeType size = static_cast<FwSizeType>(std::strlen(text));
        ASSERT_EQ(file.write(reinterpret_cast<const U8*>(text), size), Os::File::OP_OK);
    }

    static void expectContents(const char* path, const char* text) {
        Os::File file;
        ASSERT_EQ(file.open(path, Os::File::OPEN_READ), Os::File::OP_OK) << path;
        std::array<U8, 64> data{};
        FwSizeType size = data.size();
        ASSERT_EQ(file.read(data.data(), size), Os::File::OP_OK);
        ASSERT_EQ(size, static_cast<FwSizeType>(std::strlen(text)));
        EXPECT_EQ(std::memcmp(data.data(), text, size), 0);
    }

    bool inFlash(const char* path) {
        lfs_info info{};
        return lfs_stat(this->flash.getHandle(), path, &info) == LFS_ERR_OK;
    }

    Fw::MallocAllocator allocator;
    Os::Baremetal::LittleFs::Geometry geometry{16, 16, BLOCK_SIZE, BLOCK_COUNT, CACHE_SIZE, LOOKAHEAD_SIZE, 500};
    std::array<uint8_t, CACHE_SIZE> readCache{};
    std::array<uint8_t, CACHE_SIZE> programCache{};
    std::array<uint8_t, LOOKAHEAD_SIZE> lookahead{};
    Os::Baremetal::LittleFs::Buffers buffers{{readCache.data(), readCache.size()},
                                             {programCache.data(), programCache.size()},
                                             {lookahead.data(), lookahead.size()}};
    SimulatedNor device;
    Os::Baremetal::LittleFs::FileSystem flash;
};

TEST_F(DualFsTest, RoutesRamAndFlashPaths) {
    ASSERT_EQ(Os::FileSystem::createDirectory("/flash/science"), Os::FileSystem::OP_OK);
    writeFile("/ram/param.db", "ram");
    writeFile("/flash/science/day1.dat", "flash");

    expectContents("/ram/param.db", "ram");
    expectContents("/science/day1.dat", "flash");
    EXPECT_TRUE(this->inFlash("/science/day1.dat"));
    EXPECT_FALSE(this->inFlash("/ram"));
    EXPECT_FALSE(this->inFlash("/flash"));
}

TEST_F(DualFsTest, RamWorksWithoutFlash) {
    ASSERT_EQ(this->flash.unmount(), LFS_ERR_OK);
    writeFile("/ram/param.db", "ram");
    expectContents("/ram/param.db", "ram");
    Os::File file;
    EXPECT_EQ(file.open("/flash/x", Os::File::OPEN_CREATE, Os::File::OVERWRITE), Os::File::OTHER_ERROR);
}

TEST_F(DualFsTest, MovesAcrossBackends) {
    writeFile("/ram/param.db", "params");
    EXPECT_EQ(Os::FileSystem::rename("/ram/param.db", "/flash/copy"), Os::FileSystem::EXDEV_ERROR);
    ASSERT_EQ(Os::FileSystem::moveFile("/ram/param.db", "/flash/copy"), Os::FileSystem::OP_OK);
    expectContents("/copy", "params");
    // MicroFs reports an existing path type for every configured slot, so check removal by opening
    Os::File removed;
    EXPECT_EQ(removed.open("/ram/param.db", Os::File::OPEN_READ), Os::File::DOESNT_EXIST);
}

TEST_F(DualFsTest, SmallWritesDoNotEraseABlockEach) {
    constexpr unsigned CHUNKS = 64;
    std::array<U8, 64> chunk{};
    Os::File file;
    ASSERT_EQ(file.open("/log", Os::File::OPEN_CREATE, Os::File::OVERWRITE), Os::File::OP_OK);
    const unsigned erasedBefore = this->device.eraseCount;
    for (unsigned i = 0; i < CHUNKS; i++) {
        FwSizeType size = chunk.size();
        ASSERT_EQ(file.write(chunk.data(), size, Os::File::NO_WAIT), Os::File::OP_OK);
    }
    ASSERT_EQ(file.flush(), Os::File::OP_OK);
    EXPECT_LT(this->device.eraseCount - erasedBefore, 8U);
}

TEST_F(DualFsTest, SyncWriteModeIsDurableWithoutClose) {
    Os::File file;
    ASSERT_EQ(file.open("/sync", Os::File::OPEN_SYNC_WRITE), Os::File::OP_OK);
    const U8 byte = 0x42;
    FwSizeType size = 1;
    ASSERT_EQ(file.write(&byte, size), Os::File::OP_OK);
    FwSizeType onFlash = 0;
    ASSERT_EQ(Os::FileSystem::getFileSize("/sync", onFlash), Os::FileSystem::OP_OK);
    EXPECT_EQ(onFlash, 1U);
}

TEST_F(DualFsTest, FreeSpaceIsReportedForFlashButNotRoot) {
    FwSizeType total = 0;
    FwSizeType free = 0;
    EXPECT_EQ(Os::FileSystem::getFreeSpace("/", total, free), Os::FileSystem::NOT_SUPPORTED);
    ASSERT_EQ(Os::FileSystem::getFreeSpace("/flash", total, free), Os::FileSystem::OP_OK);
    EXPECT_EQ(total, static_cast<FwSizeType>(BLOCK_SIZE * BLOCK_COUNT));
    EXPECT_GT(free, 0U);
    EXPECT_LT(free, total);
}

TEST_F(DualFsTest, FlashDirectoryListingSkipsDotEntries) {
    ASSERT_EQ(Os::FileSystem::createDirectory("/flash/logs"), Os::FileSystem::OP_OK);
    writeFile("/logs/a", "1");

    Os::Directory directory;
    ASSERT_EQ(directory.open("/flash/logs", Os::Directory::READ), Os::Directory::OP_OK);
    std::array<char, 32> name{};
    ASSERT_EQ(directory.read(name.data(), name.size()), Os::Directory::OP_OK);
    EXPECT_STREQ(name.data(), "a");
    EXPECT_EQ(directory.read(name.data(), name.size()), Os::Directory::NO_MORE_FILES);
}

TEST_F(DualFsTest, RejectsRelativeFlashPaths) {
    Os::File file;
    EXPECT_EQ(file.open("relative.bin", Os::File::OPEN_CREATE, Os::File::OVERWRITE), Os::File::INVALID_ARGUMENT);
    Os::Directory directory;
    EXPECT_EQ(directory.open("relative-dir", Os::Directory::READ), Os::Directory::OTHER_ERROR);
}

TEST_F(DualFsTest, RejectsOpeningWhileDirectoryIsOpen) {
    ASSERT_EQ(Os::FileSystem::createDirectory("/flash/logs"), Os::FileSystem::OP_OK);
    Os::Directory directory;
    ASSERT_EQ(directory.open("/flash/logs", Os::Directory::READ), Os::Directory::OP_OK);
    EXPECT_EQ(directory.open("/ram", Os::Directory::READ), Os::Directory::BAD_DESCRIPTOR);
    directory.close();
    EXPECT_EQ(directory.open("/flash/logs", Os::Directory::READ), Os::Directory::OP_OK);
}

TEST_F(DualFsTest, CopyOfCreateHandleDoesNotTruncate) {
    Os::File source;
    ASSERT_EQ(source.open("/flash/original", Os::File::OPEN_CREATE, Os::File::OVERWRITE), Os::File::OP_OK);
    const U8 first = 0x31;
    FwSizeType size = 1;
    ASSERT_EQ(source.write(&first, size), Os::File::OP_OK);

    Os::File copy(source);
    FwSizeType copyPosition = 0;
    ASSERT_EQ(copy.position(copyPosition), Os::File::OP_OK);
    EXPECT_EQ(copyPosition, 1U);
    copy.close();
    source.close();

    Os::File reopened;
    ASSERT_EQ(reopened.open("/flash/original", Os::File::OPEN_READ), Os::File::OP_OK);
    U8 actual = 0;
    size = 1;
    ASSERT_EQ(reopened.read(&actual, size), Os::File::OP_OK);
    EXPECT_EQ(actual, first);
}

}  // namespace

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
