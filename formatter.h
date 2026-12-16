#ifndef FORMATTER
#define FORMATTER

#include <string>
#include <cstdint>
#include "data_sourcer.h"

std::string cpu_format(CpuTimes prev, CpuTimes current);

std::string mem_format(MemInfo mem);

std::string disk_format(uint64_t used_disk);

std::string net_format(bool online);

std::string clock_format(const std::tm& time);

#endif
