#include <fprime-baremetal/Os/Baremetal/LittleFs/LittleFs.hpp>

#include <cstdint>
#include <limits>

namespace {

bool validBuffer(const Os::Baremetal::LittleFs::Buffer& buffer, lfs_size_t required) {
    if (buffer.data == nullptr || buffer.size < required) {
        return false;
    }
    // Integer addresses permit checking caller-provided ranges for overlap.
    const auto address = reinterpret_cast<std::uintptr_t>(buffer.data);
    return address <= std::numeric_limits<std::uintptr_t>::max() - required;
}

bool overlaps(const Os::Baremetal::LittleFs::Buffer& first,
              lfs_size_t firstSize,
              const Os::Baremetal::LittleFs::Buffer& second,
              lfs_size_t secondSize) {
    // validBuffer has already checked that both ends are representable.
    const auto firstAddress = reinterpret_cast<std::uintptr_t>(first.data);
    const auto secondAddress = reinterpret_cast<std::uintptr_t>(second.data);
    return firstAddress < secondAddress + secondSize && secondAddress < firstAddress + firstSize;
}

int deviceResult(int result) {
    return result > 0 ? LFS_ERR_IO : result;
}

}  // namespace

namespace Os {
namespace Baremetal {
namespace LittleFs {

int FileSystem::configure(BlockDevice& device, const Geometry& geometry, const Buffers& buffers) {
    if (this->m_mounted || geometry.readSize == 0 || geometry.programSize == 0 || geometry.cacheSize == 0 ||
        geometry.blockSize < 128 || geometry.blockCount < 2 || geometry.lookaheadSize == 0 ||
        geometry.blockCycles == 0 || geometry.blockCycles < -1 ||
        geometry.blockCycles == std::numeric_limits<int32_t>::max()) {
        return LFS_ERR_INVAL;
    }
    if (geometry.cacheSize % geometry.readSize != 0 || geometry.cacheSize % geometry.programSize != 0 ||
        geometry.blockSize % geometry.cacheSize != 0) {
        return LFS_ERR_INVAL;
    }
    if (!validBuffer(buffers.read, geometry.cacheSize) || !validBuffer(buffers.program, geometry.cacheSize) ||
        !validBuffer(buffers.lookahead, geometry.lookaheadSize) ||
        overlaps(buffers.read, geometry.cacheSize, buffers.program, geometry.cacheSize) ||
        overlaps(buffers.read, geometry.cacheSize, buffers.lookahead, geometry.lookaheadSize) ||
        overlaps(buffers.program, geometry.cacheSize, buffers.lookahead, geometry.lookaheadSize)) {
        return LFS_ERR_INVAL;
    }

    this->m_device = &device;
    this->m_config = {};
    this->m_config.context = &device;
    this->m_config.read = &FileSystem::readCallback;
    this->m_config.prog = &FileSystem::programCallback;
    this->m_config.erase = &FileSystem::eraseCallback;
    this->m_config.sync = &FileSystem::syncCallback;
    this->m_config.read_size = geometry.readSize;
    this->m_config.prog_size = geometry.programSize;
    this->m_config.block_size = geometry.blockSize;
    this->m_config.block_count = geometry.blockCount;
    this->m_config.cache_size = geometry.cacheSize;
    this->m_config.lookahead_size = geometry.lookaheadSize;
    this->m_config.block_cycles = geometry.blockCycles;
    this->m_config.read_buffer = buffers.read.data;
    this->m_config.prog_buffer = buffers.program.data;
    this->m_config.lookahead_buffer = buffers.lookahead.data;
    return LFS_ERR_OK;
}

int FileSystem::mount() {
    if (this->m_device == nullptr || this->m_mounted) {
        return LFS_ERR_INVAL;
    }
    const int result = lfs_mount(&this->m_filesystem, &this->m_config);
    this->m_mounted = (result == LFS_ERR_OK);
    return result;
}

int FileSystem::format() {
    if (this->m_device == nullptr || this->m_mounted) {
        return LFS_ERR_INVAL;
    }
    return lfs_format(&this->m_filesystem, &this->m_config);
}

int FileSystem::unmount() {
    if (!this->m_mounted || this->hasOpenHandles()) {
        return LFS_ERR_INVAL;
    }
    const int result = lfs_unmount(&this->m_filesystem);
    if (result == LFS_ERR_OK) {
        this->m_mounted = false;
    }
    return result;
}

bool FileSystem::hasOpenHandles() const {
    return this->m_mounted && this->m_filesystem.mlist != nullptr;
}

lfs_t* FileSystem::getHandle() {
    return this->m_mounted ? &this->m_filesystem : nullptr;
}

bool FileSystem::validRange(const lfs_config& config,
                            lfs_block_t block,
                            lfs_off_t offset,
                            lfs_size_t size,
                            lfs_size_t alignment) {
    return block < config.block_count && offset <= config.block_size && size <= config.block_size - offset &&
           alignment != 0 && offset % alignment == 0 && size % alignment == 0;
}

int FileSystem::readCallback(const lfs_config* config,
                             lfs_block_t block,
                             lfs_off_t offset,
                             void* buffer,
                             lfs_size_t size) {
    if (config == nullptr || config->context == nullptr || buffer == nullptr ||
        !validRange(*config, block, offset, size, config->read_size)) {
        return LFS_ERR_INVAL;
    }
    auto* const device = static_cast<BlockDevice*>(config->context);
    return deviceResult(device->read(block, offset, buffer, size));
}

int FileSystem::programCallback(const lfs_config* config,
                                lfs_block_t block,
                                lfs_off_t offset,
                                const void* buffer,
                                lfs_size_t size) {
    if (config == nullptr || config->context == nullptr || buffer == nullptr ||
        !validRange(*config, block, offset, size, config->prog_size)) {
        return LFS_ERR_INVAL;
    }
    auto* const device = static_cast<BlockDevice*>(config->context);
    return deviceResult(device->program(block, offset, buffer, size));
}

int FileSystem::eraseCallback(const lfs_config* config, lfs_block_t block) {
    if (config == nullptr || config->context == nullptr || block >= config->block_count) {
        return LFS_ERR_INVAL;
    }
    auto* const device = static_cast<BlockDevice*>(config->context);
    return deviceResult(device->erase(block));
}

int FileSystem::syncCallback(const lfs_config* config) {
    if (config == nullptr || config->context == nullptr) {
        return LFS_ERR_INVAL;
    }
    auto* const device = static_cast<BlockDevice*>(config->context);
    return deviceResult(device->sync());
}

}  // namespace LittleFs
}  // namespace Baremetal
}  // namespace Os
