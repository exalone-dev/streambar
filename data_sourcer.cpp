#include <fstream>
#include <sstream>
#include <cstdint>
#include <string>
#include <filesystem>
#include <sys/statvfs.h>
#include "data_sourcer.h"

CpuTimes cpu_get() {
    CpuTimes times;
    std::ifstream file("/proc/stat"); 
    if (!file) {
	// logic for if file cannot be found.
    }
    std::string line;

    std::getline(file, line);

    std::istringstream iss(line);

    std::string label;
    uint64_t user, nice, system, idle, iowait, irq, softirq, steal;
    iss >> label >> user >> nice >> system >> idle >> iowait >> irq >> softirq >> steal;

    if (!iss) {
	// logic for if string stream cant be made
    }

    // calculating cpu %
    times.idle_time = idle + iowait;
    times.busy_time = user + nice + system + irq + softirq + steal;

    return times;
}

MemInfo mem_get() {
    MemInfo info;
    std::ifstream file("/proc/meminfo");
    if (!file) {
	// logic for if file cannot be found
    }
    std::string line; 

    while (std::getline(file, line)) {
	auto col_pos = line.find(':');
	if (col_pos == std::string::npos) continue;
	std::string title = line.substr(0, col_pos);
	if (title == "MemTotal") {
	    info.mem_total = std::stoull(line.substr(col_pos + 1));
	} else if (title == "MemAvailable") {
	    info.mem_available = std::stoull(line.substr(col_pos + 1));
	    break;
	} else continue;
    }

    return info;
}

uint64_t disk_get() {
    struct statvfs stat;
    statvfs("/", &stat);

    uint64_t total_bytes = (uint64_t)stat.f_frsize * stat.f_blocks;
    uint64_t free_bytes = (uint64_t)stat.f_frsize * stat.f_bfree;
    return total_bytes - free_bytes; 
}

bool net_get() {
    bool online = false;
    for (auto& entry : std::filesystem::directory_iterator("/sys/class/net/")) { 
	std::string name = entry.path().filename().string();
	if (name == "lo") continue;
	std::ifstream file("/sys/class/net/" + name + "/operstate");
	std::string line;
	std::getline(file, line);
	if (line == "up") {
	    online = true;
	    break;
	}
    }
    return online;
}

std::tm time_get() {
    std::tm local{};
    time_t now{time(nullptr)};

    std::tm* result = localtime_r(&now, &local);
    if (result == nullptr) {
	// handle error logic
    }
    return local;
}
