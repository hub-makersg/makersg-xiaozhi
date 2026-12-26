// Gọi makersg_display.h theo trình tự của application.cc và wifi_board.cc, kiểm màn hiện ra.
#include "makersg_display.h"

#include <cstdio>

using makersg_ui::Character;
using makersg_ui::Screen;

int FlowTest();

// Bản giả của makersg_update.cc: chạy ngay, trả lời theo biến này.
static std::optional<makersg_update::Release> server_answer;
static int asked = 0;
std::optional<makersg_update::Release> makersg_update::Fetch(bool) {
    ++asked;
    return server_answer;
}
void makersg_update::RunTask(std::function<void()> work) { work(); }

namespace {
int bad = 0;
#define CHECK(x)                                             \
    do {                                                     \
        if (!(x)) {                                          \
            ++bad;                                           \
            printf("LỖI flow dòng %d: %s\n", __LINE__, #x);  \
        }                                                    \
    } while (0)

struct Probe : MakersgDisplay<FakeLcd> {
    using MakersgDisplay::MakersgDisplay;
};

const makersg_ui::State& S(Probe& p) { return p.ui_for_test()->state(); }
Screen Now(Probe& p) { return S(p).screen; }

// Giống Application::Alert
void Alert(Probe& d, const char* status, const char* message, const char* emotion) {
    d.SetStatus(status);
    d.SetEmotion(emotion);
    d.SetChatMessage("system", message);
}
void Idle(Probe& d) {
    Application::GetInstance().state = kDeviceStateIdle;
    d.SetStatus("Chờ");
    d.ClearChatMessages();
    d.SetEmotion("neutral");
}
}  // namespace

int FlowTest() {
    lv_display_t* disp = lv_display_create(320, 240);
    lv_display_set_default(disp);
    auto& app = Application::GetInstance();
    auto& board = Board::GetInstance();
    auto& wifi = WifiManager::GetInstance();
    {
        Probe d(320, 240);
        d.SetTouch(true);
        d.RegisterTools();
        app.state = kDeviceStateStarting;
        d.SetEmotion("neutral");  // gọi trước SetupUI không được sập
        d.SetupUI();
        d.SetChatMessage("system", "s3-lcd-2.8-touch/2.6.0");
        CHECK(Now(d) == Screen::kBoot && S(d).title == Lang::Strings::INITIALIZING);
        d.UpdateStatusBar(true);
        d.ShowNotification("Đang quét Wi-Fi...", 30000);
        CHECK(Now(d) == Screen::kBoot && S(d).title == "Đang quét Wi-Fi...");

        app.state = kDeviceStateWifiConfiguring;
        wifi.config = true;
        Alert(d, "Chế độ cấu hình Wi-Fi", "Điểm phát sóng: MakerSG-A1B2 URL cấu hình: http://192.168.4.1", "gear");
        CHECK(Now(d) == Screen::kWifi && S(d).ssid == "MakerSG-A1B2");
        wifi.config = false;
        wifi.connected = true;

        app.state = kDeviceStateActivating;
        d.SetChatMessage("system", "");
        CHECK(d.SetEmotion("robot_2"));
        d.SetStatus("Đang kiểm tra phiên bản mới...");
        CHECK(Now(d) == Screen::kBoot && S(d).title == "Đang kiểm tra phiên bản mới...");
        Alert(d, "Lỗi", "Kiểm tra phiên bản mới thất bại, sẽ thử lại sau 10 giây", "cloud_off");
        CHECK(Now(d) == Screen::kNotice && S(d).alarm && S(d).title == makersg_ui::kStringsVi.server_title);
        d.SetStatus("Kích hoạt");
        Alert(d, "Kích hoạt", "xiaozhi.me\n482913", "link");
        CHECK(Now(d) == Screen::kCode && S(d).code == "482913");

        // Vừa kích hoạt: nhắc chọn tiếng Việt 20 giây rồi về màn chờ
        Idle(d);
        CHECK(Now(d) == Screen::kNotice && !S(d).alarm && S(d).title == makersg_ui::kStringsVi.ready_title);
        lv_tick_inc(21000);
        d.SetChatMessage("assistant", "Hãy nói \"Hi,ESP\" để đánh thức tôi.");
        CHECK(Now(d) == Screen::kIdle);
        d.ShowNotification("Phiên bản 2.6.0", 3000);
        CHECK(S(d).date == "Phiên bản 2.6.0");
        lv_tick_inc(3500);
        d.UpdateStatusBar();
        CHECK(S(d).date != "Phiên bản 2.6.0" && !S(d).clock.empty() && S(d).battery == 80);

        // Một lượt trò chuyện, nối tiếp lượt hai
        app.state = kDeviceStateConnecting;
        d.SetStatus("Đang kết nối...");
        d.SetEmotion("neutral");
        d.SetChatMessage("system", "");
        CHECK(Now(d) == Screen::kConnecting);
        app.state = kDeviceStateListening;
        d.SetStatus("Đang lắng nghe...");
        d.SetEmotion("neutral");
        CHECK(Now(d) == Screen::kListening && S(d).me.empty());
        d.SetChatMessage("user", "Mai có mưa không?");
        CHECK(S(d).me == "Mai có mưa không?");
        d.SetEmotion("happy");
        app.state = kDeviceStateSpeaking;
        d.SetStatus("Đang nói...");
        d.SetChatMessage("assistant", "Mai trời nắng.");
        CHECK(Now(d) == Screen::kSpeaking && S(d).ai == "Mai trời nắng." && S(d).me == "Mai có mưa không?");
        CHECK(S(d).emotion == makersg_ui::EmotionIndex("happy"));
        app.state = kDeviceStateListening;
        d.SetChatMessage("user", "Còn mốt?");  // chữ tới trước cả SetStatus
        d.SetStatus("Đang lắng nghe...");
        CHECK(S(d).me == "Còn mốt?" && Now(d) == Screen::kListening);

        // Lỗi máy chủ rồi tự hết
        Idle(d);
        Alert(d, "Lỗi", "Hết thời gian chờ phản hồi", "cancel");
        CHECK(Now(d) == Screen::kNotice && S(d).title == makersg_ui::kStringsVi.error_title);
        CHECK(S(d).body.find("Chạm để thử lại") != std::string::npos);
        d.UpdateStatusBar();
        CHECK(Now(d) == Screen::kNotice);
        app.state = kDeviceStateConnecting;
        d.SetStatus("Đang kết nối...");
        CHECK(Now(d) == Screen::kConnecting);
        Idle(d);
        CHECK(Now(d) == Screen::kIdle);

        // Mất mạng 3 giây mới báo, có mạng thì về màn chờ
        wifi.connected = false;
        d.UpdateStatusBar();
        CHECK(Now(d) == Screen::kIdle);
        d.UpdateStatusBar();
        d.UpdateStatusBar();
        CHECK(Now(d) == Screen::kNotice && S(d).title == "Mất Wi-Fi");
        wifi.connected = true;
        d.UpdateStatusBar();
        CHECK(Now(d) == Screen::kIdle);

        // Pin còn 10%: nhắc một lần, không chiếm màn hình
        board.level = 9;
        d.UpdateStatusBar();
        CHECK(Now(d) == Screen::kIdle && S(d).date == "Pin còn 9%, sạc sớm nhé");
        d.UpdateStatusBar();
        app.Drain();
        CHECK(app.sounds == 1);
        app.sounds = 0;

        // Chỉnh độ sáng phải lưu lại; để yên một phút thì tối bớt; chạm hoặc nói thì sáng lại đúng mức đã lưu
        makersg_ui::Host& host = d.host_for_test();
        host.OnBrightness(60, false);
        host.OnBrightness(60, true);
        app.Drain();
        CHECK(Settings::Store()["displaybrightness"] == "60");
        lv_tick_inc(61000);
        d.UpdateStatusBar();
        CHECK(board.light.value == 15);
        host.OnActive();
        CHECK(board.light.value == 60);
        lv_tick_inc(61000);
        d.UpdateStatusBar();
        CHECK(board.light.value == 15);
        app.state = kDeviceStateConnecting;
        d.SetStatus("Đang kết nối...");
        CHECK(board.light.value == 60);
        Idle(d);
        host.OnVolume(40);
        app.Drain();
        CHECK(board.codec.volume == 40 && app.sounds == 1);
        app.sounds = 0;
        host.OnWifiSetup();
        app.Drain();
        CHECK(WifiBoard::setups() == 1);

        // Pin cạn: báo, kêu đúng một lần, cắm sạc thì hết
        board.level = 0;
        d.UpdateStatusBar();
        d.UpdateStatusBar();
        app.Drain();
        CHECK(Now(d) == Screen::kNotice && app.sounds == 1);
        board.charging = true;
        board.discharging = false;
        d.UpdateStatusBar();
        CHECK(Now(d) == Screen::kIdle && S(d).charging);
        board.level = 80;
        board.charging = false;
        board.discharging = true;

        // Nâng cấp
        Alert(d, "Nâng cấp OTA", "Hệ thống đang nâng cấp...", "download");
        app.state = kDeviceStateUpgrading;
        d.SetChatMessage("system", "42% 120KB/s");
        CHECK(Now(d) == Screen::kNotice && !S(d).alarm && S(d).body == "42% 120KB/s");
        Idle(d);

        // Đổi nhân vật bằng lời nói: lưu lại và đổi nền theo
        PropertyList args({Property("character", kPropertyTypeString)});
        CHECK(S(d).character == Character::kHexagon && S(d).dark);
        args.p[0].v = "eyes";
        CHECK(McpServer::GetInstance().Call("self.screen.set_character", args));
        CHECK(S(d).character == Character::kEyes && S(d).dark);
        args.p[0].v = "xe tăng";
        CHECK(!McpServer::GetInstance().Call("self.screen.set_character", args));
        CHECK(Settings::Store()["makersg_uicharacter"] == "eyes");
        app.Drain();

        // Cập nhật: hỏi khi máy rảnh nửa phút, chỉ cài khi người dùng đồng ý
        using makersg_update::IsNewer;
        CHECK(IsNewer("2.6.0.2", "2.6.0.1") && IsNewer("2.7.0", "2.6.0.9") && IsNewer("2.6.0.1", "2.6.0") && IsNewer("2.10.0", "2.9.9"));
        CHECK(!IsNewer("2.6.0.1", "2.6.0.1") && !IsNewer("2.6.0", "2.6.0.1") && !IsNewer("", "2.6.0") && !IsNewer("3.x", "2.6.0") && !IsNewer("3..1", "2.6.0"));
        auto& mcp = McpServer::GetInstance();
        const auto second = [&](int n) {
            for (int i = 0; i < n; ++i) {
                lv_tick_inc(1000);
                d.UpdateStatusBar();
                app.Drain();
            }
        };
        server_answer.reset();
        Idle(d);
        second(3700);
        CHECK(asked > 0 && S(d).update.empty());  // máy chủ không trả lời thì thôi, giờ sau hỏi lại
        asked = 0;
        server_answer = makersg_update::Release{"2.6.0.1", "https://makersg.com/firmware/xiaozhi/x.bin", 10, ""};
        second(3700);
        CHECK(asked == 1 && S(d).update.empty());  // đang dùng bản mới nhất
        server_answer = makersg_update::Release{"2.6.0.2", "https://makersg.com/firmware/xiaozhi/y.bin", 3207488, "Loa rõ hơn."};
        second(3700);
        CHECK(asked == 1);  // hỏi được rồi thì mai mới hỏi lại
        CHECK(!mcp.Call("self.firmware.install_update"));
        second(24 * 3600);
        CHECK(asked == 2 && S(d).update == "2.6.0.2" && S(d).update_notes == "Loa rõ hơn." && app.upgraded.empty());
        CHECK(std::get<std::string>(mcp.tools.at("self.firmware.get_update")({})) == "2.6.0.2");
        app.state = kDeviceStateSpeaking;
        CHECK(mcp.Call("self.firmware.install_update"));
        second(3);
        CHECK(app.upgraded.empty());  // đang nói thì đợi
        Idle(d);
        board.level = 9;
        second(1);
        CHECK(app.upgraded.empty() && S(d).date == makersg_ui::kStringsVi.update_low);  // pin yếu thì không cài
        board.level = 80;
        d.host_for_test().OnUpdate();
        second(1);
        CHECK(app.upgraded == "https://makersg.com/firmware/xiaozhi/y.bin" && app.upgrade_size == 3207488 && app.state == kDeviceStateIdle);
        second(10);

        // Xoay màn: bằng nút, bằng lời nói, và lưu lại
        d.host_for_test().OnRotate();
        app.Drain();
        CHECK(lv_display_get_rotation(disp) == LV_DISPLAY_ROTATION_90 && lv_display_get_horizontal_resolution(disp) == 240);
        CHECK(d.width_ == 240 && d.height_ == 320);
        lv_obj_update_layout(lv_screen_active());
        int full = 0;  // gốc của giao diện phải phủ kín màn đã xoay
        for (uint32_t i = 0; i < lv_obj_get_child_count(lv_screen_active()); ++i) {
            const lv_obj_t* o = lv_obj_get_child(lv_screen_active(), static_cast<int32_t>(i));
            full += lv_obj_get_width(o) == 240 && lv_obj_get_height(o) == 320;
        }
        CHECK(full == 1);
        CHECK(Settings::Store()["makersg_uirotation"] == "1");
        PropertyList turn({Property("mode", kPropertyTypeString)});
        const auto say = [&](const char* mode) { turn.p[0].v = mode; return McpServer::GetInstance().Call("self.screen.rotate", turn); };
        CHECK(say("landscape") && lv_display_get_rotation(disp) == LV_DISPLAY_ROTATION_180 && d.width_ == 320);
        CHECK(say("landscape") && lv_display_get_rotation(disp) == LV_DISPLAY_ROTATION_180);
        CHECK(say("flip") && lv_display_get_rotation(disp) == LV_DISPLAY_ROTATION_0);
        CHECK(!say("nghiêng"));
        CHECK(say("portrait") && say("next") && say("next") && lv_display_get_rotation(disp) == LV_DISPLAY_ROTATION_270 && d.width_ == 240);
    }
    {
        Probe d(320, 240);  // khởi động lại, nhớ nhân vật
        app.state = kDeviceStateStarting;
        d.SetupUI();
        CHECK(S(d).character == Character::kEyes && S(d).dark);
        CHECK(lv_display_get_rotation(disp) == LV_DISPLAY_ROTATION_270 && d.width_ == 240 && d.height_ == 320);  // và nhớ chiều màn
        Settings::Store()["displaytheme"] = "light";
        d.SetTheme(LvglThemeManager::GetInstance().GetTheme("light"));
        CHECK(!S(d).dark);
    }
    {
        Probe d(320, 240);  // người dùng đã chọn nền sáng thì giữ nền sáng
        d.SetupUI();
        CHECK(!S(d).dark);
    }
    lv_display_delete(disp);
    printf(bad ? "flow: %d LỖI\n" : "flow: ĐẠT\n", bad);
    return bad;
}
