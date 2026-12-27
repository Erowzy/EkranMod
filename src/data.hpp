#pragma once
#include "profiles.hpp"
#include <array>

namespace ekran {
struct Settings {
    vector<Profile> profiles{reset,game};
    bool check=true, automatic=true;
};

constexpr int maxProfiles=100;
constexpr int maxName=40;
wstring profileError(const vector<Profile>& profiles,int index,const Profile& p);
std::string encode(const Settings& settings);
bool decode(const std::string& bytes, Settings& settings);

using Version=std::array<int,3>;
inline constexpr Version currentVersion{1,2,0};
wstring versionText(Version v);
struct Release {
    Version version{};
    std::string path, digest;
    unsigned size=0;
};
constexpr unsigned maxExe=16*1024*1024;
std::optional<Release> readRelease(const std::string& bytes);
} // namespace ekran
