#ifndef ADAGCORE_PLATFORM_H
#define ADAGCORE_PLATFORM_H

#include <stdint.h>
#include <stddef.h>

typedef struct {
    uint64_t total_kb;
    uint64_t available_kb;
} MemoryInfo;

typedef struct {
    uint64_t busy; /* ticks spent working */
    uint64_t total; /* all ticks, busy + idle */
} CpuTimes;

typedef struct {
    uint64_t total_kb;
    uint64_t free_kb;
} DiskInfo;

typedef struct {
    uint32_t pid;
    char     name[64];
    uint64_t memory_kb;  /* resident memory */
} ProcessInfo;

/* Returns a static string like "Linux". Never NULL, never freed by caller. */
const char *platform_get_os_name(void);

/* Writes uptime in seconds to *uptime_seconds.
 * Returns 0 on success, -1 on failure. */
int platform_get_uptime(uint64_t *uptime_seconds);

/* Fills *info. Returns 0 on success, -1 on failure. */
int platform_get_memory(MemoryInfo *info);

/* Sleeps for the given number of milliseconds. */
void platform_sleep_ms(uint32_t ms);

/* Fills *times with cumulative counters since boot.
 * Returns 0 on success, -1 on failure. */
int platform_get_cpu_times(CpuTimes *times);

/* Fills *info for the filesystem containing path.
 * Return 0 on success, -1 on failure. */
int platform_get_disk(const char *path, DiskInfo *info);

/* Fills out[0..*count-1], at most max entries.
 * Returns 0 on success, -1 on failure. */
int platform_get_processes(ProcessInfo *out, size_t max, size_t *count);

#endif // ADAGCORE_PLATFORM_H