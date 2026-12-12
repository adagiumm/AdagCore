#include "../../../include/adagcore/platform.h"

#include <sys/sysctl.h>
#include <sys/time.h>
#include <time.h>
#include <mach/mach.h>
#include <stdint.h>
#include <sys/statvfs.h>
#include <libproc.h>
#include <stdlib.h>
#include <string.h>

const char *platform_get_os_name(void)
{
    return "macOS";
}

int platform_get_uptime(uint64_t *uptime_seconds)
{
    if (uptime_seconds == NULL) {
        return -1;
    }

    struct timeval boot;
    size_t size = sizeof(boot);
    int mib[2] = { CTL_KERN, KERN_BOOTTIME };

    if (sysctl(mib, 2, &boot, &size, NULL, 0) != 0) {
        return -1;
    }

    time_t now = time(NULL);
    if (now < boot.tv_sec) {
        return -1;
    }

    *uptime_seconds = (uint64_t)(now - boot.tv_sec);
    return 0;
}

int platform_get_memory(MemoryInfo *info)
{
    if (info == NULL) {
        return -1;
    }

    /* Total physical RAM */
    uint64_t total = 0;
    size_t size = sizeof(total);
    int mib[2] = { CTL_HW, HW_MEMSIZE };
    if (sysctl(mib, 2, &total, &size, NULL, 0) != 0) {
        return -1;
    }

    /* Page statistics */
    vm_statistics64_data_t vm;
    mach_msg_type_number_t count = HOST_VM_INFO64_COUNT;
    if (host_statistics64(mach_host_self(), HOST_VM_INFO64,
                          (host_info64_t)&vm, &count) != KERN_SUCCESS) {
        return -1;
                          }

    vm_size_t page_size;
    if (host_page_size(mach_host_self(), &page_size) != KERN_SUCCESS) {
        return -1;
    }

    uint64_t available = ((uint64_t)vm.free_count + vm.inactive_count)
                         * page_size;

    info->total_kb     = total / 1024;
    info->available_kb = available / 1024;
    return 0;
}

void platform_sleep_ms(uint32_t ms) {
    struct timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (long) (ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
}

int platform_get_cpu_times(CpuTimes *times)
{
    if (times == NULL) {
        return -1;
    }

    host_cpu_load_info_data_t load;
    mach_msg_type_number_t count = HOST_CPU_LOAD_INFO_COUNT;

    if (host_statistics(mach_host_self(), HOST_CPU_LOAD_INFO,
                        (host_info_t)&load, &count) != KERN_SUCCESS) {
        return -1;
                        }

    uint64_t user = load.cpu_ticks[CPU_STATE_USER];
    uint64_t sys  = load.cpu_ticks[CPU_STATE_SYSTEM];
    uint64_t nice = load.cpu_ticks[CPU_STATE_NICE];
    uint64_t idle = load.cpu_ticks[CPU_STATE_IDLE];

    times->busy  = user + sys + nice;
    times->total = times->busy + idle;
    return 0;
}

int platform_get_disk(const char *path, DiskInfo *info)
{
    if (path == NULL || info == NULL) {
        return -1;
    }

    struct statvfs sv;
    if (statvfs(path, &sv) != 0) {
        return -1;
    }

    uint64_t unit = sv.f_frsize;
    info->total_kb = (uint64_t)sv.f_blocks * unit / 1024;
    info->free_kb = (uint64_t)sv.f_bavail * unit / 1024;
    return 0;
}

int platform_get_processes(ProcessInfo *out, size_t max, size_t *count)
{
    if (out == NULL || count == NULL || max == 0) {
        return -1;
    }

    int bytes = proc_listpids(PROC_ALL_PIDS, 0, NULL, 0);
    if (bytes <= 0) {
        return -1;
    }

    /* Slack: new processes may appear between the two calls. */
    int cap = bytes + 32 * (int)sizeof(pid_t);
    pid_t *pids = malloc((size_t)cap);
    if (pids == NULL) {
        return -1;
    }

    bytes = proc_listpids(PROC_ALL_PIDS, 0, pids, cap);
    if (bytes <= 0) {
        free(pids);
        return -1;
    }

    int total = bytes / (int)sizeof(pid_t);
    size_t n = 0;

    for (int i = 0; i < total && n < max; i++) {
        if (pids[i] == 0) {
            continue;
        }

        struct proc_taskallinfo info;
        if (proc_pidinfo(pids[i], PROC_PIDTASKALLINFO, 0,
                         &info, sizeof info) != (int)sizeof info) {
            continue;                   /* exited or not permitted */
                         }

        out[n].pid = (uint32_t)pids[i];
        strncpy(out[n].name, info.pbsd.pbi_comm, sizeof out[n].name - 1);
        out[n].name[sizeof out[n].name - 1] = '\0';
        out[n].memory_kb = info.ptinfo.pti_resident_size / 1024;
        n++;
    }

    free(pids);
    *count = n;
    return 0;
}