#include "profiles.hpp"
#include <windows.h>
#include <ADLX.h>
#include <IDisplays.h>
#include <IDesktops.h>
#include <IDisplaySettings.h>

namespace ekran {
namespace {
using namespace adlx;

struct Output {
    Screen screen;
    wstring gdi;
    POINTL origin;
    DWORD orientation;
    bool clone;
    bool missingKey;
    wstring uniqueModel;
    int uniqueSource;
};

struct Target {
    wstring gdi, path, model;
    int source;
};

vector<Target> activeTargets() {
    for (int retry = 0; retry < 3; ++retry) {
        UINT32 count = 0, modeCount = 0;
        if (GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS, &count, &modeCount) != ERROR_SUCCESS) break;
        vector<DISPLAYCONFIG_PATH_INFO> paths(count);
        vector<DISPLAYCONFIG_MODE_INFO> modes(modeCount);
        LONG result = QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS, &count, paths.data(),
                                         &modeCount, modes.data(), nullptr);
        if (result == ERROR_INSUFFICIENT_BUFFER) continue;
        if (result != ERROR_SUCCESS) break;
        vector<Target> targets;
        for (UINT32 i = 0; i < count; ++i) {
            const auto& path = paths[i];
            DISPLAYCONFIG_SOURCE_DEVICE_NAME src{};
            src.header = {DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME, sizeof(src),
                          path.sourceInfo.adapterId, path.sourceInfo.id};
            if (DisplayConfigGetDeviceInfo(&src.header) != ERROR_SUCCESS) continue;
            DISPLAYCONFIG_TARGET_DEVICE_NAME dst{};
            dst.header = {DISPLAYCONFIG_DEVICE_INFO_GET_TARGET_NAME, sizeof(dst),
                          path.targetInfo.adapterId, path.targetInfo.id};
            if (DisplayConfigGetDeviceInfo(&dst.header) != ERROR_SUCCESS) dst = {};
            targets.push_back({src.viewGdiDeviceName, dst.monitorDevicePath, dst.monitorFriendlyDeviceName,
                               int(path.sourceInfo.id)});
        }
        return targets;
    }
    return {};
}

Mode describe(const DEVMODEW& d) {
    return {int(d.dmPelsWidth), int(d.dmPelsHeight), int(d.dmDisplayFrequency),
            int(d.dmBitsPerPel), (d.dmDisplayFlags & DM_INTERLACED) != 0};
}

vector<Output> outputs() {
    auto targets = activeTargets();
    vector<Output> list;
    for (DWORD i = 0; ; ++i) {
        DISPLAY_DEVICEW dev{};
        dev.cb = sizeof(dev);
        if (!EnumDisplayDevicesW(nullptr, i, &dev, 0)) break;
        if (!(dev.StateFlags & DISPLAY_DEVICE_ATTACHED_TO_DESKTOP) ||
              (dev.StateFlags & DISPLAY_DEVICE_MIRRORING_DRIVER)) continue;
        DEVMODEW d{};
        d.dmSize = sizeof(d);
        if (!EnumDisplaySettingsExW(dev.DeviceName, ENUM_CURRENT_SETTINGS, &d, 0)) continue;
        wstring gdi = dev.DeviceName, key, model;
        int count = 0, source = -1;
        for (const auto& t : targets) {
            if (_wcsicmp(t.gdi.c_str(), gdi.c_str())) continue;
            ++count;
            key = t.path;
            model = t.model;
            source = t.source;
        }
        if (key.empty()) {
            DISPLAY_DEVICEW monitor{};
            monitor.cb = sizeof(monitor);
            if (EnumDisplayDevicesW(gdi.c_str(), 0, &monitor, EDD_GET_DEVICE_INTERFACE_NAME))
                key = monitor.DeviceID;
        }
        wstring num = gdi.substr(gdi.find_last_not_of(L"0123456789") + 1);
        if (num.empty()) num = to_wstring(i + 1);
        wstring name = L"Ekran " + num;
        if (!model.empty()) name += L"  ·  " + model;
        bool primary = (dev.StateFlags & DISPLAY_DEVICE_PRIMARY_DEVICE) != 0;
        // A source ID is scoped to one adapter. Use it only if globally
        // unambiguous. The same rule keeps identical monitor models separate.
        auto numberOf = [&](auto predicate) {
            return std::count_if(targets.begin(),targets.end(),predicate);
        };
        if (numberOf([&](const Target& t){ return t.source == source; }) != 1) source = -1;
        if (numberOf([&](const Target& t){ return _wcsicmp(t.model.c_str(),model.c_str()) == 0; }) != 1)
            model.clear();
        bool missing = key.empty();
        if (missing) key = gdi;
        list.push_back({{key, name, primary, describe(d), {}}, gdi, d.dmPosition,
                        d.dmDisplayOrientation, count > 1, missing, model, source});
    }
    std::stable_sort(list.begin(), list.end(), [](const Output& a, const Output& b){
        return a.screen.primary && !b.screen.primary;
    });
    return list;
}

