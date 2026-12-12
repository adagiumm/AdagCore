#include "adagcore/platform.h"
#include "adagcore/format.h"

#include <inttypes.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>

#define EOL "\033[K\n"   /* erase to end of line, then newline */

static volatile sig_atomic_t running = 1;

static void handle_sigint(int sig)
{
    (void)sig;
    running = 0;
}

static double cpu_usage_percent(CpuTimes prev, CpuTimes cur)
{
    uint64_t d_total = cur.total - prev.total;
    uint64_t d_busy  = cur.busy  - prev.busy;
    if (d_total == 0) {
        return 0.0;
    }
    return 100.0 * (double)d_busy / (double)d_total;
}

static int compare_by_memory_desc(const void *a, const void *b)
{
    const ProcessInfo *pa = a;
    const ProcessInfo *pb = b;

    if (pa->memory_kb < pb->memory_kb) return 1;
    if (pa->memory_kb > pb->memory_kb) return -1;
    return 0;
}

/* Stats display functions */

static void print_system(void)
{
    uint64_t uptime = 0;
    char buf[64];

    printf("OS: %s" EOL, platform_get_os_name());

    if (platform_get_uptime(&uptime) == 0 &&
        format_uptime(uptime, buf, sizeof buf) == 0) {
        printf("Uptime: %s" EOL, buf);
    } else {
        printf("Uptime: unavailable" EOL);
    }
}

static void print_memory(void)
{
    MemoryInfo mem;

    if (platform_get_memory(&mem) == 0) {
        uint64_t used_kb = mem.total_kb > mem.available_kb
                         ? mem.total_kb - mem.available_kb
                         : 0;
        printf("RAM: %" PRIu64 " / %" PRIu64 " MiB used" EOL,
               used_kb / 1024, mem.total_kb / 1024);
    } else {
        printf("RAM: unavailable" EOL);
    }
}

static void print_cpu(CpuTimes *prev, int cpu_ok)
{
    CpuTimes cur;

    if (cpu_ok && platform_get_cpu_times(&cur) == 0) {
        printf("CPU: %.1f%%" EOL, cpu_usage_percent(*prev, cur));
        *prev = cur;
    } else {
        printf("CPU: unavailable" EOL);
    }
}

static void print_disk(const char *path)
{
    DiskInfo disk;

    if (platform_get_disk(path, &disk) == 0) {
        uint64_t used_kb = disk.total_kb > disk.free_kb
                         ? disk.total_kb - disk.free_kb
                         : 0;
        printf("Disk (%s): %" PRIu64 " / %" PRIu64 " GiB used" EOL,
               path, used_kb / 1048576, disk.total_kb / 1048576);
    } else {
        printf("Disk: unavailable" EOL);
    }
}

static void print_processes(ProcessInfo *procs, size_t max)
{
    size_t count = 0;

    if (platform_get_processes(procs, max, &count) == 0) {
        qsort(procs, count, sizeof procs[0], compare_by_memory_desc);

        printf(EOL "Top processes by memory (%zu total):" EOL, count);
        for (size_t i = 0; i < count && i < 5; i++) {
            printf("  %6u  %-20s %8" PRIu64 " MiB" EOL,
                   procs[i].pid, procs[i].name, procs[i].memory_kb / 1024);
        }
    } else {
        printf(EOL "Processes: unavailable" EOL);
    }
}

int main(void)
{
#ifdef _WIN32
    const char *disk_path = "C:\\";
#else
    const char *disk_path = "/";
#endif
    static ProcessInfo procs[512];
    CpuTimes prev = {0};

    signal(SIGINT, handle_sigint);
    int cpu_ok = (platform_get_cpu_times(&prev) == 0);

    printf("\033[2J\033[?25l");

    while (running) {
        printf("\033[H");   /* ANSI: clear screen + cursor home */

        print_system();
        print_memory();
        print_cpu(&prev, cpu_ok);
        print_disk(disk_path);
        print_processes(procs, 512);

        printf("\033[J");

        fflush(stdout);
        platform_sleep_ms(1000);
    }

    printf("\033[?25h\nAdagCore stopped.\n");


    printf(EOL "AdagCore stopped." EOL);
    return 0;
}