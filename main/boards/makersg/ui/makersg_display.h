#pragma once

#include <esp_app_desc.h>
#include <esp_timer.h>
#include <wifi_manager.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstring>
#include <ctime>
#include <memory>
#include <string>
#include <utility>

#include "application.h"
#include "assets/lang_config.h"
#include "audio_codec.h"
#include "backlight.h"
#include "board.h"
#include "display/lvgl_display/lvgl_theme.h"
#include "makersg_ui.h"
#include "makersg_update.h"
#include "mcp_server.h"
#include "settings.h"
#include "wifi_board.h"

// Nối giao diện MakerSG (makersg_ui) với firmware. Base là lớp màn hình của bo: SpiLcdDisplay hoặc
// một lớp con của LcdDisplay. Các đối tượng LVGL của giao diện gốc không được tạo.
template <class Base>
class MakersgDisplay : public Base, private makersg_ui::Host {
public:
    using Base::Base;

    // Gọi trước SetupUI(). Không có cảm ứng thì giao diện bỏ nút và lời mời chạm.
    void SetTouch(bool present) { touch_ = present; }

    void SetupUI() override {
        if (this->setup_ui_called_) {
            return;
        }
        Display::SetupUI();
        DisplayLockGuard lock(this);
        const bool vi = strncmp(Lang::CODE, "vi", 2) == 0;
        Settings settings("makersg_ui", false);
        st_.character = settings.GetString("character") == "eyes" ? makersg_ui::Character::kEyes : makersg_ui::Character::kHexagon;
        // Giao diện vẽ cho nền tối. Chỉ dùng nền sáng khi người dùng đã tự chọn.
        if (Settings("display", false).GetString("theme").empty()) {
            this->current_theme_ = LvglThemeManager::GetInstance().GetTheme("dark");
        }
        st_.dark = this->current_theme_ != nullptr && this->current_theme_->name() == "dark";
        st_.title = Lang::Strings::INITIALIZING;
        st_.body = esp_app_get_description()->version;
#ifdef CONFIG_WAKE_WORD_DISPLAY_NAME
        st_.wake_word = CONFIG_WAKE_WORD_DISPLAY_NAME;
#endif
        strings_ = vi ? &makersg_ui::kStringsVi : &makersg_ui::kStringsEn;
        vietnamese_ = vi;
        Turn(settings.GetInt("rotation", 0));
        ui_ = std::make_unique<makersg_ui::Ui>(lv_screen_active(), this->width_, this->height_, touch_, *strings_,
                                               static_cast<makersg_ui::Host*>(this));
        BindFallbackFont();
        // LcdDisplay::SetPreviewImage dùng hai đối tượng này.
        this->emoji_box_ = lv_obj_create(lv_screen_active());
        lv_obj_add_flag(this->emoji_box_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_size(this->emoji_box_, 1, 1);
        lv_obj_remove_flag(this->emoji_box_, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_style_opa(this->emoji_box_, LV_OPA_TRANSP, 0);
        this->preview_image_ = lv_image_create(lv_screen_active());
        lv_obj_center(this->preview_image_);
        lv_obj_add_flag(this->preview_image_, LV_OBJ_FLAG_HIDDEN);
        Refresh();
    }

    void SetStatus(const char* status) override {
        DisplayLockGuard lock(this);
        Sync();
        status_ = status;
        note_.clear();
        Refresh();
    }

    void ShowNotification(const std::string& text, int duration_ms = 3000) override { ShowNotification(text.c_str(), duration_ms); }

    void ShowNotification(const char* text, int duration_ms = 3000) override {
        DisplayLockGuard lock(this);
        Sync();
        note_ = text;
        note_until_us_ = esp_timer_get_time() + static_cast<int64_t>(duration_ms) * 1000;
        Refresh();
    }

    bool SetEmotion(const char* emotion) override {
        DisplayLockGuard lock(this);
        Sync();
        const int index = makersg_ui::EmotionIndex(emotion);
        if (index >= 0) {
            emotion_ = index;
            icon_.clear();
        } else if (strcmp(emotion, "robot_2") != 0) {
            icon_ = emotion;  // tên biểu tượng của Application::Alert
        }
        Refresh();
        return true;
    }

    void SetChatMessage(const char* role, const char* content) override {
        DisplayLockGuard lock(this);
        Sync();
        const char* text = content != nullptr ? content : "";
        if (strcmp(role, "user") == 0) {
            me_ = text;
            ai_.clear();
        } else if (strcmp(role, "assistant") == 0) {
            ai_ = text;
        } else {
            system_ = text;
        }
        Refresh();
    }

    void RemoveChatMessage(const char* /*role*/, const char* content) override {
        DisplayLockGuard lock(this);
        if (content == nullptr) {
            return;
        }
        for (std::string* s : {&me_, &ai_, &system_}) {
            if (*s == content) {
                s->clear();
            }
        }
        Refresh();
    }

    void ClearChatMessages() override {
        DisplayLockGuard lock(this);
        me_.clear();
        ai_.clear();
        system_.clear();
        icon_.clear();
        Refresh();
    }

    void SetTheme(Theme* theme) override {
        DisplayLockGuard lock(this);
        Display::SetTheme(theme);
        st_.dark = theme->name() == "dark";
        BindFallbackFont();
        Refresh();
    }

    void UpdateStatusBar(bool update_all = false) override {
        auto& board = Board::GetInstance();
        auto& wifi = WifiManager::GetInstance();
        int level = 0;
        bool charging = false, discharging = false;
        const bool has_battery = board.GetBatteryLevel(level, charging, discharging);
        const int volume = board.GetAudioCodec()->output_volume();
        const time_t now = time(nullptr);
        const struct tm tm = *localtime(&now);

        bool alarm = false;
        {
            DisplayLockGuard lock(this);
            Sync();
            st_.muted = volume == 0;
            // Lần gọi đầu lúc khởi động chưa đo xong pin.
            if (has_battery && !update_all) {
                st_.battery = level;
                st_.charging = charging;
                const bool low = level <= 0 && discharging;
                alarm = low && !st_.battery_low;
                st_.battery_low = low;
                // Nhắc một lần khi còn 10%, đừng đợi tới lúc cạn.
                if (level > 10 || charging) {
                    battery_reminded_ = false;
                } else if (discharging && !low && !battery_reminded_) {
                    battery_reminded_ = true;
                    char text[64];
                    snprintf(text, sizeof(text), strings_->battery_soon, level);
                    note_ = text;
                    note_until_us_ = esp_timer_get_time() + 15 * 1000000LL;
                    alarm = true;
                }
            }
            st_.wifi = wifi.IsConfigMode() || wifi.IsConnected();
            st_.network = wifi.IsConnected() ? wifi.GetSsid() : "";
            offline_ticks_ = st_.wifi ? 0 : offline_ticks_ + 1;
            if (tm.tm_year >= 2025 - 1900) {
                char text[24];
                strftime(text, sizeof(text), "%H:%M", &tm);
                st_.clock = text;
                if (vietnamese_) {
                    static constexpr const char* kDays[] = {"CN", "Th 2", "Th 3", "Th 4", "Th 5", "Th 6", "Th 7"};
                    snprintf(text, sizeof(text), "%s, %d/%d", kDays[tm.tm_wday % 7], tm.tm_mday % 100, (tm.tm_mon + 1) % 100);
                } else {
                    strftime(text, sizeof(text), "%a, %d %b", &tm);
                }
                date_ = text;
            }
            Refresh();
            Dim();
        }
        WatchUpdate();
        if (alarm) {
            auto& app = Application::GetInstance();
            app.Schedule([&app]() { app.PlaySound(Lang::Sounds::OGG_LOW_BATTERY); });
        }
    }

    void SetCharacter(makersg_ui::Character character) {
        {
            DisplayLockGuard lock(this);
            if (st_.character == character) {
                return;
            }
            st_.character = character;
            Refresh();
        }
        Settings settings("makersg_ui", true);
        settings.SetString("character", character == makersg_ui::Character::kEyes ? "eyes" : "makersg");
    }

    // Xoay màn theo từng góc 90 độ. LVGL tự xoay toạ độ cảm ứng theo.
    void SetRotation(int quarter) {
        quarter &= 3;
        {
            DisplayLockGuard lock(this);
            if (quarter == quarter_) {
                return;
            }
            Turn(quarter);
            if (ui_ != nullptr) {
                ui_->Resize(this->width_, this->height_);
            }
        }
        Settings settings("makersg_ui", true);
        settings.SetInt("rotation", quarter);
    }

    // Để người dùng đổi nhân vật, xoay màn và cập nhật bằng lời nói. Bản không cảm ứng chỉ có cách này.
    void RegisterTools() {
        McpServer::GetInstance().AddTool("self.firmware.get_update",
                                         "Version of the new MakerSG firmware waiting to be installed, or `none`.", PropertyList(),
                                         [this](const PropertyList&) -> ReturnValue { return release_.version.empty() ? std::string("none") : release_.version; });
        McpServer::GetInstance().AddTool("self.firmware.install_update",
                                         "Install the waiting MakerSG firmware; the device restarts after about a minute. Ask the user and get a clear "
                                         "yes before calling this.",
                                         PropertyList(), [this](const PropertyList&) -> ReturnValue {
                                             if (release_.version.empty()) {
                                                 return false;
                                             }
                                             install_ = true;
                                             return true;
                                         });
        McpServer::GetInstance().AddTool("self.screen.rotate",
                                         "Rotate the screen. `mode` is `next` (turn 90 degrees), `flip` (upside down), `landscape` or `portrait`.",
                                         PropertyList({Property("mode", kPropertyTypeString)}), [this](const PropertyList& properties) -> ReturnValue {
                                             const auto mode = properties["mode"].value<std::string>();
                                             const bool landscape = this->width_ > this->height_;
                                             if (mode == "next") {
                                                 SetRotation(quarter_ + 1);
                                             } else if (mode == "flip") {
                                                 SetRotation(quarter_ + 2);
                                             } else if (mode != "landscape" && mode != "portrait") {
                                                 return false;
                                             } else if ((mode == "landscape") != landscape) {
                                                 SetRotation(quarter_ + 1);
                                             }
                                             return true;
                                         });
        McpServer::GetInstance().AddTool("self.screen.set_character",
                                         "Change the character shown on the screen. `character` is `makersg` (MakerSG, a hexagon face) or "
                                         "`eyes` (Đôi mắt, a pair of big eyes).",
                                         PropertyList({Property("character", kPropertyTypeString)}), [this](const PropertyList& properties) -> ReturnValue {
                                             const auto name = properties["character"].value<std::string>();
                                             if (name != "makersg" && name != "eyes") {
                                                 return false;
                                             }
                                             SetCharacter(name == "eyes" ? makersg_ui::Character::kEyes : makersg_ui::Character::kHexagon);
                                             return true;
                                         });
    }

    const makersg_ui::Ui* ui_for_test() const { return ui_.get(); }
    makersg_ui::Host& host_for_test() { return *this; }

private:
    using Screen = makersg_ui::Screen;

    // Máy vừa đổi trạng thái thì bỏ câu thoại cũ. Gọi trước khi ghi nội dung mới.
    void Sync() {
        const DeviceState now = Application::GetInstance().GetDeviceState();
        if (now == device_) {
            return;
        }
        if (now == kDeviceStateListening || now == kDeviceStateIdle || now == kDeviceStateConnecting || now == kDeviceStateNotifying) {
            me_.clear();
            ai_.clear();
        }
        if (now == kDeviceStateSpeaking || now == kDeviceStateListening || now == kDeviceStateConnecting) {
            system_.clear();
            icon_.clear();
            welcome_until_us_ = 0;
        }
        // Vừa kích hoạt xong: chỉ chỗ đổi ngôn ngữ, vì trợ lý mới trên xiaozhi.me mặc định nói tiếng Trung.
        if (now == kDeviceStateIdle && st_.screen == Screen::kCode) {
            welcome_until_us_ = esp_timer_get_time() + 20 * 1000000LL;
        }
        idle_since_us_ = esp_timer_get_time();
        WakeBacklight();
        device_ = now;
    }

    void Notice(bool alarm, int emotion, const std::string& title, const std::string& body) {
        st_.screen = Screen::kNotice;
        st_.alarm = alarm;
        st_.emotion = emotion;
        st_.title = title;
        st_.body = body;
    }

    static std::string FindCode(const std::string& text) {
        std::string run;
        for (const char c : text + " ") {
            if (isdigit(static_cast<unsigned char>(c))) {
                run += c;
            } else {
                if (run.size() >= 4 && run.size() <= 8) {
                    return run;
                }
                run.clear();
            }
        }
        return "";
    }

    void Boot() {
        st_.screen = Screen::kBoot;
        st_.title = !note_.empty() ? note_ : status_.empty() ? std::string(Lang::Strings::INITIALIZING) : status_;
        st_.body = esp_app_get_description()->version;
    }

    void Refresh() {
        if (ui_ == nullptr) {
            return;
        }
        if (!note_.empty() && esp_timer_get_time() > note_until_us_) {
            note_.clear();
        }
        const int confused = makersg_ui::EmotionIndex("confused");
        const bool alert = !icon_.empty() && !system_.empty();
        st_.date = note_.empty() ? date_ : note_;
        st_.alarm = false;
        switch (device_) {
            case kDeviceStateWifiConfiguring: {
                auto& wifi = WifiManager::GetInstance();
                st_.screen = Screen::kWifi;
                st_.ssid = wifi.GetApSsid();
                st_.url = wifi.GetApWebUrl();
                break;
            }
            case kDeviceStateConnecting:
                st_.screen = Screen::kConnecting;
                break;
            case kDeviceStateListening:
            case kDeviceStateAudioTesting:
                st_.screen = Screen::kListening;
                st_.me = me_;
                break;
            case kDeviceStateSpeaking:
            case kDeviceStateNotifying:
                st_.screen = Screen::kSpeaking;
                st_.me = me_;
                st_.ai = ai_;
                st_.emotion = emotion_;
                break;
            case kDeviceStateIdle:
                if (alert && icon_ == "cloud_off") {
                    Notice(true, confused, strings_->server_title, strings_->server_body);
                } else if (alert) {
                    Notice(true, confused, strings_->error_title, system_ + ". " + (touch_ ? strings_->retry_touch : strings_->retry_call));
                } else if (!system_.empty()) {
                    Notice(false, emotion_, status_, system_);
                } else if (esp_timer_get_time() < welcome_until_us_) {
                    Notice(false, makersg_ui::EmotionIndex("happy"), strings_->ready_title, strings_->ready_body);
                } else if (st_.battery_low) {
                    Notice(true, makersg_ui::EmotionIndex("sleepy"), Lang::Strings::BATTERY_LOW, strings_->plug_in);
                } else if (offline_ticks_ >= 3) {
                    Notice(true, confused, strings_->wifi_lost, strings_->wifi_retry);
                } else {
                    st_.screen = Screen::kIdle;
                }
                break;
            case kDeviceStateUpgrading:
                Notice(false, makersg_ui::EmotionIndex("thinking"), status_, system_);
                break;
            case kDeviceStateActivating: {
                const std::string code = icon_ == "link" ? FindCode(system_) : "";
                if (!code.empty()) {
                    st_.screen = Screen::kCode;
                    st_.code = code;
                } else if (alert) {
                    const bool loading = icon_ == "cloud_download" || icon_ == "download" || icon_ == "link";
                    if (icon_ == "cloud_off") {
                        Notice(true, confused, strings_->server_title, strings_->server_body);
                    } else {
                        Notice(!loading, loading ? makersg_ui::EmotionIndex("thinking") : confused, status_, system_);
                    }
                } else {
                    Boot();
                }
                break;
            }
            case kDeviceStateFatalError:
                Notice(true, confused, status_, system_);
                break;
            default:
                if (alert) {
                    Notice(true, confused, status_, system_);
                } else {
                    Boot();
                }
                break;
        }
        ui_->Update(st_);
    }

    void BindFallbackFont() {
        auto* theme = static_cast<LvglTheme*>(this->current_theme_);
        if (ui_ != nullptr && theme != nullptr && theme->text_font() != nullptr) {
            ui_->SetFallbackFont(theme->text_font()->font());
        }
    }

    // ---- thao tác trên màn. Chạy trong tác vụ LVGL nên việc nặng giao cho tác vụ chính. ----
    void OnTalk() override { Application::GetInstance().ToggleChatState(); }
    int GetVolume() override { return Board::GetInstance().GetAudioCodec()->output_volume(); }
    void OnVolume(int volume) override {
        // Kêu một tiếng để người dùng nghe được mức vừa chọn.
        auto& app = Application::GetInstance();
        app.Schedule([&app, volume]() {
            Board::GetInstance().GetAudioCodec()->SetOutputVolume(volume);
            app.PlaySound(Lang::Sounds::OGG_POPUP);
        });
    }
    int GetBrightness() override {
        auto* backlight = Board::GetInstance().GetBacklight();
        return backlight != nullptr ? backlight->brightness() : 100;
    }
    void OnBrightness(int brightness, bool done) override {
        Application::GetInstance().Schedule([brightness, done]() {
            if (auto* backlight = Board::GetInstance().GetBacklight()) {
                backlight->SetBrightness(brightness);
            }
            // SetBrightness(…, true) không lưu nếu đèn đã ở đúng mức đó, mà kéo thanh trượt thì luôn như vậy.
            if (done) {
                Settings settings("display", true);
                settings.SetInt("brightness", brightness);
            }
        });
    }
    void OnTheme(bool dark) override {
        Application::GetInstance().Schedule([this, dark]() {
            if (Theme* theme = LvglThemeManager::GetInstance().GetTheme(dark ? "dark" : "light")) {
                SetTheme(theme);
            }
        });
    }
    void OnCharacter(makersg_ui::Character character) override {
        Application::GetInstance().Schedule([this, character]() { SetCharacter(character); });
    }

    void OnUpdate() override { install_ = true; }
    void OnRotate() override {
        Application::GetInstance().Schedule([this]() { SetRotation(quarter_ + 1); });
    }
    void OnWifiSetup() override {
        Application::GetInstance().Schedule([]() { static_cast<WifiBoard&>(Board::GetInstance()).EnterWifiConfigMode(); });
    }
    void OnActive() override {
        idle_since_us_ = esp_timer_get_time();
        WakeBacklight();
    }

    // Gọi mỗi giây trong tác vụ chính. Hỏi bản mới sau khi máy rảnh nửa phút, rồi mỗi ngày một lần;
    // người dùng đã đồng ý thì đợi máy rảnh mới cập nhật.
    void WatchUpdate() {
        auto& app = Application::GetInstance();
        const int64_t now = esp_timer_get_time();
        if (updating_ || app.GetDeviceState() != kDeviceStateIdle || !WifiManager::GetInstance().IsConnected()) {
            return;
        }
        if (install_) {
            install_ = false;
            int level = 0;
            bool charging = false, discharging = false;
            if (Board::GetInstance().GetBatteryLevel(level, charging, discharging) && discharging && level <= 15) {
                ShowNotification(strings_->update_low, 8000);
                return;
            }
            updating_ = true;
            makersg_update::RunTask([this, &app, release = release_]() {
                // Thành công thì máy khởi động lại, không quay về đây.
                app.UpgradeFirmware(release.url, release.version, release.size);
                app.SetDeviceState(kDeviceStateIdle);
                updating_ = false;
            });
            return;
        }
        if (now < next_check_us_ || now - idle_since_us_ < 30 * 1000000LL) {
            return;
        }
        next_check_us_ = now + 60 * 60 * 1000000LL;  // hỏi không được thì một giờ sau hỏi lại
        makersg_update::RunTask([this, &app]() {
            auto found = makersg_update::Fetch(vietnamese_);
            if (!found) {
                return;
            }
            app.Schedule([this, release = *std::move(found)]() {
                next_check_us_ = esp_timer_get_time() + 24 * 60 * 60 * 1000000LL;
                DisplayLockGuard lock(this);
                release_ = makersg_update::IsNewer(release.version, esp_app_get_description()->version) ? release : makersg_update::Release{};
                st_.update = release_.version;
                st_.update_notes = release_.notes;
                Refresh();
            });
        });
    }

    void Turn(int quarter) {
        quarter &= 3;
        if (((quarter ^ quarter_) & 1) != 0) {
            std::swap(this->width_, this->height_);
        }
        quarter_ = quarter;
        lv_display_set_rotation(this->display_, static_cast<lv_display_rotation_t>(quarter));
    }

    // Chờ một phút không ai dùng thì giảm sáng: đỡ chói ban đêm, đỡ tốn pin.
    void Dim() {
        auto* backlight = Board::GetInstance().GetBacklight();
        if (dimmed_ || backlight == nullptr || st_.screen != Screen::kIdle || ui_ == nullptr || ui_->settings_open() ||
            esp_timer_get_time() - idle_since_us_ < 60 * 1000000LL) {
            return;
        }
        const int level = backlight->brightness();
        if (level > 12) {
            dimmed_ = true;
            backlight->SetBrightness(std::max(10, level / 4));
        }
    }
    void WakeBacklight() {
        if (dimmed_) {
            dimmed_ = false;
            Board::GetInstance().GetBacklight()->RestoreBrightness();
        }
    }

    std::unique_ptr<makersg_ui::Ui> ui_;
    const makersg_ui::Strings* strings_ = &makersg_ui::kStringsVi;
    makersg_ui::State st_;
    bool touch_ = false;
    int quarter_ = 0;  // số góc 90 độ đã xoay so với chiều gốc của bo
    bool vietnamese_ = true;
    DeviceState device_ = kDeviceStateUnknown;
    int emotion_ = 0;
    int offline_ticks_ = 0;
    std::string status_, note_, me_, ai_, system_, icon_, date_;
    int64_t note_until_us_ = 0;
    int64_t welcome_until_us_ = 0;
    int64_t idle_since_us_ = 0;
    bool battery_reminded_ = false;
    bool dimmed_ = false;
    makersg_update::Release release_;  // bản mới đang chờ, chỉ tác vụ chính ghi
    int64_t next_check_us_ = 0;
    std::atomic<bool> install_ = false, updating_ = false;
};
