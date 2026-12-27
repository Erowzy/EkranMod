#undef NDEBUG
#include "../src/system.hpp"
#include <cassert>
#include <thread>
#include <chrono>
#include <fstream>
#include <iostream>
using namespace ekran;

int main() {
    auto check=startJob(false);
    while (!check->done) std::this_thread::sleep_for(std::chrono::milliseconds(100));
    if (!check->error.empty() || check->result.release.version<=currentVersion) return 11;
    assert(check->result.exe.empty());
    std::cout<<"WinHTTP release check passed\n";
    auto job=startJob(true);
    while (!job->done) std::this_thread::sleep_for(std::chrono::milliseconds(100));
    if (!job->error.empty()) { std::wcerr<<job->error<<std::endl; return 12; }
    auto& pkg=job->result;
    if (!validPackage(pkg)) return 13;
    std::cout<<"HTTPS download and SHA-256 passed\n";
    pkg.exe.back()^=1;
    assert(!validPackage(pkg) && !install(pkg,false).empty());
    pkg.exe.back()^=1;
    auto original=pkg.release.version;
    pkg.release.version={2,9,7};
    assert(!install(pkg,false).empty());
    std::cout<<"Tampered binary and wrong version refused\n";
    pkg.release.version=original;
    auto error=install(pkg,false);
    if (!error.empty()) { std::wcerr<<error<<std::endl; return 14; }
    std::cout<<"Update on exit passed\n";
}
