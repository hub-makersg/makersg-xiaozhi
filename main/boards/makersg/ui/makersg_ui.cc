// Giao diện MakerSG cho Box AI. © 2026 MakerSG, giấy phép MIT.
#include "makersg_ui.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <iterator>

LV_FONT_DECLARE(font_makersg_text_22);
LV_FONT_DECLARE(font_makersg_text_18);
LV_FONT_DECLARE(font_makersg_bold_20);
LV_FONT_DECLARE(font_makersg_bold_16);
LV_FONT_DECLARE(font_makersg_big_24);
LV_FONT_DECLARE(font_makersg_title_24);
LV_FONT_DECLARE(font_makersg_clock_34);
LV_FONT_DECLARE(font_makersg_clock_52);
LV_FONT_DECLARE(font_makersg_clock_88);
LV_FONT_DECLARE(font_makersg_code_38);

// Bộ tạo mã QR của Project Nayuki (MIT). Firmware đã có sẵn một bản trong esp_emote_gfx; bật thêm
// LV_USE_QRCODE thì trùng tên hàm lúc liên kết, nên gọi thẳng bản đó.
extern "C" {
bool qrcodegen_encodeText(const char* text, uint8_t temp[], uint8_t qrcode[], int ecl, int min_version, int max_version, int mask, bool boost_ecl);
int qrcodegen_getSize(const uint8_t qrcode[]);
bool qrcodegen_getModule(const uint8_t qrcode[], int x, int y);
}

