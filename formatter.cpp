#include <format>
#include <array>
#include <ctime>
#include "formatter.h"

std::string cpu_format(CpuTimes prev, CpuTimes current) {
    uint64_t idle_change{current.idle_time - prev.idle_time};
    uint64_t busy_change{current.busy_time - prev.busy_time};

    uint64_t total_change{idle_change + busy_change};
    if (total_change == 0) return "0%";

    double used_percent{(static_cast<double>(busy_change) / total_change) * 100};

    return std::format("{:.0f}%", used_percent);
}

std::string mem_format(MemInfo mem) {
    double mem_used = static_cast<double>(mem.mem_total - mem.mem_available);
    double mem_used_GiB = mem_used / 1024 / 1024;
    
    return std::format("{:.1f}GiB", mem_used_GiB);
}

std::string disk_format(uint64_t used_disk) {
    double used_disk_GiB = static_cast<double>(used_disk) / 1024 / 1024 / 1024;

    return std::format("{:.1f}GiB", used_disk_GiB);
}

std::string net_format(bool online) {
    return online ? "online" : "offline";
}

std::string clock_format(const std::tm& time) {
    std::array<char, 64> buffer{};
    
    size_t length = std::strftime(buffer.data(), buffer.size(), "%-I:%M", &time);
    if (length == 0) {
	// handle error logic 
    }

    return {buffer.data(), length};
}
