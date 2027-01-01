register_fprime_module(
    Os_Baremetal_LittleFs_Core
    SOURCES
        "${CMAKE_CURRENT_LIST_DIR}/LittleFs.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/third_party/littlefs/lfs.c"
        "${CMAKE_CURRENT_LIST_DIR}/third_party/littlefs/lfs_util.c"
    HEADERS
        "${CMAKE_CURRENT_LIST_DIR}/LittleFs.hpp"
        "${CMAKE_CURRENT_LIST_DIR}/NoMalloc.h"
        "${CMAKE_CURRENT_LIST_DIR}/third_party/littlefs/lfs.h"
        "${CMAKE_CURRENT_LIST_DIR}/third_party/littlefs/lfs_util.h"
    DEPENDS
        Fw_Types
)

target_compile_definitions(Os_Baremetal_LittleFs_Core PUBLIC LFS_NO_MALLOC)
target_compile_definitions(Os_Baremetal_LittleFs_Core PRIVATE
    LFS_DEFINES=fprime-baremetal/Os/Baremetal/LittleFs/NoMalloc.h
    LFS_NO_ASSERT
)

add_fprime_subdirectory("${CMAKE_CURRENT_LIST_DIR}/Osal")

register_fprime_ut(
    LittleFsCoreTest
    SOURCES
        "${CMAKE_CURRENT_LIST_DIR}/test/ut/LittleFsTest.cpp"
    DEPENDS
        Os_Baremetal_LittleFs_Core
)
