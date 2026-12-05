// ======================================================================
// \title fprime-baremetal/Os/Baremetal/selection/TaskSelection.hpp
// \brief selects the baremetal implementation of Os::Task; placed at config/TaskSelection.hpp when chosen
// ======================================================================
#ifndef CONFIG_TASKSELECTION_HPP
#define CONFIG_TASKSELECTION_HPP

#include <fprime-baremetal/Os/Baremetal/Task.hpp>

namespace Os {
namespace Selected {
using Task = Baremetal::BaremetalTask;
}  // namespace Selected
}  // namespace Os

#endif  // CONFIG_TASKSELECTION_HPP
