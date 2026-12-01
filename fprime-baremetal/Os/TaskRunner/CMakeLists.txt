####
# F prime CMakeLists.txt:
#
# SOURCES: source files
# DEPENDS: module dependencies
#
####
# Fw/Time/TimeInterval.hpp is included by Os/Task.hpp
register_fprime_module(
    SOURCES
        "${CMAKE_CURRENT_LIST_DIR}/TaskRunner.cpp"
    DEPENDS
        Fw_Types
        Os
)

# Os::Task is selected at compile time for the whole build: the task runner only runs baremetal (cooperative) tasks,
# so its unit test is registered only in a build whose configuration chooses Os_Task_Baremetal
get_property(BAREMETAL_CHOSEN_IMPLEMENTATIONS GLOBAL PROPERTY FPRIME_BASE_CHOSEN_IMPLEMENTATIONS)
if ("Os_Task_Baremetal" IN_LIST BAREMETAL_CHOSEN_IMPLEMENTATIONS)
    register_fprime_ut(
        TaskRunnerTest
        SOURCES
            "${CMAKE_CURRENT_LIST_DIR}/test/ut/TaskRunnerTests.cpp"
        DEPENDS
            Os
            STest
            fprime-baremetal_Os_TaskRunner
    )
endif()
