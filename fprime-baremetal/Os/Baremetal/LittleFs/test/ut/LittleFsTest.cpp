#include <gtest/gtest.h>
#include <fprime-baremetal/Os/Baremetal/LittleFs/LittleFs.hpp>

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
    SimulatedNor() { this->storage.fill(0xff); }

    int read(lfs_block_t block, lfs_off_t offset, void* buffer, lfs_size_t size) override {
        if (this->readError != 0) {
            return this->readError;
        }
        std::memcpy(buffer, this->storage.data() + block * BLOCK_SIZE + offset, size);
        return LFS_ERR_OK;
    }

    int program(lfs_block_t block, lfs_off_t offset, const void* buffer, lfs_size_t size) override {
        const auto* source = static_cast<const uint8_t*>(buffer);
        auto* destination = this->storage.data() + block * BLOCK_SIZE + offset;
        for (lfs_size_t i = 0; i < size; ++i) {
            if ((destination[i] & source[i]) != source[i]) {
                return LFS_ERR_CORRUPT;
            }
        }
        for (lfs_size_t i = 0; i < size; ++i) {
            destination[i] &= source[i];
        }
        ++this->programCount;
        return LFS_ERR_OK;
    }

    int erase(lfs_block_t block) override {
        std::fill_n(this->storage.data() + block * BLOCK_SIZE, BLOCK_SIZE, 0xff);
        ++this->eraseCount;
        return LFS_ERR_OK;
    }

    int sync() override { return this->syncError; }

    std::array<uint8_t, BLOCK_SIZE * BLOCK_COUNT> storage{};
    unsigned programCount = 0;
    unsigned eraseCount = 0;
    int readError = 0;
    int syncError = 0;
};

class LittleFsTest : public ::testing::Test {
  protected:
    Os::Baremetal::LittleFs::Geometry geometry{16, 16, BLOCK_SIZE, BLOCK_COUNT, CACHE_SIZE, LOOKAHEAD_SIZE, 500};
    std::array<uint8_t, CACHE_SIZE> readCache{};
    std::array<uint8_t, CACHE_SIZE> programCache{};
    std::array<uint8_t, LOOKAHEAD_SIZE> lookahead{};
    Os::Baremetal::LittleFs::Buffers buffers{{readCache.data(), readCache.size()},
                                             {programCache.data(), programCache.size()},
                                             {lookahead.data(), lookahead.size()}};
    SimulatedNor device;
    Os::Baremetal::LittleFs::FileSystem filesystem;
};

TEST_F(LittleFsTest, BlankMountDoesNotFormat) {
    ASSERT_EQ(filesystem.configure(device, geometry, buffers), LFS_ERR_OK);
    EXPECT_EQ(filesystem.mount(), LFS_ERR_CORRUPT);
    EXPECT_EQ(filesystem.getHandle(), nullptr);
    EXPECT_EQ(device.eraseCount, 0U);
    EXPECT_EQ(device.programCount, 0U);
}

TEST_F(LittleFsTest, ExplicitFormatAndRemountPreserveFile) {
    ASSERT_EQ(filesystem.configure(device, geometry, buffers), LFS_ERR_OK);
    ASSERT_EQ(filesystem.format(), LFS_ERR_OK);
    ASSERT_EQ(filesystem.mount(), LFS_ERR_OK);
    EXPECT_EQ(filesystem.format(), LFS_ERR_INVAL);

    std::array<uint8_t, CACHE_SIZE> fileCache{};
    lfs_file_config fileConfig{};
    fileConfig.buffer = fileCache.data();
    lfs_file_t file{};
    constexpr char payload[] = "persistent data";
    ASSERT_EQ(lfs_file_opencfg(filesystem.getHandle(), &file, "/test", LFS_O_WRONLY | LFS_O_CREAT, &fileConfig),
              LFS_ERR_OK);
    ASSERT_EQ(lfs_file_write(filesystem.getHandle(), &file, payload, sizeof(payload)), sizeof(payload));
    ASSERT_EQ(lfs_file_sync(filesystem.getHandle(), &file), LFS_ERR_OK);
    ASSERT_EQ(lfs_file_close(filesystem.getHandle(), &file), LFS_ERR_OK);
    ASSERT_EQ(filesystem.unmount(), LFS_ERR_OK);
    ASSERT_EQ(filesystem.mount(), LFS_ERR_OK);

    ASSERT_EQ(lfs_file_opencfg(filesystem.getHandle(), &file, "/test", LFS_O_RDONLY, &fileConfig), LFS_ERR_OK);
    char actual[sizeof(payload)]{};
    EXPECT_EQ(lfs_file_read(filesystem.getHandle(), &file, actual, sizeof(actual)), sizeof(actual));
    EXPECT_STREQ(actual, payload);
    EXPECT_EQ(lfs_file_close(filesystem.getHandle(), &file), LFS_ERR_OK);
    EXPECT_EQ(filesystem.unmount(), LFS_ERR_OK);
}

TEST_F(LittleFsTest, RejectsInvalidGeometryAndBuffers) {
    auto invalid = geometry;
    invalid.programSize = 0;
    EXPECT_EQ(filesystem.configure(device, invalid, buffers), LFS_ERR_INVAL);
    invalid = geometry;
    invalid.blockSize = 127;
    EXPECT_EQ(filesystem.configure(device, invalid, buffers), LFS_ERR_INVAL);
    invalid = geometry;
    invalid.cacheSize = 96;
    EXPECT_EQ(filesystem.configure(device, invalid, buffers), LFS_ERR_INVAL);
    auto overlapping = buffers;
    overlapping.program = overlapping.read;
    EXPECT_EQ(filesystem.configure(device, geometry, overlapping), LFS_ERR_INVAL);
    auto tooSmall = buffers;
    tooSmall.lookahead.size = LOOKAHEAD_SIZE - 1;
    EXPECT_EQ(filesystem.configure(device, geometry, tooSmall), LFS_ERR_INVAL);
    EXPECT_EQ(filesystem.mount(), LFS_ERR_INVAL);
}

