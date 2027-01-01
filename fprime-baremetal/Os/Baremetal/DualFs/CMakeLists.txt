####
# MicroFs (RAM) + littlefs (flash) Os::File, Os::FileSystem and Os::Directory, routed by path
####

# The single-filesystem implementations compile these sources into their own implementation modules. This library
# provides the same delegates to the router, which links both backends at once.
register_fprime_module(
    Os_Baremetal_DualFs_Delegates
    SOURCES
        "${CMAKE_CURRENT_LIST_DIR}/../File.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../FileSystem.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../Directory.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../LittleFs/Osal/File.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../LittleFs/Osal/FileSystem.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../LittleFs/Osal/Directory.cpp"
    HEADERS
        "${CMAKE_CURRENT_LIST_DIR}/Route.hpp"
    DEPENDS
        Os_Baremetal_Shared
        Os_Baremetal_MicroFs
        Os_Baremetal_LittleFs_Core
)

register_os_implementation("File;FileSystem;Directory" Baremetal_DualFs Os_Baremetal_DualFs_Delegates)

get_property(BAREMETAL_CHOSEN_IMPLEMENTATIONS GLOBAL PROPERTY FPRIME_BASE_CHOSEN_IMPLEMENTATIONS)
if ("Os_File_Baremetal_DualFs" IN_LIST BAREMETAL_CHOSEN_IMPLEMENTATIONS)
    register_fprime_ut(
        DualFsTest
        SOURCES
            "${CMAKE_CURRENT_LIST_DIR}/test/ut/DualFsTest.cpp"
        DEPENDS
            Os
            Fw_Types
    )
endif()