namespace makersg_ui {

const Strings kStringsVi = {
    .tap_me = "Chạm vào tôi để nói",
    .tap_to_talk = "Chạm để nói",
    .call = "Gọi",
    .or_boot = "hoặc bấm BOOT",
    .press_boot = "Bấm BOOT để nói",
    .first_setup = "Cài đặt lần đầu",
    .wifi_title = "Nối Wi-Fi",
    .wifi_step1 = "1. Quét mã này",
    .wifi_step2 = "2. Chọn Wi-Fi nhà bạn",
    .wifi_help = "Không tự mở?",
    .code_title = "Kích hoạt",
    .code_hint = "Quét mã, đăng nhập, nhập số này",
    .wait = "Chờ một chút nhé",
    .here = "Tôi nghe đây",
    .listening = "Đang nghe",
    .speaking = "Đang nói",
    .connecting = "Đang kết nối",
    .settings = "Cài đặt",
    .dark = "Tối",
    .light = "Sáng",
    .hexagon = "MakerSG",
    .eyes = "Đôi mắt",
    .plug_in = "Cắm sạc giúp tôi nhé",
    .wifi_lost = "Mất Wi-Fi",
    .wifi_retry = "Đang thử nối lại. Đổi Wi-Fi: giữ nút BOOT 3 giây.",
    .wifi_change = "Đổi Wi-Fi",
    .wifi_confirm = "Chạm lại",
    .volume = "Âm lượng",
    .brightness = "Độ sáng",
    .background = "Nền",
    .rotate = "Xoay",
    .update = "Cập nhật",
    .update_title = "Có bản mới",
    .update_body = "Mất khoảng một phút, đừng rút điện.",
    .update_later = "Để sau",
    .update_low = "Pin yếu, cắm sạc rồi cập nhật",
    .character = "Nhân vật",
    .server_title = "Chưa nối được máy chủ",
    .server_body = "Kiểm tra Wi-Fi có mạng không. Máy tự thử lại.",
    .error_title = "Có trục trặc",
    .retry_touch = "Chạm để thử lại.",
    .retry_call = "Bấm BOOT để thử lại.",
    .battery_soon = "Pin còn %d%%, sạc sớm nhé",
    .ready_title = "Kích hoạt xong",
    .ready_body = "Máy trả lời tiếng Trung? Vào xiaozhi.me, chọn tiếng Việt cho trợ lý.",
};

const Strings kStringsEn = {
    .tap_me = "Tap me to talk",
    .tap_to_talk = "Tap to talk",
    .call = "Say",
    .or_boot = "or press BOOT",
    .press_boot = "Press BOOT to talk",
    .first_setup = "First setup",
    .wifi_title = "Join Wi-Fi",
    .wifi_step1 = "1. Scan code",
    .wifi_step2 = "2. Pick your Wi-Fi",
    .wifi_help = "No page?",
    .code_title = "Activate",
    .code_hint = "Scan, sign in, then enter this number",
    .wait = "One moment",
    .here = "I'm listening",
    .listening = "Listening",
    .speaking = "Speaking",
    .connecting = "Connecting",
    .settings = "Settings",
    .dark = "Dark",
    .light = "Light",
    .hexagon = "MakerSG",
    .eyes = "Eyes",
    .plug_in = "Please plug me in",
    .wifi_lost = "Wi-Fi lost",
    .wifi_retry = "Reconnecting. To change Wi-Fi, hold BOOT for 3 seconds.",
    .wifi_change = "Wi-Fi",
    .wifi_confirm = "Tap again",
    .volume = "Volume",
    .brightness = "Brightness",
    .background = "Theme",
    .rotate = "Rotate",
    .update = "Update",
    .update_title = "New version",
    .update_body = "Takes about a minute, keep it powered.",
    .update_later = "Later",
    .update_low = "Battery low, charge first",
    .character = "Character",
    .server_title = "Server not reachable",
    .server_body = "Check that your Wi-Fi has internet. Retrying.",
    .error_title = "Something went wrong",
    .retry_touch = "Tap to try again.",
    .retry_call = "Press BOOT to try again.",
    .battery_soon = "Battery %d%%, charge soon",
    .ready_title = "Activated",
    .ready_body = "Wrong language? Open xiaozhi.me and set the assistant's language.",
};

namespace {

constexpr int kTickMs = 110;

// Mặt đang nhắm hoặc nheo mắt thì không chớp.
bool CanBlink(int emotion) {
    for (const char* closed : {"laughing", "funny", "crying", "loving", "cool", "relaxed", "delicious", "sleepy"}) {
        if (strcmp(kEmotions[emotion], closed) == 0) {
            return false;
        }
    }
    return true;
}

const lv_color_t kLogoSteel = LV_COLOR_MAKE(0x4c, 0x6e, 0x8a);
const lv_color_t kSteel = LV_COLOR_MAKE(0x90, 0xaa, 0xc1);
const lv_color_t kInk = LV_COLOR_MAKE(0x0f, 0x19, 0x2a);

void Decode(const uint8_t* data, const Sprite& s, uint8_t* out) {
    const uint8_t* p = data + s.offset;
    size_t left = static_cast<size_t>(s.w) * s.h;
    while (left > 0) {
        const uint8_t b = *p++;
        const size_t n = std::min<size_t>((b & 15) + 1, left);
        memset(out, (b >> 4) * 17, n);
        out += n;
        left -= n;
    }
}

void FillDsc(lv_image_dsc_t& dsc, const Sprite& s, const uint8_t* pixels) {
    dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
    dsc.header.cf = LV_COLOR_FORMAT_A8;
    dsc.header.w = s.w;
    dsc.header.h = s.h;
    dsc.header.stride = s.w;
    dsc.data_size = static_cast<uint32_t>(s.w) * s.h;
    dsc.data = pixels;
}

void Tint(lv_obj_t* image, lv_color_t color) {
    lv_obj_set_style_image_recolor(image, color, 0);
    lv_obj_set_style_image_recolor_opa(image, LV_OPA_COVER, 0);
}

lv_obj_t* Plain(lv_obj_t* parent, int w, int h) {
    lv_obj_t* o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_size(o, w, h);
    lv_obj_remove_flag(o, static_cast<lv_obj_flag_t>(LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE));
    return o;
}

int TextHeight(const char* text, const lv_font_t* font, int width) {
    lv_point_t size;
    lv_text_get_size(&size, text, font, 0, 0, width, LV_TEXT_FLAG_NONE);
    return size.y;
}

int TextWidth(const char* text, const lv_font_t* font, int max_width) {
    lv_point_t size;
    lv_text_get_size(&size, text, font, 0, 0, max_width, LV_TEXT_FLAG_NONE);
    return size.x;
}

}  // namespace

int EmotionIndex(const char* name) {
    for (int i = 0; i < kEmotionCount; ++i) {
        if (strcmp(name, kEmotions[i]) == 0) {
            return i;
        }
    }
    return -1;
}

Ui::Ui(lv_obj_t* parent, int width, int height, bool touch, const Strings& strings, Host* host)
    : w_(width), h_(height), shape_(ShapeOf(width, height)), touch_(touch), str_(strings), host_(host) {
    const lv_font_t* sources[kFontCount] = {
        &font_makersg_text_22,  &font_makersg_text_18,
        &font_makersg_bold_20,  &font_makersg_bold_16,
        &font_makersg_big_24,   &font_makersg_title_24,
        std::min(w_, h_) <= 240 ? &font_makersg_clock_52 : &font_makersg_clock_88,
        &font_makersg_clock_34, &font_makersg_code_38,
    };
    for (int i = 0; i < kFontCount; ++i) {
        fonts_[i] = *sources[i];
    }

    root_ = Plain(parent, w_, h_);
    lv_obj_set_style_bg_opa(root_, LV_OPA_COVER, 0);
    if (touch_) {
        lv_obj_add_flag(root_, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(
            root_,
            [](lv_event_t* e) {
                Ui* ui = From(e);
                const Screen s = ui->state_.screen;
                if (!ui->settings_ && s != Screen::kBoot && s != Screen::kWifi && s != Screen::kCode) {
                    // Chạm hai cái liền nhau thì chỉ tính một, nếu không máy vừa nghe đã tắt.
                    if (ui->talked_at_ != 0 && lv_tick_elaps(ui->talked_at_) < 700) {
                        return;
                    }
                    ui->talked_at_ = std::max<uint32_t>(lv_tick_get(), 1);
                    ui->host_->OnTalk();
                }
            },
            LV_EVENT_CLICKED, this);
    }
    back_ = Plain(root_, w_, h_);
    actor_ = Plain(root_, 10, 10);
    lv_obj_add_flag(actor_, LV_OBJ_FLAG_OVERFLOW_VISIBLE);
    front_ = Plain(root_, w_, h_);
    timer_ = lv_timer_create([](lv_timer_t* t) { static_cast<Ui*>(lv_timer_get_user_data(t))->Tick(); }, kTickMs, this);
    Render();
}

Ui::~Ui() {
    lv_timer_delete(timer_);
    lv_obj_delete(root_);
    for (Layer& l : layers_) {
        lv_free(l.pixels);
    }
}

void Ui::SetFallbackFont(const lv_font_t* fallback) {
    for (lv_font_t& f : fonts_) {
        f.fallback = fallback;
    }
    lv_obj_invalidate(root_);
}

void Ui::Update(const State& state) {
    if (state == state_) {
        return;
    }
    const Screen before = state_.screen;
    // Đang mở cài đặt thì giờ, pin, mạng đổi cũng không vẽ lại, tránh giật thanh trượt dưới ngón tay.
    const bool look = state.dark != state_.dark || state.character != state_.character;
    state_ = state;
    if (settings_) {
        if (state.screen == before && !look) {
            return;
        }
        settings_ = state.screen == before;
    }
    Render();
}

void Ui::Resize(int width, int height) {
    w_ = width;
    h_ = height;
    shape_ = ShapeOf(width, height);
    for (lv_obj_t* o : {root_, back_, front_}) {
        lv_obj_set_size(o, w_, h_);
    }
    Render();
}

void Ui::OpenSettings() {
    settings_ = true;
    update_page_ = false;
    Render();
}

void Ui::CloseSettings() {
    settings_ = false;
    Render();
}

void Ui::Render() {
    const bool d = state_.dark;
    const auto hex = [](uint32_t c) { return lv_color_hex(c); };
    if (state_.character == Character::kHexagon) {
        pal_ = d ? Palette{hex(0x101923), hex(0x1f2e3d), hex(0xedf0f3), hex(0x99a8b8), hex(0x90aac1), hex(0x0f192a), hex(0xf2b845), hex(0xe46258), hex(0x587089), hex(0x3b5872), hex(0xedf0f3)}
                 : Palette{hex(0xffffff), hex(0xeef2f6), hex(0x0f192a), hex(0x4a596d), hex(0x4c6e8a), hex(0xffffff), hex(0x955400), hex(0xb3261e), hex(0xa3afbb), hex(0xb7cadb), hex(0x0f192a)};
    } else {
        pal_ = d ? Palette{hex(0x000000), hex(0x1c1c1c), hex(0xf4f3f1), hex(0xa3a3a0), hex(0x46d08f), hex(0x000000), hex(0xffc04a), hex(0xff6b5e), hex(0x606060), hex(0x1b6b44), hex(0xefebe7)}
                 : Palette{hex(0xffffff), hex(0xf0f2f4), hex(0x0f192a), hex(0x4a596d), hex(0x1f7a4d), hex(0xffffff), hex(0x955400), hex(0xb3261e), hex(0xa3afbb), hex(0xa6dcc0), hex(0x0f192a)};
    }
    lv_obj_set_style_bg_color(root_, pal_.bg, 0);
    lv_obj_clean(back_);
    lv_obj_clean(front_);
    layer_count_ = 0;
    layer_eyes_ = layer_mouth_ = layer_spin_ = layer_pulse_ = -1;
    speaking_ = listening_eyes_ = bobbing_ = false;
    std::fill(std::begin(dots_), std::end(dots_), nullptr);
    std::fill(std::begin(bars_), std::end(bars_), nullptr);
    page_label_ = pager_ = wifi_label_ = hint_label_ = nullptr;
    volume_bar_ = brightness_bar_ = {};
    wifi_armed_at_ = 0;

    switch (settings_ ? Screen::kSettings : state_.screen) {
        case Screen::kBoot:
            RenderBoot();
            break;
        case Screen::kWifi:
            RenderWifi();
            break;
        case Screen::kCode:
            RenderCode();
            break;
        case Screen::kIdle:
            RenderIdle();
            break;
        case Screen::kConnecting:
            RenderConnecting();
            break;
        case Screen::kListening:
            RenderTalk(true);
            break;
        case Screen::kSpeaking:
            RenderTalk(false);
            break;
        case Screen::kNotice:
            RenderNotice();
            break;
        case Screen::kSettings:
            if (update_page_) {
                RenderUpdate();
            } else {
                RenderSettings();
            }
            break;
    }
    for (int i = layer_count_; i < kMaxLayers; ++i) {
        if (layers_[i].image != nullptr) {
            lv_obj_add_flag(layers_[i].image, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

// ---------- mảnh dùng chung ----------

lv_obj_t* Ui::Box(lv_obj_t* parent, int x, int y, int w, int h, lv_color_t color, int radius) {
    lv_obj_t* o = Plain(parent, w, h);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_style_bg_color(o, color, 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(o, radius, 0);
    return o;
}

lv_obj_t* Ui::Label(lv_obj_t* parent, const char* text, FontId id, lv_color_t color, int x, int y, int w, lv_text_align_t align) {
    lv_obj_t* l = lv_label_create(parent);
    lv_obj_remove_style_all(l);
    lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_style_text_font(l, font(id), 0);
    lv_obj_set_style_text_color(l, color, 0);
    lv_obj_set_style_text_align(l, align, 0);
    lv_obj_set_pos(l, x, y);
    lv_obj_set_width(l, w);
    lv_label_set_text(l, text);
    return l;
}

lv_obj_t* Ui::Middle(lv_obj_t* label, int y, int h) {
    lv_obj_update_layout(label);
    if (lv_obj_get_height(label) > h) {
        const int line = lv_font_get_line_height(lv_obj_get_style_text_font(label, LV_PART_MAIN));
        lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_DOTS);
        lv_obj_set_height(label, h / line * line);
        lv_obj_update_layout(label);
    }
    lv_obj_set_y(label, y + (h - lv_obj_get_height(label)) / 2);
    return label;
}

lv_obj_t* Ui::Icon(lv_obj_t* parent, const Sprite& s, lv_color_t color, int x, int y) {
    // Biểu tượng nhỏ và dùng đi dùng lại nên giữ luôn trong RAM sau lần đầu.
    static std::vector<std::pair<const Sprite*, lv_image_dsc_t*>> cache;
    lv_image_dsc_t* dsc = nullptr;
    for (const auto& [k, v] : cache) {
        if (k == &s) {
            dsc = v;
        }
    }
    if (dsc == nullptr) {
        dsc = static_cast<lv_image_dsc_t*>(lv_malloc_zeroed(sizeof(lv_image_dsc_t)));
        auto* px = static_cast<uint8_t*>(lv_malloc(static_cast<size_t>(s.w) * s.h));
        Decode(kIconData, s, px);
        FillDsc(*dsc, s, px);
        cache.emplace_back(&s, dsc);
    }
    lv_obj_t* img = lv_image_create(parent);
    lv_image_set_src(img, dsc);
    Tint(img, color);
    lv_obj_set_pos(img, x + s.x, y + s.y);
    return img;
}

lv_obj_t* Ui::Button(int x, int y, int w, int h, const char* text, int icon, bool primary, lv_event_cb_t cb, FontId id) {
    lv_obj_t* b = Box(front_, x, y, w, h, primary ? pal_.br : pal_.card, 8);
    lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, this);
    lv_obj_set_style_bg_opa(b, LV_OPA_70, LV_STATE_PRESSED);
    const lv_color_t fg = primary ? pal_.on : pal_.fg;
    const int tw = TextWidth(text, font(id), w);
    const int iw = icon >= 0 ? 24 + 6 : 0;
    const int x0 = (w - tw - iw) / 2;
    if (icon >= 0) {
        Icon(b, kIcons24[icon], fg, x0, (h - 24) / 2);
    }
    Label(b, text, id, fg, x0 + iw, (h - lv_font_get_line_height(font(id))) / 2, tw + 2);
    return b;
}

Ui::Bar Ui::Slider(int y, int h, int icon, const char* text, int value, lv_event_cb_t cb) {
    Bar bar;
    bar.x = 12;
    bar.w = w_ - 24;
    lv_obj_t* s = lv_slider_create(front_);
    lv_obj_remove_style_all(s);
    lv_obj_set_pos(s, bar.x, y);
    lv_obj_set_size(s, bar.w, h);
    for (const auto part : {LV_PART_MAIN, LV_PART_INDICATOR}) {
        lv_obj_set_style_bg_opa(s, LV_OPA_COVER, part);
        lv_obj_set_style_radius(s, 12, part);
    }
    lv_obj_set_style_bg_color(s, pal_.card, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s, pal_.fill, LV_PART_INDICATOR);
    lv_slider_set_range(s, 0, 100);
    lv_slider_set_value(s, value, LV_ANIM_OFF);
    lv_obj_add_event_cb(s, cb, LV_EVENT_VALUE_CHANGED, this);
    lv_obj_add_event_cb(s, cb, LV_EVENT_RELEASED, this);
    // Vạch sáng ở mép phần đã kéo, để thấy rõ mức kể cả khi hai màu nền gần nhau.
    bar.handle = Box(front_, 0, y + 9, 4, h - 18, pal_.fg, 2);
    const int ty = y + (h - lv_font_get_line_height(font(kBold20))) / 2;
    Icon(front_, kIcons24[icon], pal_.fg, bar.x + 14, y + (h - 24) / 2);
    Label(front_, text, kBold20, pal_.fg, bar.x + 48, ty, 150);
    bar.text_end = 48 + TextWidth(text, font(kBold20), 150);
    bar.value = Label(front_, "", kBold20, pal_.fg, bar.x + bar.w - 66, ty, 50, LV_TEXT_ALIGN_RIGHT);
    MoveBar(bar, value);
    return bar;
}

void Ui::MoveBar(const Bar& bar, int value) {
    lv_label_set_text_fmt(bar.value, "%d", value);
    const int x = std::clamp(bar.w * value / 100 - 8, 5, bar.w - 9);
    lv_obj_set_x(bar.handle, bar.x + x);
    // Vạch rơi đúng vào biểu tượng, nhãn hay con số thì ẩn đi cho dễ đọc; con số vẫn cho biết mức.
    const int number = bar.w - 18 - TextWidth(lv_label_get_text(bar.value), font(kBold20), 60);
    const bool covered = (x > 8 && x < bar.text_end + 3) || (x > number - 7 && x < bar.w - 14);
    lv_obj_set_flag(bar.handle, LV_OBJ_FLAG_HIDDEN, covered);
}

lv_obj_t* Ui::Tile(int x, int y, int w, int h, const Sprite& picture, const char* text, bool on, lv_event_cb_t cb) {
    lv_obj_t* b = Box(front_, x, y, w, h, on ? pal_.br : pal_.card, 12);
    lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, this);
    lv_obj_set_style_bg_opa(b, LV_OPA_70, LV_STATE_PRESSED);
    const lv_color_t fg = on ? pal_.on : pal_.fg;
    const int text_y = h - 28;
    // Căn theo phần mực thật của hình, vì hình đã cắt sát mép.
    Icon(b, picture, fg, (w - picture.w) / 2 - picture.x, (text_y + 4 - picture.h) / 2 - picture.y);
    return Label(b, text, kBold16, fg, 0, text_y, w, LV_TEXT_ALIGN_CENTER);
}

void Ui::TapWifi() {
    // Vào cài Wi-Fi là máy ngắt mạng, nên phải chạm hai lần.
    if (wifi_armed_at_ != 0) {
        CloseSettings();
        host_->OnWifiSetup();
        return;
    }
    wifi_armed_at_ = std::max<uint32_t>(lv_tick_get(), 1);
    lv_label_set_text(wifi_label_, str_.wifi_confirm);
    lv_obj_set_style_text_color(wifi_label_, pal_.sig, 0);
}

void Ui::TopBar(const char* left, bool gear) {
    if (left != nullptr && left[0] != '\0') {
        Label(front_, left, kBold16, pal_.mut, 12, 6, shape_ == Shape::kSlim && !gear ? w_ - 108 : w_ - 130);
    }
    int x = w_ - 12 - 26;
    const bool low = state_.battery >= 0 && (state_.battery_low || state_.battery <= 10) && !state_.charging;
    if (state_.battery >= 0) {
        const lv_color_t c = low ? pal_.bad : pal_.mut;
        lv_obj_t* o = Plain(front_, 21, 14);
        lv_obj_set_pos(o, x, 11);
        lv_obj_set_style_border_width(o, 2, 0);
        lv_obj_set_style_border_color(o, c, 0);
        lv_obj_set_style_radius(o, 4, 0);
        const int fill = std::clamp(state_.battery, 0, 100) * 15 / 100;
        if (fill > 0) {
            Box(front_, x + 3, 14, fill, 8, c, 1);
        }
        Box(front_, x + 22, 15, 3, 6, c, 1);
        if (state_.charging) {
            x -= 21;
            Icon(front_, kIcons20[kIconBolt], pal_.mut, x, 8);
        }
    } else {
        x += 26;
    }
    x -= 28;
    Icon(front_, kIcons20[state_.wifi ? kIconWifi : kIconNowifi], pal_.mut, x, 8);
    // Màn hẹp không đủ chỗ cho cả tia sét lẫn loa tắt.
    if (state_.muted && !(shape_ == Shape::kSlim && state_.charging)) {
        x -= 27;
        Icon(front_, kIcons20[kIconMute], pal_.mut, x, 8);
    }
    if (gear && touch_) {
        x -= 34;
        // Cả góc trên bên phải (cài đặt, Wi-Fi, pin) mở cài đặt, khỏi phải nhắm đúng biểu tượng nhỏ.
        lv_obj_t* hit = Plain(front_, w_ - x + 14, 52);
        lv_obj_set_pos(hit, x - 14, 0);
        lv_obj_add_flag(hit, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(hit, [](lv_event_t* e) { From(e)->OpenSettings(); }, LV_EVENT_CLICKED, this);
        Icon(hit, kIcons24[kIconSliders], pal_.fg, 14, 6);
        if (!state_.update.empty()) {
            Box(hit, 33, 4, 10, 10, pal_.sig, 5);  // có bản mới
        }
    }
}

void Ui::Chip(int icon, const char* text, lv_color_t color) {
    TopBar(nullptr, false);
    Icon(front_, kIcons20[icon], color, 12, 8);
    Label(front_, text, kBold16, color, 38, 6, shape_ == Shape::kSlim ? w_ - 108 : w_ - 150);
}

// ---------- nhân vật ----------

void Ui::ActorAt(const ActorSet& set, int x, int y) {
    set_ = &set;
    actor_y_ = y;
    lv_obj_set_pos(actor_, x, y);
    lv_obj_set_size(actor_, set.w, set.h);
}

void Ui::SetLayer(int index, const Sprite& s) {
    Layer& l = layers_[index];
    if (l.sprite == &s) {
        return;
    }
    l.sprite = &s;
    if (s.w == 0) {
        lv_obj_add_flag(l.image, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    const size_t need = static_cast<size_t>(s.w) * s.h;
    if (need > l.capacity) {
        lv_image_set_src(l.image, nullptr);
        lv_free(l.pixels);
        l.pixels = static_cast<uint8_t*>(lv_malloc(need));
        l.capacity = l.pixels != nullptr ? need : 0;
        if (l.pixels == nullptr) {
            l.sprite = nullptr;
            lv_obj_add_flag(l.image, LV_OBJ_FLAG_HIDDEN);
            return;
        }
    }
    Decode(set_->data, s, l.pixels);
    FillDsc(l.dsc, s, l.pixels);
    lv_image_cache_drop(&l.dsc);
    lv_image_set_src(l.image, &l.dsc);
    lv_obj_set_pos(l.image, s.x, s.y);
    lv_obj_remove_flag(l.image, LV_OBJ_FLAG_HIDDEN);
    lv_obj_invalidate(l.image);
}

int Ui::AddLayer(const ActorSet& set, const Sprite& s, lv_color_t color) {
    if (layer_count_ >= kMaxLayers) {
        return -1;
    }
    const int i = layer_count_++;
    Layer& l = layers_[i];
    if (l.image == nullptr) {
        l.image = lv_image_create(actor_);
    }
    set_ = &set;
    SetLayer(i, s);
    Tint(l.image, color);
    lv_obj_set_style_image_opa(l.image, LV_OPA_COVER, 0);
    if (s.w != 0 && l.sprite != nullptr) {
        lv_obj_remove_flag(l.image, LV_OBJ_FLAG_HIDDEN);
    }
    return i;
}

void Ui::Face(const ActorSet& set, int emotion, lv_color_t fg, lv_color_t red, lv_color_t blue, bool speaking) {
    const Sprite* f = set.faces[emotion];
    emotion_ = emotion;
    if (f[kFaceRed].w != 0) {
        AddLayer(set, f[kFaceRed], red);
    }
    if (f[kFaceBlue].w != 0) {
        AddLayer(set, f[kFaceBlue], blue);
    }
    layer_eyes_ = AddLayer(set, f[kFaceEyes], fg);
    if (f[kFaceMouth].w != 0) {
        layer_mouth_ = AddLayer(set, f[kFaceMouth], fg);
    }
    speaking_ = speaking;
}

void Ui::Hexagon(const ActorSet& set, int x, int y, int emotion, Ring ring) {
    ActorAt(set, x, y);
    AddLayer(set, set.parts[kHexFill], pal_.card);
    switch (ring) {
        case Ring::kIdle:
            AddLayer(set, set.parts[kHexOpen], pal_.br);
            break;
        case Ring::kConnecting:
            AddLayer(set, set.parts[kHexRing], pal_.track);
            layer_spin_ = AddLayer(set, set.parts[kHexSpin0 + tick_ % kSpinFrames], pal_.br);
            break;
        case Ring::kListening:
            layer_pulse_ = AddLayer(set, set.parts[kHexEcho], pal_.sig);
            AddLayer(set, set.parts[kHexRing], pal_.sig);
            break;
        case Ring::kSpeaking:
            AddLayer(set, set.parts[kHexRing], pal_.br);
            break;
        case Ring::kAlarm:
            AddLayer(set, set.parts[kHexRing], pal_.bad);
            break;
    }
    Face(set, emotion, pal_.fg, pal_.bad, pal_.br, ring == Ring::kSpeaking);
}

void Ui::Eyes(const ActorSet& set, int x, int y, int emotion, lv_color_t color, bool speaking, bool listening) {
    ActorAt(set, x, y);
    if (listening) {
        layer_eyes_ = AddLayer(set, set.parts[kEyesListen], color);
        listening_eyes_ = true;
        return;
    }
    Face(set, emotion, color, pal_.bad, kSteel, false);
    bobbing_ = speaking;
}

void Ui::Bars(int center_y) {
    bars_y_ = center_y;
    constexpr int kCount = std::size(decltype(bars_){});
    for (int i = 0; i < kCount; ++i) {
        bars_[i] = Box(front_, (w_ - kCount * 16 + 8) / 2 + i * 16, center_y - 6, 8, 12, pal_.sig, 4);
    }
}

void Ui::Dots(int x, int y) {
    for (int i = 0; i < 3; ++i) {
        dots_[i] = Box(front_, x + i * 20, y, 12, 12, pal_.mut, 6);
    }
}

std::string Ui::CallText() const {
    return state_.wake_word.empty() ? str_.press_boot : std::string(str_.call) + " “" + state_.wake_word + "”";
}

void Ui::Tick() {
    ++tick_;
    const uint32_t untouched = lv_display_get_inactive_time(lv_obj_get_display(root_));
    if (touch_ && untouched < 2 * kTickMs) {
        host_->OnActive();
    }
    if (settings_) {
        if (wifi_armed_at_ != 0 && lv_tick_elaps(wifi_armed_at_) > 4000) {
            wifi_armed_at_ = 0;
            lv_label_set_text(wifi_label_, wifi_text_);
            lv_obj_set_style_text_color(wifi_label_, pal_.fg, 0);
        }
        if (untouched > 30000) {
            CloseSettings();  // bỏ quên thì tự về màn chờ
        }
        return;
    }
    if (hint_label_ != nullptr && tick_ % 55 == 0) {
        lv_label_set_text(hint_label_, hints_[tick_ / 55 % 2].c_str());
    }
    const uint32_t phase = tick_ % 41;
    if (listening_eyes_ && phase < 2) {
        SetLayer(layer_eyes_, set_->parts[phase == 0 ? kEyesListenBlink : kEyesListen]);
    }
    const Sprite* f = set_ != nullptr && layer_eyes_ >= 0 && !listening_eyes_ ? set_->faces[emotion_] : nullptr;
    if (f != nullptr) {
        if (phase == 0 && CanBlink(emotion_)) {
            SetLayer(layer_eyes_, f[kFaceBlink]);
        } else if (phase == 1) {
            SetLayer(layer_eyes_, f[kFaceEyes]);
        }
        if (speaking_ && layer_mouth_ >= 0 && tick_ % 2 == 0) {
            SetLayer(layer_mouth_, f[tick_ % 4 == 0 ? kFaceTalk : kFaceMouth]);
        }
    }
    if (bobbing_ && tick_ % 2 == 0) {
        lv_obj_set_y(actor_, actor_y_ - (tick_ % 4 == 0 ? 3 : 0));
    }
    for (uint32_t i = 0; i < std::size(bars_); ++i) {
        if (bars_[i] != nullptr) {
            // Dãy số cố định nhìn như sóng âm. Không đo âm lượng mic.
            static constexpr uint8_t kWave[] = {10, 26, 14, 40, 22, 34, 12, 30, 18, 44, 24, 16};
            const int h = kWave[(i * 5 + tick_ * 7) % std::size(kWave)];
            lv_obj_set_size(bars_[i], 8, h);
            lv_obj_set_y(bars_[i], bars_y_ - h / 2);
        }
    }
    if (layer_spin_ >= 0) {
        SetLayer(layer_spin_, set_->parts[kHexSpin0 + tick_ % kSpinFrames]);
    }
    if (layer_pulse_ >= 0) {
        const uint32_t t = tick_ % 12;
        const lv_opa_t opa = static_cast<lv_opa_t>(40 + (t < 6 ? t : 12 - t) * 28);
        lv_obj_set_style_image_opa(layers_[layer_pulse_].image, opa, 0);
    }
    for (uint32_t i = 0; i < 3; ++i) {
        if (dots_[i] != nullptr) {
            lv_obj_set_style_bg_opa(dots_[i], tick_ / 3 % 3 == i ? LV_OPA_COVER : LV_OPA_40, 0);
        }
    }
    if (page_label_ != nullptr && page_ + 1 < pages_.size()) {
        // Khoảng 13 ký tự mỗi giây, gần bằng tốc độ đọc của máy. Đếm ký tự, không đếm byte UTF-8.
        const std::string& p = pages_[page_];
        const auto chars = static_cast<uint32_t>(std::count_if(p.begin(), p.end(), [](char c) { return (c & 0xc0) != 0x80; }));
        if (lv_tick_elaps(page_started_) > 400 + chars * 75) {
            ++page_;
            ShowPage();
        }
    }
}

// ---------- câu dài ----------

void Ui::Paginate(const std::string& text, const lv_font_t* f, int width, int max_height) {
    pages_.clear();
    page_ = 0;
    page_started_ = lv_tick_get();
    std::string cur;
    size_t i = 0;
    while (i < text.size()) {
        const size_t j = std::min(text.find(' ', i), text.size());
        const std::string word = text.substr(i, j - i);
        const std::string next = cur.empty() ? word : cur + " " + word;
        if (!cur.empty() && TextHeight(next.c_str(), f, width) > max_height) {
            // Ưu tiên ngắt sau dấu câu nếu dấu câu nằm ở nửa sau của đoạn.
            const size_t stop = cur.find_last_of(".,!?;:");
            if (stop != std::string::npos && stop + 2 < cur.size() && stop > cur.size() / 2 && cur[stop + 1] == ' ') {
                pages_.push_back(cur.substr(0, stop + 1));
                cur = cur.substr(stop + 2) + " " + word;
            } else {
                pages_.push_back(cur);
                cur = word;
            }
        } else {
            cur = next;
        }
        i = j + 1;
    }
    if (!cur.empty()) {
        pages_.push_back(cur);
    }
}

void Ui::ShowPage() {
    page_started_ = lv_tick_get();
    if (page_label_ != nullptr && page_ < pages_.size()) {
        lv_label_set_text(page_label_, pages_[page_].c_str());
    }
    if (pager_ != nullptr) {
        const uint32_t n = lv_obj_get_child_count(pager_);
        int x = 0;
        for (uint32_t i = 0; i < n; ++i) {
            lv_obj_t* o = lv_obj_get_child(pager_, static_cast<int32_t>(i));
            const bool on = i == std::min<uint32_t>(page_, n - 1);
            lv_obj_set_x(o, x);
            lv_obj_set_width(o, on ? 18 : 6);
            lv_obj_set_style_bg_color(o, on ? pal_.br : pal_.track, 0);
            x += on ? 24 : 12;
        }
    }
}

void Ui::Pager(int x, int y) {
    if (pages_.size() < 2) {
        return;
    }
    const int n = std::min<int>(static_cast<int>(pages_.size()), 12);
    pager_ = Plain(front_, n * 12 + 12, 6);
    lv_obj_set_pos(pager_, x, y);
    for (int i = 0; i < n; ++i) {
        Box(pager_, 0, 0, 6, 6, pal_.track, 3);
    }
}

// ---------- từng màn ----------

void Ui::RenderBoot() {
    const int y = shape_ == Shape::kLand ? 26 : shape_ == Shape::kPort ? 116 : 64;
    Icon(back_, kLogo, state_.dark ? lv_color_white() : kLogoSteel, (w_ - 78) / 2, y);
    Label(front_, "Box AI", kTitle, pal_.fg, 0, y + 106, w_, LV_TEXT_ALIGN_CENTER);
    Label(front_, state_.body.c_str(), kBold16, pal_.mut, 0, y + 136, w_, LV_TEXT_ALIGN_CENTER);
    Label(front_, state_.title.c_str(), kHelp, pal_.mut, 8, y + 162, w_ - 16, LV_TEXT_ALIGN_CENTER);
}

void Ui::QrCode(const std::string& text, int x, int y, int side) {
    constexpr int kVersion = 7;  // tối đa 45 ô, dư cho tên Wi-Fi 32 ký tự
    constexpr int kBytes = ((kVersion * 4 + 17) * (kVersion * 4 + 17) + 7) / 8 + 1;
    uint8_t temp[kBytes], code[kBytes];
    if (!qrcodegen_encodeText(text.c_str(), temp, code, 1 /* mức sửa lỗi M */, 1, kVersion, -1 /* tự chọn mặt nạ */, true)) {
        return;
    }
    const int n = qrcodegen_getSize(code);
    const int cell = side / (n + 6);  // chừa viền trắng ít nhất 3 ô mỗi bên
    const int px = n * cell;
    auto* mask = static_cast<uint8_t*>(lv_malloc_zeroed(static_cast<size_t>(px) * px));
    auto* dsc = static_cast<lv_image_dsc_t*>(lv_malloc_zeroed(sizeof(lv_image_dsc_t)));
    for (int row = 0; row < px; ++row) {
        for (int col = 0; col < px; ++col) {
            mask[row * px + col] = qrcodegen_getModule(code, col / cell, row / cell) ? 255 : 0;
        }
    }
    FillDsc(*dsc, Sprite{static_cast<uint16_t>(px), static_cast<uint16_t>(px), 0, 0, 0}, mask);
    lv_obj_t* img = lv_image_create(front_);
    lv_image_set_src(img, dsc);
    Tint(img, kInk);
    lv_obj_set_pos(img, x + (side - px) / 2, y + (side - px) / 2);
    lv_obj_add_event_cb(
        img,
        [](lv_event_t* e) {
            auto* d = static_cast<lv_image_dsc_t*>(lv_event_get_user_data(e));
            lv_free(const_cast<uint8_t*>(d->data));
            lv_free(d);
        },
        LV_EVENT_DELETE, dsc);
}

void Ui::RenderWifi() {
    TopBar(str_.first_setup, false);
    struct Place {
        int side, x, y, tx, tw, ty;
    };
    static constexpr Place kPlaces[] = {{152, 12, 52, 176, 140, 46}, {132, 54, 36, 12, 216, 198}, {196, 62, 58, 24, 272, 292}, {196, 20, 60, 240, 228, 66}};
    const auto [side, x, y, tx, tw, top] = kPlaces[static_cast<int>(shape_)];
    const bool beside = shape_ == Shape::kLand || shape_ == Shape::kWide;
    Box(back_, x, y, side, side, lv_color_white(), 8);
    // Wi-Fi của máy không đặt mật khẩu. Ký tự đặc biệt trong tên phải thêm dấu \ theo chuẩn mã QR Wi-Fi.
    std::string data = "WIFI:T:nopass;S:";
    for (const char c : state_.ssid) {
        if (strchr("\\;,:\"", c) != nullptr) {
            data += '\\';
        }
        data += c;
    }
    data += ";;";
    QrCode(data, x, y, side);
    Label(front_, state_.ssid.c_str(), kBold16, pal_.mut, beside ? x - 8 : 0, y + side + 5, beside ? side + 16 : w_, LV_TEXT_ALIGN_CENTER);
    int ty = top;
    const auto add = [&, tx = tx, tw = tw](const char* text, FontId id, lv_color_t color, int gap) {
        lv_obj_t* l = Label(front_, text, id, color, tx, ty, tw);
        lv_obj_update_layout(l);
        ty += lv_obj_get_height(l) + gap;
    };
    const bool slim = shape_ == Shape::kSlim;
    add(str_.wifi_title, kTitle, pal_.fg, slim ? 0 : 6);
    add(str_.wifi_step1, kHelp, pal_.fg, slim ? 0 : 6);
    add(str_.wifi_step2, kHelp, pal_.fg, slim ? 4 : 10);
    std::string url = state_.url;
    if (url.rfind("http://", 0) == 0) {
        url.erase(0, 7);
    }
    if (slim) {
        add((std::string(str_.wifi_help) + " " + url).c_str(), kBold16, pal_.mut, 0);
        return;
    }
    add(str_.wifi_help, kHelp, pal_.mut, 0);
    add(url.c_str(), kBold16, pal_.fg, 0);
}

void Ui::RenderCode() {
    // Mã QR mở trang đăng ký, khỏi gõ địa chỉ. Số chia nhóm ba để dễ đọc và gõ lại.
    TopBar(str_.first_setup, false);
    const char* site = "xiaozhi.me";
    std::string code = state_.code;
    if (code.size() == 6) {
        code.insert(3, " ");
    }
    const std::string link = std::string("https://") + site;
    if (shape_ == Shape::kSlim) {
        // Thanh trên đã ghi "Cài đặt lần đầu" nên bỏ tiêu đề cho đủ chỗ.
        Box(back_, 54, 36, 132, 132, lv_color_white(), 8);
        QrCode(link, 54, 36, 132);
        Label(front_, site, kBold16, pal_.mut, 0, 171, w_, LV_TEXT_ALIGN_CENTER);
        Label(front_, code.c_str(), kCode, pal_.sig, 0, 198, w_, LV_TEXT_ALIGN_CENTER);
        Label(front_, str_.code_hint, kHelp, pal_.fg, 12, 250, w_ - 24, LV_TEXT_ALIGN_CENTER);
        return;
    }
    if (shape_ == Shape::kWide) {
        Box(back_, 24, 66, 176, 176, lv_color_white(), 8);
        QrCode(link, 24, 66, 176);
        Label(front_, site, kBold16, pal_.mut, 24, 250, 176, LV_TEXT_ALIGN_CENTER);
        Label(front_, str_.code_title, kTitle, pal_.fg, 226, 78, 240);
        Label(front_, code.c_str(), kCode, pal_.sig, 226, 120, 240);
        Label(front_, str_.code_hint, kHelp, pal_.fg, 226, 176, 236);
        return;
    }
    if (shape_ == Shape::kLand) {
        Box(back_, 12, 54, 132, 132, lv_color_white(), 8);
        QrCode(link, 12, 54, 132);
        Label(front_, site, kBold16, pal_.mut, 12, 194, 132, LV_TEXT_ALIGN_CENTER);
        Label(front_, str_.code_title, kTitle, pal_.fg, 156, 48, 162);
        Label(front_, code.c_str(), kCode, pal_.sig, 156, 86, 164);
        Label(front_, str_.code_hint, kHelp, pal_.fg, 156, 138, 160);
        return;
    }
    Label(front_, str_.code_title, kTitle, pal_.fg, 0, 48, w_, LV_TEXT_ALIGN_CENTER);
    Box(back_, 72, 90, 176, 176, lv_color_white(), 8);
    QrCode(link, 72, 90, 176);
    Label(front_, site, kBold16, pal_.mut, 0, 274, w_, LV_TEXT_ALIGN_CENTER);
    Label(front_, code.c_str(), kCode, pal_.sig, 0, 316, w_, LV_TEXT_ALIGN_CENTER);
    Label(front_, str_.code_hint, kHelp, pal_.fg, 24, 372, w_ - 48, LV_TEXT_ALIGN_CENTER);
}

void Ui::RenderIdle() {
    TopBar(state_.date.c_str(), true);
    const bool hexagon = state_.character == Character::kHexagon;
    const char* clock = state_.clock.c_str();
    std::string hint = touch_ ? (hexagon ? str_.tap_me : str_.tap_to_talk) : CallText();
    const auto alternate = [&](lv_obj_t* label) {
        if (touch_ && !state_.wake_word.empty()) {
            hints_[0] = hint;
            hints_[1] = CallText();
            hint_label_ = label;
        }
    };
    const auto tight = [](lv_obj_t* l) { lv_obj_set_style_text_letter_space(l, -1, 0); };
#if MAKERSG_UI_LAND
    if (shape_ == Shape::kSlim) {
        if (hexagon) {
            Hexagon(land::kHexBig, 27, 36, 0, Ring::kIdle);
        } else {
            Eyes(land::kEyesMid, 20, 84, 0, pal_.eye);
        }
        tight(Label(front_, clock, kClock, pal_.fg, 0, 224, w_, LV_TEXT_ALIGN_CENTER));
        alternate(Label(front_, hint.c_str(), kHelp, pal_.mut, 8, 284, w_ - 16, LV_TEXT_ALIGN_CENTER));
        return;
    }
    if (shape_ == Shape::kLand) {
        if (hexagon) {
            Hexagon(land::kHexBig, 4, 44, 0, Ring::kIdle);
            tight(Label(front_, clock, kClock, pal_.fg, 186, 88, 134));
            alternate(Label(front_, hint.c_str(), kHelp, pal_.mut, 188, 146, 128));
        } else {
            Eyes(land::kEyesBig, 20, 36, 0, pal_.eye);
            tight(Label(front_, clock, kClockSmall, pal_.fg, 14, 193, 120));
            alternate(Label(front_, hint.c_str(), kHelp, pal_.mut, 130, 201, w_ - 144, LV_TEXT_ALIGN_RIGHT));
        }
        return;
    }
#endif
#if MAKERSG_UI_PORT
    if (!touch_ && !state_.wake_word.empty()) {
        hint = hint + " " + str_.or_boot;
    }
    if (shape_ == Shape::kWide) {
        if (hexagon) {
            Hexagon(port::kHexBig, 8, 48, 0, Ring::kIdle);
            tight(Label(front_, clock, kClock, pal_.fg, 260, 96, 216, LV_TEXT_ALIGN_CENTER));
            alternate(Label(front_, hint.c_str(), kHelp, pal_.mut, 262, 196, 210, LV_TEXT_ALIGN_CENTER));
        } else {
            Eyes(port::kEyesBig, 90, 44, 0, pal_.eye);
            tight(Label(front_, clock, kClock, pal_.fg, 20, 216, 220));
            alternate(Label(front_, hint.c_str(), kHelp, pal_.mut, 250, 254, w_ - 270, LV_TEXT_ALIGN_RIGHT));
        }
        return;
    }
    if (hexagon) {
        Hexagon(port::kHexBig, 35, 50, 0, Ring::kIdle);
    } else {
        Eyes(port::kEyesBig, 10, 98, 0, pal_.eye);
    }
    tight(Label(front_, clock, kClock, pal_.fg, 0, 318, w_, LV_TEXT_ALIGN_CENTER));
    alternate(Label(front_, hint.c_str(), kHelp, pal_.mut, 8, 418, w_ - 16, LV_TEXT_ALIGN_CENTER));
#endif
}

void Ui::RenderConnecting() {
    Chip(kIconDots, str_.connecting, pal_.mut);
    const bool hexagon = state_.character == Character::kHexagon;
#if MAKERSG_UI_LAND
    if (shape_ == Shape::kSlim) {
        if (hexagon) {
            Hexagon(land::kHexMid, 46, 52, 0, Ring::kConnecting);
            Label(front_, str_.wait, kBody, pal_.mut, 0, 222, w_, LV_TEXT_ALIGN_CENTER);
        } else {
            Eyes(land::kEyesMid, 20, 78, 0, pal_.mut);
            Dots(94, 224);
        }
        return;
    }
    if (shape_ == Shape::kLand) {
        if (hexagon) {
            Hexagon(land::kHexMid, 4, 58, 0, Ring::kConnecting);
            Middle(Label(front_, str_.wait, kBody, pal_.mut, 164, 0, 148), 44, 184);
        } else {
            Eyes(land::kEyesMid, 60, 48, 0, pal_.mut);
            Dots(134, 186);
        }
        return;
    }
#endif
#if MAKERSG_UI_PORT
    if (shape_ == Shape::kWide) {
        if (hexagon) {
            Hexagon(port::kHexMid, 16, 76, 0, Ring::kConnecting);
            Middle(Label(front_, str_.wait, kBody, pal_.mut, 226, 0, w_ - 242), 44, h_ - 56);
        } else {
            Eyes(port::kEyesMid, 120, 66, 0, pal_.mut);
            Dots(214, 240);
        }
        return;
    }
    if (hexagon) {
        Hexagon(port::kHexMid, 65, 46, 0, Ring::kConnecting);
        Label(front_, str_.wait, kBody, pal_.mut, 0, 268, w_, LV_TEXT_ALIGN_CENTER);
    } else {
        Eyes(port::kEyesMid, 40, 58, 0, pal_.mut);
        Dots(134, 236);
    }
#endif
}

void Ui::RenderTalk(bool listening) {
    const bool hexagon = state_.character == Character::kHexagon;
    if (listening) {
        Chip(kIconMic, str_.listening, pal_.sig);
    } else {
        Chip(kIconTalk, str_.speaking, pal_.br);
    }
    const int emotion = listening ? 0 : state_.emotion;
    const Ring ring = listening ? Ring::kListening : Ring::kSpeaking;
    const lv_color_t tone = listening ? pal_.sig : pal_.br;
    const std::string& me = state_.me;
    const std::string& ai = state_.ai;
    const bool quiet = listening && me.empty();

#if MAKERSG_UI_LAND
    if (shape_ == Shape::kSlim) {
        const char* text = quiet ? str_.here : listening ? me.c_str() : ai.c_str();
        const FontId id = !hexagon ? kBig24 : listening && !quiet ? kBold20 : kBody;
        const lv_color_t color = quiet ? pal_.mut : listening ? pal_.sig : pal_.fg;
        const int line = lv_font_get_line_height(font(id));
        if (quiet || TextHeight(text, font(id), w_ - 24) <= 3 * line) {
            if (hexagon) {
                Hexagon(land::kHexMid, 46, 38, emotion, ring);
            } else {
                Eyes(land::kEyesMid, 20, quiet ? 66 : 50, emotion, tone, !listening, listening);
            }
            if (quiet && !hexagon) {
                Bars(226);
            } else {
                Middle(Label(front_, text, id, color, 12, 0, w_ - 24, LV_TEXT_ALIGN_CENTER), 194, 114);
            }
            return;
        }
        if (hexagon) {
            Hexagon(land::kHexSmall, 81, 32, emotion, ring);
        } else {
            Eyes(land::kEyesSmall, 75, 38, emotion, tone, !listening, listening);
        }
        const int top = hexagon ? 114 : 98;
        Paginate(text, font(id), w_ - 24, (h_ - 20 - top) / line * line);
        page_label_ = Label(front_, "", id, color, 12, top, w_ - 24);
        Pager(12, h_ - 13);
        ShowPage();
        return;
    }
    if (shape_ == Shape::kLand && hexagon) {
        const char* text = quiet ? str_.here : listening ? me.c_str() : ai.c_str();
        const FontId id = listening && !quiet ? kBold20 : kBody;
        const lv_color_t color = quiet ? pal_.mut : listening ? pal_.sig : pal_.fg;
        if (!listening && TextHeight(text, font(id), 154) > 6 * 30) {
            // Câu dài: nhân vật thu nhỏ, chữ chiếm hết bề ngang và tự lật đoạn.
            Paginate(ai, font(kBody), w_ - 24, 4 * 30);
            Hexagon(land::kHexSmall, 121, 24, emotion, ring);
            page_label_ = Label(front_, "", kBody, pal_.fg, 12, 102, w_ - 24);
            Pager(12, h_ - 13);
            ShowPage();
            return;
        }
        Hexagon(land::kHexMid, 4, 58, emotion, ring);
        Middle(Label(front_, text, id, color, 160, 0, 154), 44, 184);
        return;
    }
    if (shape_ == Shape::kLand) {
        const std::string& text = listening ? me : ai;
        if (quiet || TextHeight(text.c_str(), font(kBig24), w_ - 24) <= 2 * 32) {
            Eyes(land::kEyesMid, 60, 42, emotion, tone, !listening, listening);
            if (quiet) {
                Bars(192);
            } else {
                Middle(Label(front_, text.c_str(), kBig24, listening ? pal_.sig : pal_.fg, 12, 0, w_ - 24, LV_TEXT_ALIGN_CENTER), 158, 76);
            }
            return;
        }
        Eyes(land::kEyesSmall, 115, 36, emotion, tone, !listening, listening);
        Paginate(text, font(kBig24), w_ - 24, 4 * 32);
        page_label_ = Label(front_, "", kBig24, listening ? pal_.sig : pal_.fg, 12, 92, w_ - 24);
        Pager(12, h_ - 13);
        ShowPage();
        return;
    }
#endif
#if MAKERSG_UI_PORT
    // Màn dọc: nhân vật ở trên, chữ ở dưới. Màn ngang: nhân vật bên trái, chữ thành cột bên phải.
    const bool wide = shape_ == Shape::kWide;
    const int left = !wide ? 16 : hexagon ? 220 : 252;
    const int width = w_ - 16 - left;
    int y = wide ? 48 : hexagon ? 252 : 214;
    if (hexagon) {
        Hexagon(port::kHexMid, wide ? 16 : 65, wide ? 76 : 46, emotion, ring);
    } else {
        const bool center = wide && quiet;
        Eyes(port::kEyesMid, center ? 120 : wide ? 2 : 40, center ? 66 : wide ? 100 : 58, emotion, tone, !listening, listening);
        if (listening && (quiet || !wide)) {
            Bars(center ? 246 : quiet ? 270 : 410);
        }
    }
    if (quiet) {
        if (hexagon && wide) {
            Middle(Label(front_, str_.here, kBody, pal_.mut, left, 0, width), 44, h_ - 56);
        } else if (hexagon) {
            Label(front_, str_.here, kBody, pal_.mut, 0, 268, w_, LV_TEXT_ALIGN_CENTER);
        }
        return;
    }
    if (wide && listening) {
        Middle(Label(front_, me.c_str(), hexagon ? kBody : kBig24, pal_.sig, left, 0, width), 44, h_ - 56);
        return;
    }
    if (!me.empty() && hexagon) {
        const int most = std::min(width - 30, 258);
        const int mw = std::min(TextWidth(me.c_str(), font(kBold20), most) + 2, most);
        const int mh = std::min(TextHeight(me.c_str(), font(kBold20), mw), 54);
        Box(front_, w_ - 16 - mw - 28, y, mw + 28, mh + 20, pal_.card, 10);
        Middle(Label(front_, me.c_str(), kBold20, pal_.sig, w_ - 16 - mw - 14, 0, mw), y + 10, mh);
        y += mh + 20 + 14;
    } else if (!me.empty()) {
        const int mh = std::min(TextHeight(me.c_str(), font(kBold20), width), 54);
        Middle(Label(front_, me.c_str(), kBold20, pal_.sig, left, 0, width), y, mh);
        y += mh + 12;
    }
    if (!listening && !ai.empty()) {
        const FontId id = hexagon ? kBody : kBig24;
        const int line = lv_font_get_line_height(font(id));
        Paginate(ai, font(id), width, (h_ - 22 - y) / line * line);
        page_label_ = Label(front_, "", id, pal_.fg, left, y, width);
        Pager(left, h_ - 14);
        ShowPage();
    }
#endif
}

void Ui::RenderNotice() {
    TopBar(state_.date.c_str(), false);
    const bool hexagon = state_.character == Character::kHexagon;
    const int emotion = state_.emotion;
    const Ring ring = state_.alarm ? Ring::kAlarm : Ring::kSpeaking;
    const lv_color_t tone = state_.alarm ? pal_.bad : pal_.eye;
    const lv_color_t tc = state_.alarm ? pal_.bad : pal_.fg;
    const char* title = state_.title.c_str();
    const std::string& body = state_.body;

#if MAKERSG_UI_LAND
    if (shape_ == Shape::kSlim) {
        const int tw = w_ - 24;
        const int th = TextHeight(title, font(kBold20), tw);
        const int bh = body.empty() ? 0 : TextHeight(body.c_str(), font(kHelp), tw);
        const bool brief = th + bh <= 116;
        if (hexagon) {
            Hexagon(brief ? land::kHexMid : land::kHexSmall, brief ? 46 : 81, brief ? 38 : 32, emotion, ring);
            speaking_ = false;
        } else {
            Eyes(brief ? land::kEyesMid : land::kEyesSmall, brief ? 20 : 75, brief ? 60 : 40, emotion, tone);
        }
        const int y = brief ? 194 + (116 - th - bh) / 2 : 112;
        Label(front_, title, kBold20, tc, 12, y, tw, LV_TEXT_ALIGN_CENTER);
        Paginate(body, font(kHelp), tw, brief ? bh : (h_ - 20 - y - th) / 25 * 25);
        page_label_ = Label(front_, "", kHelp, brief ? pal_.mut : pal_.fg, 12, y + th, tw, brief ? LV_TEXT_ALIGN_CENTER : LV_TEXT_ALIGN_LEFT);
        Pager(12, h_ - 14);
        ShowPage();
        return;
    }
    if (shape_ == Shape::kLand) {
        const int tw = hexagon ? 152 : w_ - 24;
        const int th = TextHeight(title, font(kBold20), tw);
        const int bh = body.empty() ? 0 : TextHeight(body.c_str(), font(kHelp), tw);
        if (th + bh > (hexagon ? 180 : 78)) {
            if (hexagon) {
                Hexagon(land::kHexSmall, 121, 24, emotion, ring);
                speaking_ = false;
            } else {
                Eyes(land::kEyesSmall, 115, 38, emotion, tone);
            }
            Label(front_, title, kBold20, tc, 12, 98, w_ - 24);
            Paginate(body, font(kHelp), w_ - 24, 4 * 25);
            page_label_ = Label(front_, "", kHelp, pal_.fg, 12, 126, w_ - 24);
            Pager(12, h_ - 14);
            ShowPage();
            return;
        }
        if (hexagon) {
            Hexagon(land::kHexMid, 4, 58, emotion, ring);
            speaking_ = false;
            const int y = 44 + (184 - th - bh) / 2;
            Label(front_, title, kBold20, tc, 162, y, tw);
            Label(front_, body.c_str(), kHelp, pal_.mut, 162, y + th, tw);
        } else {
            Eyes(land::kEyesMid, 60, 42, emotion, tone);
            const int y = 154 + (80 - th - bh) / 2;
            Label(front_, title, kBold20, tc, 12, y, tw, LV_TEXT_ALIGN_CENTER);
            Label(front_, body.c_str(), kHelp, pal_.mut, 12, y + th, tw, LV_TEXT_ALIGN_CENTER);
        }
        return;
    }
#endif
#if MAKERSG_UI_PORT
    if (shape_ == Shape::kWide) {
        const int x = hexagon ? 220 : 252, tw = w_ - 16 - x;
        const int th = TextHeight(title, font(kTitle), tw);
        const int bh = body.empty() ? 0 : TextHeight(body.c_str(), font(kHelp), tw);
        const int room = h_ - 64;
        if (hexagon) {
            Hexagon(port::kHexMid, 16, 76, emotion, ring);
            speaking_ = false;
        } else {
            Eyes(port::kEyesMid, 2, 100, emotion, tone);
        }
        const int y = 44 + std::max(room - th - bh, 0) / 2;
        Label(front_, title, kTitle, tc, x, y, tw);
        Paginate(body, font(kHelp), tw, (room - th) / 25 * 25);
        page_label_ = Label(front_, "", kHelp, pal_.mut, x, y + th, tw);
        Pager(x, h_ - 14);
        ShowPage();
        return;
    }
    if (hexagon) {
        Hexagon(port::kHexBig, 35, 50, emotion, ring);
        speaking_ = false;
    } else {
        Eyes(port::kEyesBig, 10, 98, emotion, tone);
    }
    Label(front_, title, kTitle, tc, 12, 316, w_ - 24, LV_TEXT_ALIGN_CENTER);
    Paginate(body, font(kHelp), w_ - 32, 4 * 25);
    page_label_ = Label(front_, "", kHelp, pal_.mut, 16, 352, w_ - 32, LV_TEXT_ALIGN_CENTER);
    Pager(16, h_ - 14);
    ShowPage();
#endif
}

void Ui::BackButton(lv_event_cb_t cb) {
    lv_obj_t* back = Plain(front_, 64, 44);
    lv_obj_add_flag(back, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(back, cb, LV_EVENT_CLICKED, this);
    Icon(back, kIcons24[kIconBack], pal_.fg, 10, 9);
}

void Ui::RenderUpdate() {
    const auto later = [](lv_event_t* e) { From(e)->OpenSettings(); };
    BackButton(later);
    Label(front_, str_.update_title, kTitle, pal_.fg, 44, 5, w_ - 56);
    Label(front_, ("MakerSG " + state_.update).c_str(), kBold20, pal_.br, 16, 48, w_ - 32);
    const int h = shape_ == Shape::kPort || shape_ == Shape::kWide ? 60 : 46;
    const int y = h_ - 12 - h;
    const std::string body = state_.update_notes.empty() ? str_.update_body : std::string(str_.update_body) + "\n" + state_.update_notes;
    lv_obj_t* l = Label(front_, body.c_str(), kHelp, pal_.fg, 16, 80, w_ - 32);
    const int room = (y - 8 - 80) / 25 * 25;
    if (TextHeight(body.c_str(), font(kHelp), w_ - 32) > room) {
        lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_DOTS);
        lv_obj_set_height(l, room);
    }
    const int w = (w_ - 24 - 10) / 2;
    Button(12, y, w, h, str_.update_later, -1, false, later);
    Button(12 + w + 10, y, w, h, str_.update, -1, true, [](lv_event_t* e) {
        Ui* ui = From(e);
        ui->CloseSettings();
        ui->host_->OnUpdate();
    });
}

void Ui::RenderSettings() {
    BackButton([](lv_event_t* e) { From(e)->CloseSettings(); });
    Label(front_, str_.settings, kTitle, pal_.fg, 44, 5, 130);
    const bool land = shape_ == Shape::kLand, slim = shape_ == Shape::kSlim, wide = shape_ == Shape::kWide;
    if (!state_.update.empty()) {
        const int w = land ? 76 : slim ? 82 : 104;
        const int x = land ? 142 : w_ - 12 - w;
        Button(x, 2, w, slim ? 34 : 38, str_.update, -1, true,
               [](lv_event_t* e) {
                   From(e)->update_page_ = true;
                   From(e)->Render();
               },
               kBold16);
    } else if (!state_.network.empty() && !slim) {
        const int x = land ? 138 : 168;
        lv_obj_t* l = Label(front_, state_.network.c_str(), kBold16, pal_.mut, x, 10, (land ? 216 : w_ - 12) - x, LV_TEXT_ALIGN_RIGHT);
        lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_DOTS);
        lv_obj_set_height(l, lv_font_get_line_height(font(kBold16)));
    }

    const int h = land ? 46 : slim ? 44 : wide ? 56 : 60;
    const int y = land ? 48 : slim ? 44 : wide ? 48 : 54;
    volume_bar_ = Slider(y, h, host_->GetVolume() == 0 ? kIconMute : kIconVolume, str_.volume, host_->GetVolume(), [](lv_event_t* e) {
        Ui* ui = From(e);
        const int v = lv_slider_get_value(static_cast<lv_obj_t*>(lv_event_get_target(e)));
        ui->MoveBar(ui->volume_bar_, v);
        if (lv_event_get_code(e) == LV_EVENT_RELEASED) {
            ui->host_->OnVolume(v);
        }
    });
    brightness_bar_ = Slider(y + h + (shape_ == Shape::kPort ? 10 : 8), h, kIconSun, str_.brightness, host_->GetBrightness(), [](lv_event_t* e) {
        Ui* ui = From(e);
        // Không cho về 0: màn tắt hẳn thì không còn thấy đường mà chỉnh lại.
        const int v = std::max<int>(lv_slider_get_value(static_cast<lv_obj_t*>(lv_event_get_target(e))), 5);
        ui->MoveBar(ui->brightness_bar_, v);
        ui->host_->OnBrightness(v, lv_event_get_code(e) == LV_EVENT_RELEASED);
    });

    const bool hexagon = state_.character == Character::kHexagon;
    const auto pick_hexagon = [](lv_event_t* e) { From(e)->host_->OnCharacter(Character::kHexagon); };
    const auto pick_eyes = [](lv_event_t* e) { From(e)->host_->OnCharacter(Character::kEyes); };
    const auto flip_theme = [](lv_event_t* e) { From(e)->host_->OnTheme(!From(e)->state_.dark); };
    const auto tap_wifi = [](lv_event_t* e) { From(e)->TapWifi(); };
    const Sprite& theme = kIcons24[state_.dark ? kIconMoon : kIconSun];
    const auto rotate = [](lv_event_t* e) { From(e)->host_->OnRotate(); };
    const Sprite* faces = land || slim ? kPreviews44 : kPreviews68;
    wifi_text_ = land || slim ? "Wi-Fi" : str_.wifi_change;
    struct Spot {
        int x, y, w, h;
    };
    // Nhân vật 1, nhân vật 2, nền, Wi-Fi, xoay. Ô rộng theo chữ bên trong, cách nhau từ 8.
    static constexpr Spot kSpots[][5] = {
        {{12, 156, 80, 74}, {100, 156, 62, 74}, {170, 156, 60, 74}, {238, 156, 70, 74}, {}},  // nút xoay nằm ở góc trên
        {{12, 148, 104, 78}, {124, 148, 104, 78}, {12, 234, 60, 76}, {80, 234, 78, 76}, {166, 234, 62, 76}},
        {{12, 230, 143, 118}, {165, 230, 143, 118}, {12, 366, 92, 84}, {114, 366, 92, 84}, {216, 366, 92, 84}},
        {{12, 180, 84, 128}, {105, 180, 84, 128}, {198, 180, 84, 128}, {291, 180, 84, 128}, {384, 180, 84, 128}},
    };
    const Spot* at = kSpots[static_cast<int>(shape_)];
    const auto tile = [&](const Spot& s, const Sprite& picture, const char* text, bool on, lv_event_cb_t cb) { return Tile(s.x, s.y, s.w, s.h, picture, text, on, cb); };
    if (shape_ == Shape::kPort) {
        Label(front_, str_.character, kHelp, pal_.mut, 14, 200, 200);
    }
    tile(at[0], faces[0], str_.hexagon, hexagon, pick_hexagon);
    tile(at[1], faces[1], str_.eyes, !hexagon, pick_eyes);
    tile(at[2], theme, state_.dark ? str_.dark : str_.light, false, flip_theme);
    wifi_label_ = tile(at[3], kIcons24[kIconWifi], wifi_text_, false, tap_wifi);
    if (land) {
        Button(224, 2, 84, 38, str_.rotate, kIconRotate, false, rotate, kBold16);
    } else {
        tile(at[4], kIcons24[kIconRotate], str_.rotate, false, rotate);
    }
}

}  // namespace makersg_ui
