#define _POSIX_C_SOURCE 200809L

#include "../../../include/adagcore/platform.h"

#include <inttypes.h>
#include <stdio.h>
#include <time.h>
#include <sys/statvfs.h>
#include <ctype.h>
#include <dirent.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>

const char *platform_get_os_name(void)
{
    return "Linux";
}

int platform_get_uptime(uint64_t *uptime_seconds)
{
    if (uptime_seconds == NULL) {
        return -1;
    }

    FILE *f = fopen("/proc/uptime", "r");
    if (f == NULL) {
        return -1;
    }

    double  up = 0.0;
    int matched = fscanf(f, "%lf", &up);
    fclose(f);

    if (matched != 1 || up < 0.0) {
        return -1;
    }

    *uptime_seconds = (uint64_t)up;
    return 0;

}

int platform_get_memory(MemoryInfo *info)
{
    if (info == NULL) {
        return -1;
    }

    FILE *f = fopen("/proc/meminfo", "r");
    if (f == NULL) {
        return -1;
    }

    char line[128];
    uint64_t value = 0;
    int found = 0; /* bit 1 = total, bit 2 = available */

    while (found != 3 && fgets(line, sizeof line, f) != NULL) {
        if (sscanf(line, "MemTotal: %" SCNu64, &value) == 1) {
            info->total_kb = value;
            found |= 1;
        } else if (sscanf(line, "MemAvailable: %" SCNu64, &value) == 1) {
            info->available_kb = value;
            found |= 2;
        }
    }

    fclose(f);
    return (found == 3) ? 0 : -1;
}

void platform_sleep_ms(uint32_t ms)
{
    struct timespec ts;
    ts.tv_sec  = ms / 1000;
    ts.tv_nsec = (long)(ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
}

int platform_get_cpu_times(CpuTimes *times)
{
    if (times == NULL) {
        return -1;
    }

    FILE *f = fopen("/proc/stat", "r");
    if (f == NULL) {
        return -1;
    }

    uint64_t user, nice, sys, idle, iowait, irq, softirq, steal;
    int matched = fscanf(f, "cpu %" SCNu64 " %" SCNu64 " %" SCNu64 " %" SCNu64
                            " %" SCNu64 " %" SCNu64 " %" SCNu64 " %" SCNu64,
                         &user, &nice, &sys, &idle,
                         &iowait, &irq, &softirq, &steal);
    fclose(f);

    if (matched != 8) {
        return -1;
    }

    uint64_t idle_all = idle + iowait;
    times->total = user + nice + sys + idle_all + irq + softirq + steal;
    times->busy  = times->total - idle_all;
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

    DIR *dir = opendir("/proc");
    if (dir == NULL) {
        return -1;
    }

    long page_kb = sysconf(_SC_PAGESIZE) / 1024;
    size_t n = 0;
    struct dirent *e;

    while (n < max && (e = readdir(dir)) != NULL) {
        if (!isdigit((unsigned char)e->d_name[0])) {
            continue;                       /* not a PID directory */
        }

        char path[300], line[512];
        snprintf(path, sizeof path, "/proc/%s/stat", e->d_name);
        FILE *f = fopen(path, "r");
        if (f == NULL) {
            continue;                       /* process already exited */
        }
        char *ok = fgets(line, sizeof line, f);
        fclose(f);
        if (ok == NULL) {
            continue;
        }

        char *open  = strchr(line, '(');
        char *close = strrchr(line, ')');
        if (open == NULL || close == NULL || close < open) {
            continue;
        }

        size_t len = (size_t)(close - open - 1);
        if (len >= sizeof out[n].name) {
            len = sizeof out[n].name - 1;
        }
        memcpy(out[n].name, open + 1, len);
        out[n].name[len] = '\0';
        out[n].pid = (uint32_t)strtoul(e->d_name, NULL, 10);

        uint64_t rss_pages = 0;
        snprintf(path, sizeof path, "/proc/%s/statm", e->d_name);
        f = fopen(path, "r");
        if (f != NULL) {
            if (fscanf(f, "%*u %" SCNu64, &rss_pages) != 1) {
                rss_pages = 0;
            }
            fclose(f);
        }
        out[n].memory_kb = rss_pages * (uint64_t)page_kb;
        n++;
    }

    closedir(dir);
    *count = n;
    return 0;
}