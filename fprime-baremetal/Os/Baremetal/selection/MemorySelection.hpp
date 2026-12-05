// ======================================================================
// \title fprime-baremetal/Os/Baremetal/selection/MemorySelection.hpp
// \brief selects the baremetal implementation of Os::Memory; placed at config/MemorySelection.hpp when chosen
// ======================================================================
#ifndef CONFIG_MEMORYSELECTION_HPP
#define CONFIG_MEMORYSELECTION_HPP

#include <fprime-baremetal/Os/Baremetal/Memory.hpp>

namespace Os {
namespace Selected {
using Memory = Baremetal::BaremetalMemory;
}  // namespace Selected
}  // namespace Os

#endif  // CONFIG_MEMORYSELECTION_HPP
