// Bản giả của các lớp firmware mà makersg_display.h dùng, để chạy flow_test.cc trên máy tính.
#pragma once
#include <lvgl.h>

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#define CONFIG_WAKE_WORD_DISPLAY_NAME "Hi,ESP"

enum DeviceState {
    kDeviceStateUnknown, kDeviceStateStarting, kDeviceStateWifiConfiguring, kDeviceStateIdle, kDeviceStateConnecting, kDeviceStateListening,
    kDeviceStateSpeaking, kDeviceStateNotifying, kDeviceStateUpgrading, kDeviceStateActivating, kDeviceStateAudioTesting, kDeviceStateFatalError
};

struct esp_app_desc_t { char version[32]; };
inline const esp_app_desc_t* esp_app_get_description() {
    static const esp_app_desc_t d = {"2.6.0.1"};
    return &d;
}
inline int64_t esp_timer_get_time() { return static_cast<int64_t>(lv_tick_get()) * 1000; }

namespace Lang {
constexpr const char* CODE = "vi-VN";
namespace Strings {
constexpr const char* INITIALIZING = "Đang khởi tạo...";
constexpr const char* BATTERY_LOW = "Pin yếu";
}
namespace Sounds {
constexpr std::string_view OGG_LOW_BATTERY = "low";
constexpr std::string_view OGG_POPUP = "popup";
}
}  // namespace Lang

struct AudioCodec {
    int volume = 70;
    int output_volume() const { return volume; }
    void SetOutputVolume(int v) { volume = v; }
};
struct Backlight {
    uint8_t value = 75;
    uint8_t brightness() const { return value; }
    void SetBrightness(uint8_t b, bool = false) { value = b; }
    void RestoreBrightness();
};
struct Board {
    static Board& GetInstance() { static Board b; return b; }
    AudioCodec codec;
    Backlight light;
    int level = 80;
    bool charging = false, discharging = true;
    AudioCodec* GetAudioCodec() { return &codec; }
    Backlight* GetBacklight() { return &light; }
    bool GetBatteryLevel(int& l, bool& c, bool& d) { l = level; c = charging; d = discharging; return true; }
};
struct WifiBoard : Board {
    static int& setups() { static int n = 0; return n; }
    void EnterWifiConfigMode() { ++setups(); }
};
struct WifiManager {
    static WifiManager& GetInstance() { static WifiManager w; return w; }
    bool connected = false, config = false;
    bool IsConnected() const { return connected; }
    bool IsConfigMode() const { return config; }
    std::string GetSsid() const { return "NhaMinh"; }
    std::string GetApSsid() const { return "MakerSG-A1B2"; }
    std::string GetApWebUrl() const { return "http://192.168.4.1"; }
};
struct Application {
    static Application& GetInstance() { static Application a; return a; }
    DeviceState state = kDeviceStateUnknown;
    int toggles = 0, sounds = 0;
    std::vector<std::function<void()>> queue;
    DeviceState GetDeviceState() const { return state; }
    void ToggleChatState() { ++toggles; }
    void Schedule(std::function<void()> f) { queue.push_back(std::move(f)); }
    void PlaySound(std::string_view) { ++sounds; }
    std::string upgraded;
    size_t upgrade_size = 0;
    bool UpgradeFirmware(const std::string& url, const std::string&, size_t size) { upgraded = url; upgrade_size = size; return false; }
    void SetDeviceState(DeviceState s) { state = s; }
    void Drain() {
        auto q = std::move(queue);
        queue.clear();
        for (auto& f : q) f();
    }
};
struct Settings {
    static std::map<std::string, std::string>& Store() { static std::map<std::string, std::string> s; return s; }
    std::string ns;
    Settings(const std::string& n, bool = false) : ns(n) {}
    std::string GetString(const std::string& k, const std::string& d = "") { auto i = Store().find(ns + k); return i == Store().end() ? d : i->second; }
    void SetString(const std::string& k, const std::string& v) { Store()[ns + k] = v; }
    int GetInt(const std::string& k, int d = 0) { auto i = Store().find(ns + k); return i == Store().end() ? d : std::stoi(i->second); }
    void SetInt(const std::string& k, int v) { Store()[ns + k] = std::to_string(v); }
};
inline void Backlight::RestoreBrightness() {
    auto i = Settings::Store().find("displaybrightness");
    value = i == Settings::Store().end() ? 75 : static_cast<uint8_t>(std::stoi(i->second));
}

struct Theme {
    std::string n;
    std::string name() const { return n; }
};
struct LvglFont {
    const lv_font_t* font() const { return &lv_font_montserrat_14; }
};
struct LvglTheme : Theme {
    std::shared_ptr<LvglFont> f = std::make_shared<LvglFont>();
    std::shared_ptr<LvglFont> text_font() const { return f; }
};
struct LvglThemeManager {
    static LvglThemeManager& GetInstance() { static LvglThemeManager m; return m; }
    LvglTheme light, dark;
    LvglThemeManager() { light.n = "light"; dark.n = "dark"; }
    LvglTheme* GetTheme(const std::string& s) { return s == "dark" ? &dark : s == "light" ? &light : nullptr; }
};

struct Display {
    virtual ~Display() = default;
    int width_ = 0, height_ = 0;
    bool setup_ui_called_ = false;
    Theme* current_theme_ = nullptr;
    virtual void SetupUI() { setup_ui_called_ = true; }
    virtual void SetStatus(const char*) {}
    virtual void ShowNotification(const char*, int = 3000) {}
    virtual void ShowNotification(const std::string&, int = 3000) {}
    virtual bool SetEmotion(const char*) { return false; }
    virtual void SetChatMessage(const char*, const char*) {}
    virtual void RemoveChatMessage(const char*, const char*) {}
    virtual void ClearChatMessages() {}
    virtual void SetTheme(Theme* t) { current_theme_ = t; }
    virtual void UpdateStatusBar(bool = false) {}
};
struct DisplayLockGuard { explicit DisplayLockGuard(Display*) {} };
struct FakeLcd : Display {
    lv_obj_t *emoji_box_ = nullptr, *preview_image_ = nullptr;
    lv_display_t* display_ = lv_display_get_default();
    FakeLcd(int w, int h) { width_ = w; height_ = h; current_theme_ = LvglThemeManager::GetInstance().GetTheme("light"); }
};

enum PropertyType { kPropertyTypeString };
struct Property {
    std::string n, v;
    Property(const std::string& name, PropertyType) : n(name) {}
    template <class T> T value() const { return v; }
};
struct PropertyList {
    std::vector<Property> p;
    PropertyList() = default;
    PropertyList(std::vector<Property> x) : p(std::move(x)) {}
    const Property& operator[](const std::string&) const { return p[0]; }
};
using ReturnValue = std::variant<bool, std::string>;
struct McpServer {
    static McpServer& GetInstance() { static McpServer m; return m; }
    std::map<std::string, std::function<ReturnValue(const PropertyList&)>> tools;
    bool Call(const std::string& n, const PropertyList& p = {}) { return std::get<bool>(tools.at(n)(p)); }
    void AddTool(const std::string& n, const std::string&, const PropertyList&, std::function<ReturnValue(const PropertyList&)> f) {
        tools[n] = std::move(f);
    }
};
