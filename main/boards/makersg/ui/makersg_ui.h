#pragma once

#include <lvgl.h>
#include <src/misc/cache/instance/lv_image_cache.h>

#include <string>
#include <vector>

#include "sprites.h"

// Giao diện MakerSG cho Box AI. Phần này chỉ dùng LVGL, không gọi ESP-IDF, nên chạy và chụp được
// trên máy tính (tests/makersg_ui). Phần nối với firmware nằm ở makersg_display.h.
//
// Mọi hàm phải gọi khi đang giữ khoá LVGL.
namespace makersg_ui {

enum class Character { kHexagon, kEyes };

enum class Screen {
    kBoot,
    kWifi,        // mã QR vào Wi-Fi của máy
    kCode,        // mã kích hoạt
    kIdle,
    kConnecting,
    kListening,
    kSpeaking,
    kNotice,      // thông báo chung: lỗi, mất mạng, pin yếu, nâng cấp
    kSettings,
};

// Chữ do giao diện tự có. Chữ theo trạng thái máy lấy từ Lang::Strings.
struct Strings {
    const char* tap_me;        // nhân vật MakerSG, bản cảm ứng
    const char* tap_to_talk;   // Đôi mắt, bản cảm ứng
    const char* call;          // "Gọi" + từ đánh thức
    const char* or_boot;       // "hoặc bấm BOOT"
    const char* press_boot;    // khi không có từ đánh thức
    const char* first_setup;
    const char* wifi_title;
    const char* wifi_step1;
    const char* wifi_step2;
    const char* wifi_help;     // trang cài đặt không tự mở
    const char* code_title;
    const char* code_hint;
    const char* wait;
    const char* here;          // đang nghe mà chưa có chữ
    const char* listening;
    const char* speaking;
    const char* connecting;
    const char* settings;
    const char* dark;
    const char* light;
    const char* hexagon;
    const char* eyes;
    const char* plug_in;     // pin yếu
    const char* wifi_lost;
    const char* wifi_retry;
    const char* wifi_change;   // nút đổi Wi-Fi
    const char* wifi_confirm;  // chạm lần hai để xác nhận
    const char* volume;
    const char* brightness;
    const char* background;
    const char* rotate;
    const char* update;        // nút cập nhật firmware
    const char* update_title;
    const char* update_body;   // lời dặn, đứng trước phần "có gì mới"
    const char* update_later;
    const char* update_low;    // pin không đủ để cập nhật
    const char* character;
    const char* server_title;  // chưa nối được máy chủ
    const char* server_body;
    const char* error_title;
    const char* retry_touch;
    const char* retry_call;
    const char* battery_soon;  // pin còn ít, %d là phần trăm
    const char* ready_title;   // vừa kích hoạt xong
    const char* ready_body;
};
extern const Strings kStringsVi;
extern const Strings kStringsEn;

struct State {
    Screen screen = Screen::kBoot;
    Character character = Character::kHexagon;
    bool dark = true;
    int emotion = 0;            // chỉ số trong kEmotions
    std::string me;             // câu người dùng nói
    std::string ai;             // câu máy trả lời
    std::string title, body;    // kBoot, kNotice
    bool alarm = false;         // kNotice: tô đỏ
    std::string code;           // kCode
    std::string ssid, url;      // kWifi
    std::string wake_word;
    std::string clock, date;
    int battery = -1;           // 0..100, âm là không đo
    bool charging = false;
    bool battery_low = false;
    bool wifi = false;
    std::string network;        // tên Wi-Fi đang nối, hiện trong cài đặt
    bool muted = false;
    std::string update;         // số bản mới, rỗng là không có
    std::string update_notes;

    bool operator==(const State&) const = default;
};

// Việc người dùng làm trên màn, giao cho firmware xử lý.
class Host {
public:
    virtual ~Host() = default;
    virtual void OnTalk() = 0;  // giống nút BOOT
    virtual int GetVolume() = 0;
    virtual void OnVolume(int volume) = 0;
    virtual int GetBrightness() = 0;
    virtual void OnBrightness(int brightness, bool done) = 0;
    virtual void OnTheme(bool dark) = 0;
    virtual void OnCharacter(Character character) = 0;
    virtual void OnWifiSetup() = 0;
    virtual void OnUpdate() = 0;  // người dùng đồng ý cập nhật
    virtual void OnRotate() = 0;  // xoay màn thêm 90 độ
    virtual void OnActive() = 0;  // người dùng vừa chạm màn
};

int EmotionIndex(const char* name);  // -1 nếu không có

class Ui {
public:
    Ui(lv_obj_t* parent, int width, int height, bool touch, const Strings& strings, Host* host);
    ~Ui();
    Ui(const Ui&) = delete;
    Ui& operator=(const Ui&) = delete;

    // Phông dự phòng cho ký tự không có trong phông thương hiệu (chữ Hán, ký hiệu lạ).
    void SetFallbackFont(const lv_font_t* font);
    void Update(const State& state);
    void Resize(int width, int height);  // sau khi xoay màn
    const State& state() const { return state_; }
    bool settings_open() const { return settings_; }
    void OpenSettings();
    void CloseSettings();
    void Tick();  // bước chuyển động, tự chạy theo lv_timer

private:
    struct Palette {
        lv_color_t bg, card, fg, mut, br, on, sig, bad, track, fill, eye;
    };
    struct Layer {
        lv_obj_t* image = nullptr;
        lv_image_dsc_t dsc = {};
        uint8_t* pixels = nullptr;
        size_t capacity = 0;
        const Sprite* sprite = nullptr;
    };
    enum class Ring { kIdle, kConnecting, kListening, kSpeaking, kAlarm };
    enum FontId { kBody, kHelp, kBold20, kBold16, kBig24, kTitle, kClock, kClockSmall, kCode, kFontCount };
    static constexpr int kMaxLayers = 8;
    // Bốn khung hình: 320 x 240, 240 x 320, 320 x 480, 480 x 320.
    enum class Shape { kLand, kSlim, kPort, kWide };
    static Shape ShapeOf(int w, int h) { return h <= 240 ? Shape::kLand : w <= 240 ? Shape::kSlim : w > h ? Shape::kWide : Shape::kPort; }

