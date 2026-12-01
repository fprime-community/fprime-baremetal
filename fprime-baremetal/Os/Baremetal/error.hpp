// ======================================================================
// \title Os/Baremetal/error.hpp
// \brief header for baremetal errno conversion
// ======================================================================
#ifndef OS_BAREMETAL_ERRNO_HPP
#define OS_BAREMETAL_ERRNO_HPP
#include "Os/Interfaces/DirectoryInterface.hpp"
#include "Os/Interfaces/FileInterface.hpp"
#include "Os/Interfaces/FileSystemInterface.hpp"
#include "Os/Interfaces/RawTimeInterface.hpp"
#include "Os/Interfaces/TaskInterface.hpp"

namespace Os {
namespace Baremetal {

//! Convert an errno representation of an error to the Os::FileInterface::Status representation.
//! \param errno_input: errno representation of the error
//! \return: Os::FileInterface::Status representation of the error
//!
Os::FileInterface::Status errno_to_file_status(int errno_input);

//! Convert an errno representation of an error to the Os::FileSystemInterface::Status representation.
//! \param errno_input: errno representation of the error
//! \return: Os::FileSystemInterface::Status representation of the error
//!
Os::FileSystemInterface::Status errno_to_filesystem_status(int errno_input);

//! Convert an errno representation of an error to the Os::FileSystemInterface::Status representation.
//! \param errno_input: errno representation of the error
//! \return: Os::DirectoryInterface::Status representation of the error
//!
Os::DirectoryInterface::Status errno_to_directory_status(int errno_input);

//! Convert an errno representation of an error to the Os::RawTimeInterface::Status representation.
//! \param errno_input: errno representation of the error
//! \return: Os::RawTimeInterface::Status representation of the error
//!
Os::RawTimeInterface::Status errno_to_rawtime_status(int errno_input);

//! Convert an baremetal task representation of an error to the Os::TaskInterface::Status representation.
//! \param baremetal_status: errno representation of the error
//! \return: Os::TaskInterface::Status representation of the error
//!
Os::TaskInterface::Status baremetal_status_to_task_status(int baremetal_status);

}  // namespace Baremetal
}  // namespace Os
#endif
