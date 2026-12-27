#pragma once
#include <algorithm>
#include <cstdlib>
#include <optional>
#include <string>
#include <vector>

namespace ekran {
using std::wstring;
using std::vector;
using std::to_wstring;

struct Profile {
    wstring title;
    int width, height, saturation;
    int hz = 0; // 0 preserves the current rate when possible.
    bool neon = false;
};
inline const Profile reset{L"Sıfırla", 1920, 1080, 100};
inline const Profile game{L"Game Settings", 1440, 1080, 150, 0, true};

struct Mode {
    int width = 0, height = 0, hz = 0, bpp = 32;
    bool interlaced = false;
    bool matches(const Profile& p) const { return width == p.width && height == p.height && (!p.hz || hz == p.hz); }
    bool operator==(const Mode& m) const {
        return width == m.width && height == m.height && hz == m.hz &&
               bpp == m.bpp && interlaced == m.interlaced;
    }
};

inline wstring dimensions(int width, int height) {
    return to_wstring(width) + L" × " + to_wstring(height);
}

struct ColorInfo {
    int value = -1, low = 0, high = 0, step = 1;
    wstring error;
    bool supports(int v) const {
        return value >= 0 && low <= v && v <= high && (step <= 1 || (v - low) % step == 0);
    }
};

struct Screen {
    wstring key, name;
    bool primary = false;
    Mode mode;
    ColorInfo color;
    bool matches(const Profile& p) const {
        return mode.matches(p) && color.value == p.saturation;
    }
};

inline std::optional<Mode> chooseMode(const Mode& now, const Profile& p, const vector<Mode>& modes) {
    if (now.matches(p)) return now;
    std::optional<Mode> best;
    for (const auto& m : modes) {
        if (!m.matches(p) || m.bpp != now.bpp || m.interlaced || m.hz < 1) continue;
        // Keep the current refresh rate. Otherwise prefer the nearest advertised rate.
        if (!best || std::abs(m.hz - now.hz) < std::abs(best->hz - now.hz) ||
            (std::abs(m.hz - now.hz) == std::abs(best->hz - now.hz) && m.hz < best->hz)) best = m;
    }
    return best;
}

// All writes use the physical monitor key captured before switching. GDI names
// and desktop positions can change between two calls, even in one transaction.
struct Backend {
    virtual vector<Screen> scan() = 0;
    virtual vector<Mode> modes(const wstring& key) = 0;
    virtual wstring setMode(const wstring& key, Mode target, bool test) = 0;
    virtual wstring setColor(const wstring& key, int value) = 0;
    virtual void settle() = 0;
    virtual ~Backend() = default;
};

inline const Screen* findScreen(const vector<Screen>& list, const wstring& key) {
    auto it = std::find_if(list.begin(), list.end(), [&](const Screen& s){ return s.key == key; });
    return it == list.end() ? nullptr : &*it;
}

class Switch {
    struct Change {
        Screen before;
        Mode target;
        bool modeTouched = false;
        bool colorTouched = false;
    };
    Backend& device;
    vector<Change> changes;

    bool verify(bool undo, int saturation) {
        for (int attempt = 0; attempt < 7; ++attempt) {
            if (attempt) device.settle();
            const auto list = device.scan();
            bool correct = true;
            for (const auto& c : changes) {
                if (undo && !c.modeTouched && !c.colorTouched) continue;
                auto screen = findScreen(list, c.before.key);
                if (!screen || !(screen->mode == (undo ? c.before.mode : c.target)) ||
                    screen->color.value != (undo ? c.before.color.value : saturation)) {
                    correct = false;
                    break;
                }
            }
            if (correct) return true;
        }
        return false;
    }
    wstring failed(const wstring& reason) {
        return reason + (rollback() ? L" Önceki ayarlar korundu." :
            L" Geri alma doğrulanamadı. Windows ve AMD ekran ayarlarını kontrol et.");
    }

public:
    explicit Switch(Backend& api) : device(api) {}
    bool pending() const { return !changes.empty(); }
    void keep() { changes.clear(); }

    bool rollback() {
        if (!pending()) return true;
        for (auto it = changes.rbegin(); it != changes.rend(); ++it) {
            if (it->modeTouched) device.setMode(it->before.key, it->before.mode, false);
        }
        // A resolution change can also reset the driver's color value.
        for (const auto& c : changes) {
            if (c.modeTouched || c.colorTouched) device.setColor(c.before.key, c.before.color.value);
        }
        bool ok = verify(true, 0);
        changes.clear();
        return ok;
    }

    wstring apply(const vector<wstring>& keys, const Profile& p) {
        if (pending()) return L"Bekleyen değişikliği onayla veya geri al.";
        if (keys.empty()) return L"Bağlı monitör bulunamadı.";
        const auto current = device.scan();
        vector<Change> plan;
        for (const auto& key : keys) {
            auto s = findScreen(current, key);
            if (!s) return L"Monitör bağlantısı değişti. Listeyi yenileyip tekrar dene.";
            const wstring label = s->name + L" — ";
            if (!s->color.error.empty()) return label + s->color.error;
            if (!s->color.supports(p.saturation))
                return label + L"AMD sürücüsü bu doygunluk değerini desteklemiyor.";
            auto target = chooseMode(s->mode, p, s->mode.matches(p) ? vector<Mode>{} : device.modes(key));
            if (!target) return label + dimensions(p.width, p.height) + (p.hz ? L" / " + to_wstring(p.hz) + L" Hz" : L"") +
                L" listede yok. Monitör destekliyorsa AMD Software üzerinden özel çözünürlük ekle.";
            if (!s->mode.matches(p)) {
                auto err = device.setMode(key, *target, true);
                if (!err.empty()) return label + err;
            }
            plan.push_back({*s, *target});
        }

        changes = std::move(plan);
        bool switched = false;
        for (auto& c : changes) {
            if (c.before.mode == c.target) continue;
            switched = c.modeTouched = true;
            auto err = device.setMode(c.before.key, c.target, false);
            if (!err.empty()) return failed(c.before.name + L" — " + err);
        }
        for (auto& c : changes) {
            if (!switched && c.before.color.value == p.saturation) continue;
            c.colorTouched = true;
            auto err = device.setColor(c.before.key, p.saturation);
            if (!err.empty()) return failed(c.before.name + L" — " + err);
        }
        if (!verify(false, p.saturation)) return failed(L"Yeni ayarlar doğrulanamadı.");
        if (!switched) keep();
        return {};
    }
};
} // namespace ekran
