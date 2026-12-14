#include "ProcessMemory.h"

#if defined(_WIN32)

#include <windows.h>
#include <psapi.h>

uint64_t debug::processPrivateMemory()
{
    PROCESS_MEMORY_COUNTERS_EX2 counters = {};
    GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS *>(&counters), sizeof(counters));
    return counters.PrivateWorkingSetSize;
}

#else

#include <fstream>
#include <unistd.h>

uint64_t debug::processPrivateMemory()
{
    std::ifstream statm("/proc/self/statm");
    uint64_t sizePages = 0;
    uint64_t residentPages = 0;
    uint64_t sharedPages = 0;
    if (!(statm >> sizePages >> residentPages >> sharedPages))
    {
        return 0;
    }
    uint64_t const privatePages = residentPages > sharedPages ? residentPages - sharedPages : 0;
    return privatePages * static_cast<uint64_t>(sysconf(_SC_PAGESIZE));
}

#endif