TEST_F(LittleFsTest, FileOpenRequiresCallerSuppliedCache) {
    ASSERT_EQ(filesystem.configure(device, geometry, buffers), LFS_ERR_OK);
    ASSERT_EQ(filesystem.format(), LFS_ERR_OK);
    ASSERT_EQ(filesystem.mount(), LFS_ERR_OK);
    std::array<uint8_t, CACHE_SIZE> cache{};
    lfs_file_config config{};
    config.buffer = cache.data();
    lfs_file_t file{};
    ASSERT_EQ(lfs_file_opencfg(filesystem.getHandle(), &file, "/test", LFS_O_CREAT | LFS_O_WRONLY, &config),
              LFS_ERR_OK);
    ASSERT_EQ(lfs_file_close(filesystem.getHandle(), &file), LFS_ERR_OK);
    config.buffer = nullptr;
    EXPECT_EQ(lfs_file_opencfg(filesystem.getHandle(), &file, "/test", LFS_O_RDONLY, &config), LFS_ERR_NOMEM);
    EXPECT_EQ(filesystem.unmount(), LFS_ERR_OK);
}

TEST_F(LittleFsTest, RejectsUnmountWithOpenFile) {
    ASSERT_EQ(filesystem.configure(device, geometry, buffers), LFS_ERR_OK);
    ASSERT_EQ(filesystem.format(), LFS_ERR_OK);
    ASSERT_EQ(filesystem.mount(), LFS_ERR_OK);

    std::array<uint8_t, CACHE_SIZE> cache{};
    lfs_file_config config{};
    config.buffer = cache.data();
    lfs_file_t file{};
    ASSERT_EQ(lfs_file_opencfg(filesystem.getHandle(), &file, "/test", LFS_O_CREAT | LFS_O_WRONLY, &config),
              LFS_ERR_OK);
    lfs_dir_t directory{};
    ASSERT_EQ(lfs_dir_open(filesystem.getHandle(), &directory, "/"), LFS_ERR_OK);

    EXPECT_TRUE(filesystem.hasOpenHandles());
    ASSERT_EQ(filesystem.unmount(), LFS_ERR_INVAL);
    ASSERT_NE(filesystem.getHandle(), nullptr);
    ASSERT_EQ(lfs_file_close(filesystem.getHandle(), &file), LFS_ERR_OK);
    EXPECT_TRUE(filesystem.hasOpenHandles());
    ASSERT_EQ(filesystem.unmount(), LFS_ERR_INVAL);
    ASSERT_EQ(lfs_dir_close(filesystem.getHandle(), &directory), LFS_ERR_OK);
    EXPECT_FALSE(filesystem.hasOpenHandles());
    EXPECT_EQ(filesystem.unmount(), LFS_ERR_OK);
}

TEST_F(LittleFsTest, RejectsUnmountWithOpenDirectory) {
    ASSERT_EQ(filesystem.configure(device, geometry, buffers), LFS_ERR_OK);
    ASSERT_EQ(filesystem.format(), LFS_ERR_OK);
    ASSERT_EQ(filesystem.mount(), LFS_ERR_OK);

    lfs_dir_t directory{};
    ASSERT_EQ(lfs_dir_open(filesystem.getHandle(), &directory, "/"), LFS_ERR_OK);

    EXPECT_TRUE(filesystem.hasOpenHandles());
    ASSERT_EQ(filesystem.unmount(), LFS_ERR_INVAL);
    ASSERT_NE(filesystem.getHandle(), nullptr);
    ASSERT_EQ(lfs_dir_close(filesystem.getHandle(), &directory), LFS_ERR_OK);
    EXPECT_FALSE(filesystem.hasOpenHandles());
    EXPECT_EQ(filesystem.unmount(), LFS_ERR_OK);
}

TEST_F(LittleFsTest, PropagatesDeviceFailuresAndRejectsBadRanges) {
    ASSERT_EQ(filesystem.configure(device, geometry, buffers), LFS_ERR_OK);
    device.readError = LFS_ERR_IO;
    EXPECT_EQ(filesystem.mount(), LFS_ERR_IO);
    EXPECT_EQ(device.eraseCount, 0U);
    device.readError = 0;
    ASSERT_EQ(filesystem.format(), LFS_ERR_OK);
    ASSERT_EQ(filesystem.mount(), LFS_ERR_OK);
    const lfs_config* config = filesystem.getHandle()->cfg;
    EXPECT_EQ(config->context, static_cast<Os::Baremetal::LittleFs::BlockDevice*>(&device));
    std::array<uint8_t, 16> data{};
    EXPECT_EQ(config->read(config, BLOCK_COUNT, 0, data.data(), data.size()), LFS_ERR_INVAL);
    EXPECT_EQ(config->prog(config, 0, BLOCK_SIZE - 8, data.data(), data.size()), LFS_ERR_INVAL);
    EXPECT_EQ(config->erase(config, BLOCK_COUNT), LFS_ERR_INVAL);
    device.syncError = LFS_ERR_IO;
    EXPECT_EQ(config->sync(config), LFS_ERR_IO);
    device.syncError = 0;
    EXPECT_EQ(filesystem.unmount(), LFS_ERR_OK);
}

}  // namespace

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
