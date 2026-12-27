#include "data.hpp"
#include "../third_party/json/json.hpp"
#ifdef _WIN32
#include <windows.h>
#else
#include <codecvt>
#include <locale>
#endif
#include <cwctype>

namespace ekran {
using json=nlohmann::json;
using std::string;
#ifdef _WIN32
struct Converter {
    string to_bytes(const wstring& name) {
        string result(4*name.size(),0);
        int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,name.data(),int(name.size()),
            result.data(),int(result.size()),nullptr,nullptr);
        result.resize(n);
        return result;
    }
    wstring from_bytes(const string& name) {
        wstring result(name.size(),0);
        int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,name.data(),int(name.size()),
            result.data(),int(result.size()));
        result.resize(n);
        return result;
    }
};
#else
using Converter=std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>>;
#endif
wstring profileError(const vector<Profile>& profiles,int index,const Profile& p) {
    if (index<=0 || index>=maxProfiles) return L"Profil sınırına ulaşıldı.";
    if (p.title.empty() || p.title.size()>maxName || iswspace(p.title.front()) || iswspace(p.title.back()) ||
        std::any_of(p.title.begin(),p.title.end(),[](wchar_t c){return c<32;}))
        return L"Profil için geçerli bir ad gir.";
    for (int i=0;i<int(profiles.size());++i) {
        if (i!=index && profiles[i].title==p.title) return L"Bu ad zaten kullanılıyor. Farklı bir ad gir.";
    }
    if (p.width<1 || p.height<1 || p.width>32768 || p.height>32768)
        return L"Genişlik ve yükseklik 1 ile 32768 arasında olmalı.";
    if (p.hz<0 || p.hz>2000 || p.hz==1) return L"Yenileme için 2–2000 Hz veya otomatik seçim için 0 gir.";
    if (p.saturation<0 || p.saturation>200) return L"Doygunluk 0 ile 200 arasında olmalı.";
    return {};
}

string encode(const Settings& s) {
    json list=json::array();
    // Sıfırla is fixed and not stored in the user file.
    for (size_t i=1;i<s.profiles.size();++i) {
        const auto& p=s.profiles[i];
        list.push_back({{"name",Converter{}.to_bytes(p.title)},{"width",p.width},{"height",p.height},
            {"saturation",p.saturation},{"hz",p.hz},{"neon",p.neon}});
    }
    return json{{"schema",1},{"check",s.check},{"automatic",s.automatic},{"profiles",list}}.dump(2);
}

static int positiveOrZero(const json& n) {
    return n.is_number_unsigned() && n<=maxExe ? n.get<int>() : -1;
}
bool decode(const string& bytes,Settings& settings) {
    try {
        const auto data=json::parse(bytes);
        auto& list=data.at("profiles");
        if (positiveOrZero(data.at("schema"))!=1 || !list.is_array() || list.size()>=maxProfiles) return false;
        Settings next{{reset},data.at("check").get<bool>(),data.at("automatic").get<bool>()};
        if (!next.check && next.automatic) return false;
        for (auto& item:list) {
            Profile p{Converter{}.from_bytes(item.at("name").get<string>()),
                positiveOrZero(item.at("width")),positiveOrZero(item.at("height")),
                positiveOrZero(item.at("saturation")),positiveOrZero(item.at("hz")),item.at("neon").get<bool>()};
            if (!profileError(next.profiles,int(next.profiles.size()),p).empty()) return false;
            next.profiles.push_back(p);
        }
        settings=std::move(next);
        return true;
    } catch (const std::exception&) { return false; }
}

wstring versionText(Version v) {
    return L"v"+to_wstring(v[0])+L"."+to_wstring(v[1])+L"."+to_wstring(v[2]);
}
static bool parseVersion(const string& tag,Version& version) {
    if (tag.size()<6 || tag.size()>18 || tag[0]!='v') return false;
    size_t i=1;
    for (int part=0;part<3;++part) {
        if (part && (i>=tag.size() || tag[i++]!='.')) return false;
        size_t start=i;
        int value=0;
        while (i<tag.size() && tag[i]>='0' && tag[i]<='9') {
            value=10*value+tag[i++]-'0';
            if (value>65535) return false;
        }
        if (i==start || (i>start+1 && tag[start]=='0')) return false;
        version[part]=value;
    }
    return i==tag.size();
}
std::optional<Release> readRelease(const string& bytes) {
    try {
        const auto data=json::parse(bytes);
        const auto tag=data.at("tag_name").get<string>();
        Release r;
        if (data.at("draft")!=false || data.at("prerelease")!=false || !parseVersion(tag,r.version)) return {};
        if (r.version<=currentVersion) return r;
        r.path="/Erowzy/EkranMod/releases/download/"+tag+"/EkranModu.exe";
        const auto& assets=data.at("assets");
        if (!assets.is_array()) return {};
        for (const auto& asset:assets) {
            if (asset.at("name")!="EkranModu.exe") continue;
            if (r.size || asset.at("state")!="uploaded" ||
                asset.at("browser_download_url")!="https://github.com"+r.path) return {};
            int size=positiveOrZero(asset.at("size"));
            if (size<1024) return {};
            r.size=unsigned(size);
            string digest=asset.at("digest").get<string>();
            if (digest.size()!=71 || digest.compare(0,7,"sha256:")!=0 ||
                digest.find_first_not_of("0123456789abcdef",7)!=string::npos) return {};
            r.digest=digest.substr(7);
        }
        if (r.size) return r;
    } catch (const std::exception&) {}
    return {};
}
} // namespace ekran
