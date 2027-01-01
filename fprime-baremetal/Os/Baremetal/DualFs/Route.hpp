// ======================================================================
// \title fprime-baremetal/Os/Baremetal/DualFs/Route.hpp
// \brief path routing between MicroFs (RAM) and littlefs (flash)
// ======================================================================
#ifndef OS_BAREMETAL_DUALFS_ROUTE_HPP
#define OS_BAREMETAL_DUALFS_ROUTE_HPP

#include <cstring>

namespace Os {
namespace Baremetal {
namespace DualFs {

//! Whether `path` is `prefix` itself or lies below it
inline bool hasPrefix(const char* path, const char* prefix) {
    const std::size_t length = std::strlen(prefix);
    return std::strncmp(path, prefix, length) == 0 && (path[length] == '/' || path[length] == '\0');
}

//! "/ram" paths are served by MicroFs. MicroFs only resolves registered aliases below this prefix.
inline bool isRamPath(const char* path) {
    return hasPrefix(path, "/ram");
}

//! Only absolute paths are accepted for flash routing. Relative names must not
//! silently become flash operations.
inline bool isSupportedPath(const char* path) {
    return path != nullptr && path[0] == '/';
}

//! "/flash" names the littlefs root; all other non-RAM paths are passed to littlefs unchanged
inline const char* flashPath(const char* path) {
    constexpr std::size_t FLASH_PREFIX_LENGTH = sizeof("/flash") - 1;
    if (hasPrefix(path, "/flash")) {
        return (path[FLASH_PREFIX_LENGTH] == '\0') ? "/" : &path[FLASH_PREFIX_LENGTH];
    }
    return path;
}

}  // namespace DualFs
}  // namespace Baremetal
}  // namespace Os

#endif
