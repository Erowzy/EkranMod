#pragma once
#include "data.hpp"
#include <atomic>
#include <memory>

namespace ekran {
bool loadSettings(Settings& settings);
bool saveSettings(const Settings& settings);

struct Package {
    Release release;
    std::string exe;
};
struct Job {
    std::atomic<bool> done{false};
    wstring error;
    Package result;
};
std::shared_ptr<Job> startJob(bool download);
bool validPackage(const Package& package);
wstring install(const Package& package,bool restart);
}
