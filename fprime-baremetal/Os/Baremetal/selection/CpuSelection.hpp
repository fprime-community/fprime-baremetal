// ======================================================================
// \title fprime-baremetal/Os/Baremetal/selection/CpuSelection.hpp
// \brief selects the baremetal implementation of Os::Cpu; placed at config/CpuSelection.hpp when chosen
// ======================================================================
#ifndef CONFIG_CPUSELECTION_HPP
#define CONFIG_CPUSELECTION_HPP

#include <fprime-baremetal/Os/Baremetal/Cpu.hpp>

namespace Os {
namespace Selected {
using Cpu = Baremetal::BaremetalCpu;
}  // namespace Selected
}  // namespace Os

#endif  // CONFIG_CPUSELECTION_HPP