    void Render();
    void RenderBoot();
    void RenderWifi();
    void RenderCode();
    void RenderIdle();
    void RenderConnecting();
    void RenderTalk(bool listening);
    void RenderNotice();
    void RenderSettings();
    void RenderUpdate();
    void BackButton(lv_event_cb_t cb);

    void TopBar(const char* left, bool gear);
    void Chip(int icon, const char* text, lv_color_t color);
    void Hexagon(const ActorSet& set, int x, int y, int emotion, Ring ring);
    // Đôi mắt. listening: mắt mở to đang nghe, bỏ qua emotion.
    void Eyes(const ActorSet& set, int x, int y, int emotion, lv_color_t color, bool speaking = false, bool listening = false);
    void Bars(int center_y);  // cột sóng khi đang nghe
    void Dots(int x, int y);
    std::string CallText() const;
    void Face(const ActorSet& set, int emotion, lv_color_t fg, lv_color_t red, lv_color_t blue,
              bool speaking);
    void ActorAt(const ActorSet& set, int x, int y);
    int AddLayer(const ActorSet& set, const Sprite& sprite, lv_color_t color);
    void SetLayer(int index, const Sprite& sprite);
    void Paginate(const std::string& text, const lv_font_t* font, int width, int max_height);
    void ShowPage();
    void TapWifi();

    lv_obj_t* Box(lv_obj_t* parent, int x, int y, int w, int h, lv_color_t color, int radius);
    lv_obj_t* Label(lv_obj_t* parent, const char* text, FontId font, lv_color_t color, int x, int y, int w,
                    lv_text_align_t align = LV_TEXT_ALIGN_LEFT);
    lv_obj_t* Middle(lv_obj_t* label, int y, int h);  // căn giữa theo chiều dọc trong khoảng y..y+h
    lv_obj_t* Icon(lv_obj_t* parent, const Sprite& sprite, lv_color_t color, int x, int y);
    lv_obj_t* Button(int x, int y, int w, int h, const char* text, int icon, bool primary,
                     lv_event_cb_t cb, FontId font = kBold20);
    // Thanh trượt cao, cả thanh là vùng chạm, nhãn nằm ngay trên thanh.
    struct Bar {
        lv_obj_t* value = nullptr;
        lv_obj_t* handle = nullptr;
        int x = 0, w = 0;
        int text_end = 0;  // mép phải của nhãn, tính từ đầu thanh
    };
    Bar Slider(int y, int h, int icon, const char* text, int value, lv_event_cb_t cb);
    void MoveBar(const Bar& bar, int value);
    // Ô chọn: hình ở trên, chữ ở dưới. Trả về nhãn chữ.
    lv_obj_t* Tile(int x, int y, int w, int h, const Sprite& picture, const char* text, bool on, lv_event_cb_t cb);
    void Pager(int x, int y);
    void QrCode(const std::string& text, int x, int y, int side);
    const lv_font_t* font(FontId id) const { return &fonts_[id]; }
    lv_font_t fonts_[kFontCount];

    static Ui* From(lv_event_t* e) { return static_cast<Ui*>(lv_event_get_user_data(e)); }

    int w_, h_;
    Shape shape_;
    const bool touch_;
    const Strings& str_;
    Host* const host_;
    State state_;
    bool settings_ = false;
    bool update_page_ = false;  // trang hỏi cập nhật, nằm trong cài đặt
    Palette pal_ = {};
    lv_obj_t* root_ = nullptr;
    lv_obj_t* back_ = nullptr;   // nền, sàn
    lv_obj_t* actor_ = nullptr;  // nhân vật
    lv_obj_t* front_ = nullptr;  // chữ, bong bóng, nút
    lv_timer_t* timer_ = nullptr;

    Layer layers_[kMaxLayers];
    int layer_count_ = 0;
    const ActorSet* set_ = nullptr;

    // chuyển động
    uint32_t tick_ = 0;
    int emotion_ = 0;
    int layer_eyes_ = -1, layer_mouth_ = -1, layer_spin_ = -1, layer_pulse_ = -1;
    bool speaking_ = false, listening_eyes_ = false, bobbing_ = false;
    int actor_y_ = 0;
    lv_obj_t* dots_[3] = {};
    lv_obj_t* bars_[9] = {};
    int bars_y_ = 0;

    // câu dài chia đoạn
    std::vector<std::string> pages_;
    size_t page_ = 0;
    uint32_t page_started_ = 0;
    lv_obj_t* page_label_ = nullptr;
    lv_obj_t* pager_ = nullptr;
    Bar volume_bar_, brightness_bar_;
    uint32_t talked_at_ = 0;
    lv_obj_t* wifi_label_ = nullptr;
    const char* wifi_text_ = "";
    uint32_t wifi_armed_at_ = 0;  // 0: chưa chạm lần đầu
    lv_obj_t* hint_label_ = nullptr;
    std::string hints_[2];
};

}  // namespace makersg_ui