std::optional<Output> lookup(const wstring& key) {
    for (const auto& out : outputs())
        if (!out.clone && !out.missingKey && out.screen.key == key) return out;
    return {};
}

// ADLX_SUCCEEDED is a macro which uses its argument more than once.
bool ok(ADLX_RESULT result) { return ADLX_SUCCEEDED(result); }
constexpr auto disconnected = L"Monitör değişti. Listeyi yenileyip tekrar dene.";
constexpr auto unavailable = L"AMD ADLX kullanılamıyor. AMD Software ve Radeon sürücüsünü kontrol et.";
constexpr auto noColor = L"Doygunluğa erişilemiyor. AMD Software > Ekran > Özel Renk ayarını kontrol et.";
constexpr auto noMatch = L"Monitör AMD ile eşleşmedi. Ekranın Radeon kartına bağlı olduğunu kontrol et.";

// Do not infer cloning from ADLX desktop Type(). Several drivers either
// reject that query or describe a group of independent Windows sources.
IADLXDisplayPtr byModel(IADLXDisplayServices* services, const wstring& model) {
    IADLXDisplayPtr found;
    if (model.empty()) return found;
    IADLXDisplayListPtr displays;
    if (!ok(services->GetDisplays(&displays)) || !displays) return {};
    for (auto i=displays->Begin(); i<displays->End(); ++i) {
        IADLXDisplayPtr display;
        const char* text=nullptr;
        if (!ok(displays->At(i,&display)) || !display ||
            !ok(display->Name(&text)) || !text) return {};
        wchar_t name[256]{};
        if (!MultiByteToWideChar(CP_UTF8,0,text,-1,name,256)) return {};
        wstring normalized(name);
        auto end=normalized.find_last_not_of(L" \r\n\t");
        normalized.resize(end+1);
        auto start=normalized.find_first_not_of(L" \r\n\t");
        if (start==wstring::npos || _wcsicmp(normalized.c_str()+start,model.c_str())) continue;
        if (found) return {};
        found=display;
    }
    return found;
}

bool sameDisplay(IADLXDisplay* a,IADLXDisplay* b) {
    if (a==b) return true;
    adlx_size first=0,second=0;
    return ok(a->UniqueId(&first)) && ok(b->UniqueId(&second)) && first==second;
}

IADLXDisplayPtr byDesktop(IADLXSystem* system, IADLMapping* mapping, const Output& out) {
    IADLXDesktopServicesPtr desktops;
    IADLXDesktopListPtr list;
    if (!ok(system->GetDesktopsServices(&desktops)) || !desktops ||
        !ok(desktops->GetDesktops(&list)) || !list) return {};
    IADLXDisplayPtr match;
    int priority=0;
    bool ambiguous=false;
    for (auto i=list->Begin(); i<list->End(); ++i) {
        IADLXDesktopPtr desk;
        if (!ok(list->At(i,&desk)) || !desk) continue;
        int rank=1;
        if (mapping && out.uniqueSource>=0) {
            int adapter=-1,source=-1,bus=-1,device=-1,function=-1;
            if (ok(mapping->ADLIdsFromADLXDesktop(desk,&adapter,&source,&bus,&device,&function)) && source>=0) {
                if (source!=out.uniqueSource) continue;
                rank=2;
            }
        }
        if (rank<priority) continue;
        if (rank==1) {
            ADLX_Point pt{};
            int w=0,h=0;
            if (!ok(desk->TopLeft(&pt)) || pt.x!=out.origin.x || pt.y!=out.origin.y ||
                !ok(desk->Size(&w,&h)) || w!=out.screen.mode.width || h!=out.screen.mode.height) continue;
        }
        IADLXDisplayListPtr members;
        IADLXDisplayPtr candidate;
        if (!ok(desk->GetDisplays(&members)) || !members || members->Size()!=1 ||
            !ok(members->At(members->Begin(),&candidate)) || !candidate) continue;
        if (rank>priority) {
            match=candidate;
            priority=rank;
            ambiguous=false;
        } else if (!sameDisplay(match,candidate)) ambiguous=true;
    }
    if (ambiguous) return {};
    return match;
}

