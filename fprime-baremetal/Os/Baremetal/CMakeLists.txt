####
# F prime CMakeLists.txt:
#
# SOURCE_FILES: combined list of source and autocoding files
# MOD_DEPS: (optional) module dependencies
#
####
add_custom_target("${FPRIME_CURRENT_MODULE}")

add_fprime_subdirectory("${CMAKE_CURRENT_LIST_DIR}/LittleFs")
add_fprime_subdirectory("${CMAKE_CURRENT_LIST_DIR}/DualFs")

# -----------------------------------------
## Shared Section
# -----------------------------------------

register_fprime_module(
    Os_Baremetal_Shared
    SOURCES
        "${CMAKE_CURRENT_LIST_DIR}/error.cpp"
    HEADERS
        "${CMAKE_CURRENT_LIST_DIR}/error.hpp"
    DEPENDS
        Fw_Types
        Os_RawTime
)

# Setup MicroFs
register_fprime_module(
    Os_Baremetal_MicroFs
    SOURCES
        "${CMAKE_CURRENT_LIST_DIR}/MicroFs/MicroFs.cpp"
    HEADERS
        "${CMAKE_CURRENT_LIST_DIR}/MicroFs/MicroFs.hpp"
    DEPENDS
        Fw_Types
        fprime-baremetal-config
)

# Set up Baremetal implementation
register_os_implementation("Cpu" Baremetal)
register_os_implementation("Memory" Baremetal)
register_os_implementation("Task" Baremetal fprime-baremetal_Os_TaskRunner)
register_os_implementation("File;FileSystem;Directory" Baremetal_MicroFs Os_Baremetal_Shared Os_Baremetal_MicroFs)

# Os::File, Os::FileSystem and Os::Directory are selected at compile time for the whole build: the MicroFs unit tests
# exercise them through Os, and are registered only in a build whose configuration chooses Os_File_Baremetal_MicroFs
get_property(BAREMETAL_CHOSEN_IMPLEMENTATIONS GLOBAL PROPERTY FPRIME_BASE_CHOSEN_IMPLEMENTATIONS)
if ("Os_File_Baremetal_MicroFs" IN_LIST BAREMETAL_CHOSEN_IMPLEMENTATIONS)
    # -----------------------------------------
    # MicroFs Full Test Section
    # -----------------------------------------

    register_fprime_ut(
        MicroFsFullTest
        SOURCES
            "${CMAKE_CURRENT_LIST_DIR}/MicroFs/test/ut/MicroFsTest.cpp"
            "${CMAKE_CURRENT_LIST_DIR}/MicroFs/test/ut/Tester.cpp"
            "${CMAKE_CURRENT_LIST_DIR}/MicroFs/test/ut/MyRules.cpp"
            "${CMAKE_CURRENT_LIST_DIR}/MicroFs/test/ut/SimFileSystem.cpp"
        DEPENDS
           Os
           STest
    )

    # -----------------------------------------
    # MicroFs File Test Section
    # -----------------------------------------

    register_fprime_ut(
        MicroFsFileTest
        SOURCES
            "${FPRIME_FRAMEWORK_PATH}/Os/test/ut/file/CommonTests.cpp"
            "${FPRIME_FRAMEWORK_PATH}/Os/test/ut/file/FileRules.cpp"
            "${CMAKE_CURRENT_LIST_DIR}/MicroFs/test/ut/MicroFsFileTests.cpp"
        DEPENDS
            Os
            Os_RawTime
            STest
            Os_Test_File_SyntheticFileSystem
    )
endif()
