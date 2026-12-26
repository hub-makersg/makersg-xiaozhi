// Chạy giao diện MakerSG trên máy tính, chụp từng màn và thử thao tác chạm.
//   preview <thư mục ra>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

#include "makersg_ui.h"

using namespace makersg_ui;

int FlowTest();  // flow_test.cc

static int failures = 0;
#define CHECK(x)                                        \
    do {                                                \
        if (!(x)) {                                     \
            ++failures;                                 \
            printf("LỖI dòng %d: %s\n", __LINE__, #x);  \
        }                                               \
    } while (0)

struct TestHost : Host {
    int talk = 0, volume = 70, brightness = 85, done = 0, wifi = 0, active = 0, rotate = 0, update = 0;
    std::function<void(bool)> theme;
    std::function<void(Character)> character;
    void OnTalk() override { ++talk; }
    int GetVolume() override { return volume; }
    void OnVolume(int v) override { volume = v; }
    int GetBrightness() override { return brightness; }
    void OnBrightness(int b, bool d) override { brightness = b; done += d; }
    void OnTheme(bool d) override { theme(d); }
    void OnCharacter(Character c) override { character(c); }
    void OnWifiSetup() override { ++wifi; }
    void OnRotate() override { ++rotate; }
    void OnUpdate() override { ++update; }
    void OnActive() override { ++active; }
};

static lv_point_t finger;
static bool pressed = false;

struct Rig {
    int w, h;
    std::vector<uint16_t> fb, buf;
    lv_display_t* disp;
    lv_indev_t* indev;
    Rig(int width, int height) : w(width), h(height), fb(width * height), buf(width * 40) {
        disp = lv_display_create(w, h);
        lv_display_set_user_data(disp, this);
        lv_display_set_buffers(disp, buf.data(), nullptr, buf.size() * 2, LV_DISPLAY_RENDER_MODE_PARTIAL);
        lv_display_set_flush_cb(disp, [](lv_display_t* d, const lv_area_t* a, uint8_t* px) {
            Rig* r = static_cast<Rig*>(lv_display_get_user_data(d));
            const auto* p = reinterpret_cast<const uint16_t*>(px);
            for (int y = a->y1; y <= a->y2; ++y) {
                for (int x = a->x1; x <= a->x2; ++x) {
                    r->fb[y * r->w + x] = *p++;
                }
            }
            lv_display_flush_ready(d);
        });
        lv_display_set_default(disp);
        indev = lv_indev_create();
        lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
        lv_indev_set_display(indev, disp);
        lv_indev_set_read_cb(indev, [](lv_indev_t*, lv_indev_data_t* d) {
            d->point = finger;
            d->state = pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
        });
    }
    ~Rig() {
        lv_indev_delete(indev);
        lv_display_delete(disp);
    }
    void Run(int ms) {
        for (int t = 0; t < ms; t += 5) {
            lv_tick_inc(5);
            lv_timer_handler();
        }
    }
    void Tap(int x, int y) {
        finger = {x, y};
        pressed = true;
        Run(80);
        pressed = false;
        Run(80);
    }
    void Save(const std::string& path) {
        FILE* f = fopen(path.c_str(), "wb");
        fprintf(f, "P6 %d %d 255\n", w, h);
        for (uint16_t c : fb) {
            const unsigned char rgb[3] = {static_cast<unsigned char>((c >> 11) * 255 / 31), static_cast<unsigned char>((c >> 5 & 63) * 255 / 63),
                                          static_cast<unsigned char>((c & 31) * 255 / 31)};
            fwrite(rgb, 1, 3, f);
        }
        fclose(f);
    }
};

// Mọi nhãn phải nằm trong màn và không đè lên nhãn khác.
static void CheckLabels(lv_obj_t* o, int w, int h, std::vector<std::pair<lv_area_t, std::string>>& seen, const std::string& where) {
    if (lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN)) {
        return;
    }
    if (lv_obj_check_type(o, &lv_label_class) && lv_label_get_text(o)[0] != '\0') {
        lv_area_t a;
        lv_obj_get_coords(o, &a);
        lv_point_t size;
        lv_text_get_size(&size, lv_label_get_text(o), lv_obj_get_style_text_font(o, LV_PART_MAIN), lv_obj_get_style_text_letter_space(o, LV_PART_MAIN), 0, lv_obj_get_width(o), LV_TEXT_FLAG_NONE);
        const auto align = lv_obj_get_style_text_align(o, LV_PART_MAIN);
        const int slack = lv_area_get_width(&a) - size.x;
        a.x1 += align == LV_TEXT_ALIGN_CENTER ? slack / 2 : align == LV_TEXT_ALIGN_RIGHT ? slack : 0;
        a.x2 = a.x1 + size.x - 1;
        const std::string text = lv_label_get_text(o);
        if (a.x1 < 0 || a.y1 < 0 || a.x2 >= w || a.y2 >= h) {
            ++failures;
            printf("LỖI %s: chữ tràn màn: %s\n", where.c_str(), text.c_str());
        }
        for (const auto& [b, other] : seen) {
            const int dx = std::min(a.x2, b.x2) - std::max(a.x1, b.x1), dy = std::min(a.y2, b.y2) - std::max(a.y1, b.y1);
            if (dx > 2 && dy > 6) {
                ++failures;
                printf("LỖI %s: \"%s\" đè lên \"%s\"\n", where.c_str(), text.c_str(), other.c_str());
            }
        }
        seen.emplace_back(a, text);
    }
    for (uint32_t i = 0; i < lv_obj_get_child_count(o); ++i) {
        CheckLabels(lv_obj_get_child(o, static_cast<int32_t>(i)), w, h, seen, where);
    }
}

