#ifndef DATA_SOURCER
#define DATA_SOURCER

#include <cstdint>
#include <string>
#include <ctime>

struct CpuTimes {
    uint64_t idle_time;
    uint64_t busy_time;
};

struct MemInfo {
    uint64_t mem_total;
    uint64_t mem_available;
};

CpuTimes cpu_get();

MemInfo mem_get();

uint64_t disk_get();

bool net_get();

std::tm time_get();

#endif