class Radeon {
    HMODULE dll = nullptr;
    ADLXTerminate_Fn terminate = nullptr;
    IADLXSystem* system = nullptr;
    IADLMapping* mapping = nullptr; // Owned by ADLX until ADLXTerminate.
public:
    Radeon() {
        dll = LoadLibraryExW(L"amdadlx64.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!dll) return;
        auto init = reinterpret_cast<ADLXInitialize_Fn>(GetProcAddress(dll, ADLX_INIT_FUNCTION_NAME));
        auto init2 = reinterpret_cast<ADLXInitialize2_Fn>(GetProcAddress(dll, ADLX_INIT2_FUNCTION_NAME));
        terminate = reinterpret_cast<ADLXTerminate_Fn>(GetProcAddress(dll, ADLX_TERMINATE_FUNCTION_NAME));
        if (!terminate || (!init && !init2)) return;
        auto result = init2 ? init2(ADLX_FULL_VERSION, &system, &mapping) : init(ADLX_FULL_VERSION, &system);
        if (!ok(result)) system = nullptr;
    }
    ~Radeon() {
        if (system) terminate();
        if (dll) FreeLibrary(dll);
    }
    Radeon(const Radeon&) = delete;
    Radeon& operator=(const Radeon&) = delete;

    wstring access(const Output& out, IADLXDisplayCustomColorPtr& color) {
        if (out.clone) return L"Windows aynı görüntüyü birden fazla ekrana gönderiyor. Win + P ile Genişlet seç.";
        if (out.missingKey) return L"Windows ekran kimliğini okuyamadı. Monitörleri F5 ile yenile.";
        if (!system) return unavailable;
        IADLXDisplayServicesPtr displays;
        if (!ok(system->GetDisplaysServices(&displays)) || !displays) return noMatch;
        // A unique, exact name on both sides stays valid while the driver
        // still reports the previous desktop size after a resolution change.
        auto match=byModel(displays,out.uniqueModel);
        if (!match) match=byDesktop(system,mapping,out);
        if (!match) return noMatch;
        bool supported = false;
        if (!ok(displays->GetCustomColor(match, &color)) || !color ||
            !ok(color->IsSaturationSupported(&supported)) || !supported) return noColor;
        return {};
    }

    ColorInfo read(const Output& out) {
        IADLXDisplayCustomColorPtr color;
        ColorInfo info;
        info.error = access(out, color);
        if (!info.error.empty()) return info;
        ADLX_IntRange range{};
        int value = 0;
        if (!ok(color->GetSaturationRange(&range)) || !ok(color->GetSaturation(&value))) {
            info.error = noColor;
            return info;
        }
        return {value, range.minValue, range.maxValue, range.step, {}};
    }
};

class WindowsBackend final : public Backend {
    Radeon amd;
public:
    vector<Screen> scan() override {
        vector<Screen> list;
        for (auto& out : outputs()) {
            out.screen.color = amd.read(out);
            list.push_back(out.screen);
        }
        return list;
    }

    vector<Mode> modes(const wstring& key) override {
        vector<Mode> available;
        auto out = lookup(key);
        if (!out) return available;
        for (DWORD i = 0; ; ++i) {
            DEVMODEW d{};
            d.dmSize = sizeof(d);
            if (!EnumDisplaySettingsExW(out->gdi.c_str(), i, &d, 0)) break;
            if (out->orientation == d.dmDisplayOrientation) available.push_back(describe(d));
        }
        return available;
    }

    wstring setMode(const wstring& key, Mode mode, bool test) override {
        auto out = lookup(key);
        if (!out) return disconnected;
        if (out->screen.mode == mode) return {};
        DEVMODEW d{};
        d.dmSize = sizeof(d);
        d.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT | DM_BITSPERPEL | DM_DISPLAYFLAGS;
        d.dmPelsWidth = mode.width;
        d.dmPelsHeight = mode.height;
        d.dmBitsPerPel = mode.bpp;
        d.dmDisplayFlags = mode.interlaced ? DM_INTERLACED : 0;
        if (mode.hz > 1) {
            d.dmFields |= DM_DISPLAYFREQUENCY;
            d.dmDisplayFrequency = mode.hz;
        }
        // A dynamic change only. Do not overwrite the user's startup mode.
        auto result = ChangeDisplaySettingsExW(out->gdi.c_str(), &d, nullptr, test ? CDS_TEST : 0, nullptr);
        if (result == DISP_CHANGE_SUCCESSFUL) return {};
        return L"Windows bu çözünürlük ve yenileme hızını uygulayamadı (kod " + to_wstring(result) + L").";
    }

    wstring setColor(const wstring& key, int value) override {
        // The display service can briefly expose the old desktop after a mode switch.
        wstring error;
        for (int i = 0; i < 9; ++i) {
            if (i) settle();
            auto out = lookup(key);
            if (!out) { error = disconnected; continue; }
            IADLXDisplayCustomColorPtr color;
            error = amd.access(*out, color);
            if (!error.empty()) continue;
            int old = 0;
            if (ok(color->GetSaturation(&old)) && old == value) return {};
            auto result = color->SetSaturation(value);
            if (ok(result)) return {};
            error = L"AMD doygunluğu ayarlayamadı (kod " + to_wstring(result) + L"). Özel Renk ayarını kontrol et.";
            if (result != ADLX_PENDING_OPERATION && result != ADLX_INVALID_OBJECT) break;
        }
        return error;
    }
    void settle() override { Sleep(120); }
};
} // namespace

Backend& platform() {
    static WindowsBackend backend;
    return backend;
}
} // namespace ekran