// Tâm của nhãn đang hiện chữ này, để chạm mà không phải ghi cứng toạ độ.
static lv_point_t Find(lv_obj_t* o, const std::string& text) {
    if (lv_obj_check_type(o, &lv_label_class) && text == lv_label_get_text(o)) {
        lv_area_t a;
        lv_obj_get_coords(o, &a);
        return {(a.x1 + a.x2) / 2, (a.y1 + a.y2) / 2};
    }
    for (uint32_t i = 0; i < lv_obj_get_child_count(o); ++i) {
        const lv_point_t p = Find(lv_obj_get_child(o, static_cast<int32_t>(i)), text);
        if (p.x >= 0) {
            return p;
        }
    }
    return {-1, -1};
}

static size_t Used() {
    lv_mem_monitor_t m;
    lv_mem_monitor(&m);
    return m.total_size - m.free_size;
}

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    const std::string out = argc > 1 ? argv[1] : ".";
    // Tham số thứ hai "en" để thử chữ tiếng Anh
    const Strings& strings = argc > 2 ? kStringsEn : kStringsVi;
    lv_init();
    const std::string kLong =
        "Vo gạo nhẹ tay hai lần, ngâm 15 phút rồi mới nấu. Cơm chín thì ủ thêm 10 phút nữa, rồi xới nhẹ cho tơi. Nếu thích dẻo hơn, "
        "bạn thêm một chút nước và vài giọt dầu ăn trước khi bấm nút nhé.";
    struct Panel {
        int w, h;
        const char* name;
    };
    for (const Panel panel : {Panel{320, 240, "28"}, Panel{320, 480, "35"}, Panel{240, 320, "28d"}, Panel{480, 320, "35n"}}) {
        for (const Character who : {Character::kHexagon, Character::kEyes}) {
            for (const bool touch : {true, false}) {
                Rig rig(panel.w, panel.h);
                TestHost host;
                // Tạo ở chiều ngược lại rồi mới xoay sang, để thử luôn đường xoay màn.
                auto* ui = new Ui(lv_screen_active(), rig.h, rig.w, touch, strings, &host);
                ui->Resize(rig.w, rig.h);
                const auto tap = [&](const char* text) {
                    const lv_point_t p = Find(lv_screen_active(), text);
                    CHECK(p.x >= 0);
                    rig.Tap(p.x, p.y);
                };
                State s;
                s.character = who;
                s.clock = "14:30";
                s.date = "Th 7, 26/12";
                s.battery = 80;
                s.wifi = true;
                s.wake_word = "Hi, ESP";
                s.network = "Wi-Fi nhà mình 2.4G";
                s.emotion = EmotionIndex("happy");
                const std::string pre = out + "/" + panel.name + (who == Character::kHexagon ? "a" : "b") + (touch ? "t" : "n") + "-";
                const auto shot = [&](const char* name, int ms = 400) {
                    ui->Update(s);
                    rig.Run(ms);
                    rig.Save(pre + name + ".ppm");
                    std::vector<std::pair<lv_area_t, std::string>> seen;
                    CheckLabels(lv_screen_active(), rig.w, rig.h, seen, pre.substr(out.size() + 1) + name);
                };
                host.theme = [&](bool d) { s.dark = d; ui->Update(s); };
                host.character = [&](Character c) { s.character = c; ui->Update(s); };

                s.screen = Screen::kIdle;
                shot("idle");
                if (!touch) {
                    rig.Tap(80, 120);
                    CHECK(host.talk == 0);
                    delete ui;
                    continue;
                }
                // Chạm ngay giữa khuôn mặt, vùng nền và nút đều phải nhận.
                rig.Tap(80, 140);
                CHECK(host.talk == 1 && host.active > 0);
                shot("idle-hint", 6500);
                rig.Tap(80, 140);  // chạm hai cái liền chỉ tính một
                CHECK(host.talk == 1 || host.talk == 2);
                const int once = host.talk;
                rig.Run(800);
                rig.Tap(rig.w / 2 + 70, rig.h - 26);
                rig.Tap(rig.w / 2 + 70, rig.h - 26);
                CHECK(host.talk == once + 1);
                rig.Run(800);
                s.dark = !s.dark;
                shot("idle-alt");
                s.dark = !s.dark;

                s.screen = Screen::kBoot;
                s.title = "Đang khởi tạo...";
                s.body = "2.6.0";
                shot("boot");
                s.screen = Screen::kWifi;
                s.ssid = "MakerSG-A1B2";
                s.url = "http://192.168.4.1";
                shot("wifi");
                s.screen = Screen::kCode;
                s.code = "123456";
                shot("code");
                const int before = host.talk;
                rig.Tap(80, 140);
                CHECK(host.talk == before);
                s.screen = Screen::kConnecting;
                shot("connect");
                s.screen = Screen::kListening;
                shot("listen0");
                s.me = "Mai có mưa không?";
                shot("listen", 700);
                s.screen = Screen::kSpeaking;
                s.ai = "Mai trời nắng, bạn cứ phơi đồ nhé.";
                shot("speak");
                s.me = "Nấu cơm sao cho dẻo mà không bị nhão, chỉ tôi từng bước với";
                s.ai = kLong;
                shot("long1");
                rig.Run(9000);
                rig.Save(pre + "long2.ppm");
                for (int i = 0; i < kEmotionCount; ++i) {
                    s.emotion = i;
                    s.me = "Kể chuyện đi";
                    s.ai = kEmotions[i];
                    shot((std::string("face-") + kEmotions[i]).c_str(), 150);
                }
                s.emotion = EmotionIndex("confused");
                s.screen = Screen::kNotice;
                s.alarm = true;
                s.wifi = false;
                s.title = "Mất Wi-Fi";
                s.body = strings.wifi_retry;
                shot("nowifi");
                s.title = strings.ready_title;
                s.body = strings.ready_body;
                s.alarm = false;
                s.emotion = EmotionIndex("happy");
                shot("ready");
                s.alarm = true;
                s.emotion = EmotionIndex("confused");
                s.title = strings.server_title;
                s.body = strings.server_body;
                shot("server");
                s.wifi = true;
                s.title = "Lỗi";
                s.body = "Kiểm tra phiên bản mới thất bại, sẽ thử lại sau 10 giây: https://api.tenclass.net/xiaozhi/ota/ không trả lời, vui lòng kiểm tra mạng";
                shot("error");
                s.emotion = EmotionIndex("sleepy");
                s.title = "Pin yếu";
                s.body = "Cắm sạc giúp tôi nhé";
                s.battery = 4;
                s.battery_low = true;
                shot("low");
                s.alarm = false;
                s.battery_low = false;
                s.battery = 80;
                s.emotion = EmotionIndex("thinking");
                s.title = "Nâng cấp OTA";
                s.body = "42% 120KB/s";
                shot("upgrade");
                s.battery = 60;
                s.battery_low = false;
                s.alarm = false;
                s.charging = s.muted = true;
                s.screen = Screen::kIdle;
                s.emotion = 0;
                shot("idle-charge");
                s.charging = s.muted = false;
                ui->Update(s);
                rig.Run(50);

                // Cài đặt: mở bằng nút, kéo âm lượng, đổi nền, đổi nhân vật, quay lại.
                const int talk = host.talk;
                rig.Tap(rig.w - 48, 34);  // lệch sang biểu tượng Wi-Fi vẫn mở được
                CHECK(ui->settings_open());
                CHECK(host.talk == talk);
                {
                    std::vector<std::pair<lv_area_t, std::string>> seen;
                    CheckLabels(lv_screen_active(), rig.w, rig.h, seen, pre + "settings");
                }
                rig.Save(pre + "settings.ppm");
                rig.Tap(12 + (rig.w - 24) / 4, Find(lv_screen_active(), strings.volume).y);
                CHECK(host.volume > 15 && host.volume < 35);
                rig.Tap(14, Find(lv_screen_active(), strings.brightness).y);
                CHECK(host.brightness == 5 && host.done == 1);
                const bool dark = s.dark;
                tap(dark ? strings.dark : strings.light);
                CHECK(s.dark != dark && ui->settings_open());
                tap(who == Character::kHexagon ? strings.eyes : strings.hexagon);
                CHECK(s.character != who && ui->settings_open());
                rig.Save(pre + "settings-other.ppm");
                tap(strings.rotate);
                CHECK(host.rotate == 1 && ui->settings_open());
                // Đổi Wi-Fi: chạm một lần chỉ hỏi lại, quá 4 giây thì huỷ, chạm hai lần mới làm.
                lv_point_t w = Find(lv_screen_active(), "Wi-Fi");
                if (w.x < 0) {
                    w = Find(lv_screen_active(), strings.wifi_change);
                }
                CHECK(w.x > 0);
                rig.Tap(w.x, w.y);
                CHECK(host.wifi == 0);
                rig.Save(pre + "settings-confirm.ppm");
                rig.Run(4500);
                rig.Tap(w.x, w.y);
                CHECK(host.wifi == 0);
                rig.Tap(w.x, w.y);
                CHECK(host.wifi == 1 && !ui->settings_open());
                ui->OpenSettings();
                rig.Run(100);
                rig.Tap(24, 20);
                CHECK(!ui->settings_open());
                CHECK(host.talk == talk);
                ui->OpenSettings();
                rig.Run(31000);
                CHECK(!ui->settings_open());  // bỏ quên 30 giây thì tự thoát
                // Có bản mới: chấm ở nút cài đặt, hỏi lại rồi mới cập nhật.
                s.update = "2.6.0.2";
                s.update_notes = "Loa rõ hơn khi vặn to, sửa lỗi mất Wi-Fi sau khi khởi động lại.";
                shot("idle-update");
                rig.Tap(rig.w - 48, 34);
                shot("settings-update");
                tap(strings.update);
                CHECK(host.update == 0 && ui->settings_open());
                shot("update");
                tap(strings.update_later);
                CHECK(host.update == 0 && ui->settings_open());
                tap(strings.update);
                tap(strings.update);
                CHECK(host.update == 1 && !ui->settings_open());
                s.update.clear();
                // Đang mở cài đặt mà máy bị gọi thì phải thoát ra màn nghe.
                ui->OpenSettings();
                s.screen = Screen::kListening;
                ui->Update(s);
                CHECK(!ui->settings_open());

                // Đổi màn nhiều lần không được rò bộ nhớ.
                size_t base = 0;
                for (int i = 0; i < 40; ++i) {
                    for (const Screen sc : {Screen::kIdle, Screen::kConnecting, Screen::kListening, Screen::kSpeaking}) {
                        s.screen = sc;
                        s.emotion = i % kEmotionCount;
                        s.ai = i % 2 ? kLong : "Ngắn thôi.";
                        s.character = i % 4 < 2 ? Character::kHexagon : Character::kEyes;
                        ui->Update(s);
                        rig.Run(20);
                    }
                    if (i == 23) {
                        base = Used();
                    }
                }
                const size_t end = Used();
                printf("%s bộ nhớ LVGL: %zu -> %zu byte\n", pre.c_str() + out.size() + 1, base, end);
                CHECK(end < base + 4096);
                delete ui;
            }
        }
    }
    failures += FlowTest();
    printf(failures ? "%d LỖI\n" : "ĐẠT\n", failures);
    return failures != 0;
}
