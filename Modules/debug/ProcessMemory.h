#ifndef DEBUG_PROCESS_MEMORY_H_
#define DEBUG_PROCESS_MEMORY_H_

#include <stdint.h>

namespace debug
{
  // the bytes of RAM only this process uses: its private working set on Windows, its private resident pages on Linux
uint64_t processPrivateMemory();
} // namespace debug

#endif // DEBUG_PROCESS_MEMORY_H_
