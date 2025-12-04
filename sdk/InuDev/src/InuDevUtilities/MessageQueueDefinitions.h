#ifndef __MESSAGEQUEUEDEFINITIONS_H__
#define __MESSAGEQUEUEDEFINITIONS_H__

#ifdef _WINDOWS
    #define BOOST_INTERPROCESS_WINDOWS
    #define BOOST_INTERPROCESS_USE_WINDOWS
#else
    #define BOOST_INTERPROCESS_USE_POSIX
#endif
#define BOOST_INTERPROCESS_ENABLE_TIMEOUT
#define BOOST_INTERPROCESS_ENABLE_TIMEOUT_WHEN_LOCKING
#define BOOST_INTERPROCESS_TIMEOUT_WHEN_LOCKING_DURATION_MS 30

//Fixed boost message_queue to use timed locks, in a scenario where one of the sides of the messge queue "dies" holding the lock

namespace boost {
    namespace interprocess {
        namespace ipcdetail {
            //Rounds "orig_size" by excess to round_to bytes
            template<class SizeType, class ST2>
            inline SizeType get_rounded_size(SizeType orig_size, ST2 round_to) {
                return ((orig_size-1)/round_to+1)*round_to;
            }
        }
    }
}

//The include order is important!!
//#include "BoostFix/wait_fix.hpp"

// #ifndef _WIN32
// #define BOOST_INTERPROCESS_POSIX_PROCESS_SHARED
// #endif

#include <boost/version.hpp>

#ifdef _WINDOWS
#if defined(BOOST_VERSION) && (BOOST_VERSION > 107000)
#define BOOST_USE_WINDOWS_H
#endif

#include <boost/interprocess/detail/workaround.hpp> //Should be first
#undef BOOST_INTERPROCESS_FORCE_GENERIC_EMULATION

#include <boost/version.hpp>

#if defined(BOOST_VERSION) && (BOOST_VERSION > 105500)
#include "BoostFix/win32_api.hpp"  // Should be second
#include "BoostFix/shared_dir_helpers.hpp"
#endif

// #include "BoostFix/condition_fix.hpp"
 //#include "BoostFix/interprocess_condition_fix.hpp"
#include "BoostFix/windows_intermodule_singleton_fix.hpp"
#include "BoostFix/condition_algorithm_8a_fix.hpp"
 // #include "BoostFix/message_queue_fix.hpp"
#include <boost/interprocess/ipc/message_queue.hpp>
#else

#include <boost/version.hpp>
//Boost interprocess folder macro was introduced in 1_56
#if ((BOOST_VERSION / 100) % 1000) >= 56
	#define BOOST_INTERPROCESS_SHARED_DIR_PATH "/storage/emulated/0/Inuitive"
#else
	#include "BoostFix/os_file_functions_fix.hpp"
#endif

////just include message queue without timeout fix
//#ifdef __ANDROID__
//#include "BoostFix/condition_fix.hpp"
//#include "BoostFix/interprocess_condition_fix.hpp"
//#include "BoostFix/message_queue_fix.hpp"
//#else
//#include <boost/interprocess/ipc/message_queue.hpp>
//#endif


#endif

#include <boost/interprocess/interprocess_fwd.hpp>
#include <boost/interprocess/managed_shared_memory.hpp>

#include "IpcMessage.h"


typedef boost::interprocess::offset_ptr<void, uint32_t, uint64_t>                     interop_ptr;
typedef boost::interprocess::message_queue_t< interop_ptr >  interop_message_queue;

#define QUEUE_NAME_PREFIX "IAF_IPC_"
#define SERVICES_QUEUE_NAME QUEUE_NAME_PREFIX"MESSAGE_QUEUE"
#define CLIENTS_QUEUE_NAME QUEUE_NAME_PREFIX"CLIENT_"
#define ASHMEM_SOCK_NAME QUEUE_NAME_PREFIX"ASHMEM"

static const std::string ASHMEM_DIRECTORY("/dev/shm/");
static constexpr unsigned int  IPC_SIZE = 8 * 1024;
static constexpr unsigned int ASHMEM_MAX_NAME_SIZE = 128;
static constexpr unsigned int NUMBER_IPC_ROUND_ROBIN_QUEUES = 100;

namespace InuDev
{

    const unsigned int MESSAGE_IMAGE_PIXEL_BYTES = 4;
    const unsigned int MESSAGE_DATA_SIZE = 8192; //  two pages
    const unsigned int MESSAGE_BUFFER_SIZE = sizeof(CIpcMessage) + MESSAGE_DATA_SIZE;
    const unsigned int MESSAGE_QUEUE_SIZE = 80;
}

#endif // __MESSAGEQUEUEDEFINITIONS_H__
