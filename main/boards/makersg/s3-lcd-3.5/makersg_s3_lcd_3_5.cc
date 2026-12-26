// MakerSG board, derived from main/boards/quandong/esp32-s3-qspi-3.5/esp32-s3-qspi-3.5.cc
// (78/xiaozhi-esp32, MIT).
#include "adc_battery_monitor.h"
#include "application.h"
#include "button.h"
#include "codecs/es8311_audio_codec.h"
#include "config.h"
#include "display/lcd_display.h"
#include "makersg_display.h"
#include "makersg_led.h"
#include "wifi_board.h"

#include <driver/i2c_master.h>
#include <driver/spi_common.h>
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_st77922.h>
#include <esp_log.h>
#include <esp_lvgl_port.h>
#include <esp_timer.h>
#include <lvgl.h>

#include <algorithm>
#include <cstdlib>

#define TAG "MakersgS3Lcd35Board"

static_assert(!DISPLAY_SWAP_XY, "ST77922 does not support swapping the X and Y axes");

#if CONFIG_MAKERSG_BOARD_TOUCH
// Cảm ứng nằm trong ST77922, thanh ghi 16 bit, đọc theo kiểu hỏi vòng từ task LVGL.
// Lỗi I2C chỉ ghi cảnh báo: màn, loa và mic vẫn phải chạy khi tấm cảm ứng hỏng.
class St77922Touch {
public:
    bool Initialize(i2c_master_bus_handle_t i2c_bus) {
        gpio_config_t int_cfg = {};
        int_cfg.pin_bit_mask = 1ULL << TOUCH_INT_PIN;
        int_cfg.mode = GPIO_MODE_INPUT;
        int_cfg.pull_up_en = GPIO_PULLUP_ENABLE;
        gpio_config(&int_cfg);

        gpio_config_t rst_cfg = {};
        rst_cfg.pin_bit_mask = 1ULL << TOUCH_RST_PIN;
        rst_cfg.mode = GPIO_MODE_OUTPUT;
        gpio_config(&rst_cfg);
        gpio_set_level(TOUCH_RST_PIN, 0);
        vTaskDelay(pdMS_TO_TICKS(10));
        gpio_set_level(TOUCH_RST_PIN, 1);
        vTaskDelay(pdMS_TO_TICKS(100));

        i2c_device_config_t dev_cfg = {};
        dev_cfg.dev_addr_length = I2C_ADDR_BIT_LEN_7;
        dev_cfg.device_address = TOUCH_I2C_ADDR;
        dev_cfg.scl_speed_hz = 400000;
        esp_err_t err = i2c_master_bus_add_device(i2c_bus, &dev_cfg, &dev_);
        if (err != ESP_OK) {
            ESP_LOGW(TAG, "Touch disabled, cannot add I2C device: %s", esp_err_to_name(err));
            return false;
        }

        uint8_t points = 0;
        for (int attempt = 0; attempt < 3; attempt++) {
            err = Read(kRegMaxTouches, &points, 1);
            if (err == ESP_OK) {
                break;
            }
            vTaskDelay(pdMS_TO_TICKS(50));
        }
        if (err != ESP_OK) {
            ESP_LOGW(TAG, "Touch disabled, no answer at 0x%02x: %s", TOUCH_I2C_ADDR,
                     esp_err_to_name(err));
            i2c_master_bus_rm_device(dev_);
            dev_ = nullptr;
            return false;
        }
        if (points > 0) {
            max_points_ = std::min<int>(points, kMaxPoints);
        }
        ESP_LOGI(TAG, "Touch ready, max points: %d", max_points_);
        return true;
    }

    // Hàm đọc của LVGL, chạy trong task LVGL.
    static void ReadCallback(lv_indev_t* indev, lv_indev_data_t* data) {
        auto* self = static_cast<St77922Touch*>(lv_indev_get_user_data(indev));
        bool pressed = self->Poll();
        data->point.x = self->x_;
        data->point.y = self->y_;
        data->state = pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
    }

private:
    static constexpr uint16_t kRegMaxTouches = 0x0009;
    static constexpr uint16_t kRegInfo = 0x0010;
    static constexpr uint16_t kRegPoint0 = 0x0014;
    static constexpr int kPointBytes = 7;
    static constexpr int kMaxPoints = 10;
    static constexpr int kI2cTimeoutMs = 20;
    static constexpr int kErrorsBeforeBackoff = 5;
    static constexpr int64_t kBackoffUs = 1000 * 1000;

    i2c_master_dev_handle_t dev_ = nullptr;
    int max_points_ = 1;
    int errors_ = 0;
    int64_t retry_at_us_ = 0;
    bool was_pressed_ = false;
    int x_ = 0;
    int y_ = 0;

    esp_err_t Read(uint16_t reg, uint8_t* data, size_t len) {
        const uint8_t addr[2] = {static_cast<uint8_t>(reg >> 8), static_cast<uint8_t>(reg & 0xFF)};
        return i2c_master_transmit_receive(dev_, addr, sizeof(addr), data, len, kI2cTimeoutMs);
    }

    // Đọc lỗi liên tiếp thì giãn còn 1 lần/giây, tránh giữ khoá LVGL và bus I2C chung với ES8311.
    bool CheckError(esp_err_t err) {
        if (err == ESP_OK) {
            if (errors_ >= kErrorsBeforeBackoff) {
                ESP_LOGI(TAG, "Touch recovered");
            }
            errors_ = 0;
            return true;
        }
        if (errors_ < kErrorsBeforeBackoff && ++errors_ == kErrorsBeforeBackoff) {
            ESP_LOGW(TAG, "Touch read keeps failing: %s, retry every second", esp_err_to_name(err));
        }
        if (errors_ >= kErrorsBeforeBackoff) {
            retry_at_us_ = esp_timer_get_time() + kBackoffUs;
        }
        return false;
    }

    bool Poll() {
        bool pressed = ReadPoint();
        if (pressed && !was_pressed_) {
            ESP_LOGI(TAG, "Touch down x=%d y=%d", x_, y_);
        }
        was_pressed_ = pressed;
        return pressed;
    }

    bool ReadPoint() {
        if (errors_ >= kErrorsBeforeBackoff && esp_timer_get_time() < retry_at_us_) {
            return false;
        }
        uint8_t info = 0;
        if (!CheckError(Read(kRegInfo, &info, 1)) || !(info & 0x08)) {
            return false;
        }
        // Phải đọc đủ mọi điểm trong một lần thì chip mới xoá bộ đệm.
        uint8_t buf[kPointBytes * kMaxPoints];
        if (!CheckError(Read(kRegPoint0, buf, kPointBytes * max_points_))) {
            return false;
        }
        for (int i = 0; i < max_points_; i++) {
            const uint8_t* p = &buf[i * kPointBytes];
            if (!(p[0] & 0x80)) {
                continue;
            }
            int x = std::min(((p[0] & 0x3F) << 8) | p[1], DISPLAY_WIDTH - 1);
            int y = std::min(((p[2] & 0x3F) << 8) | p[3], DISPLAY_HEIGHT - 1);
            // Bỏ qua rung dưới 4 điểm ảnh khi đang giữ, tránh chạm bị hiểu thành cuộn.
            if (!was_pressed_ || std::abs(x - x_) > 3 || std::abs(y - y_) > 3) {
                x_ = x;
                y_ = y;
            }
            return true;
        }
        return false;
    }
};
#endif  // CONFIG_MAKERSG_BOARD_TOUCH

// Chuỗi khởi tạo của hãng, bản tháng 10/2026 (board quandong). Lý do chọn: xem README.
// Trong chuỗi có 0x21 (bật đảo màu) và 0x36=0x00 (MADCTL, thứ tự màu RGB).
// clang-format off
static const st77922_lcd_init_cmd_t lcd_init_cmds[] = {
    {0xF1, (uint8_t []){0x00}, 1, 0},
    {0x60, (uint8_t []){0x00, 0x00, 0x00}, 3, 0},
    {0x65, (uint8_t []){0x80}, 1, 0},
    {0x79, (uint8_t []){0x06}, 1, 0},
    {0x7B, (uint8_t []){0x00, 0x08, 0x08}, 3, 0},
    {0x80, (uint8_t []){0x55, 0x62, 0x2F, 0x17, 0xF0, 0x52, 0x70, 0xD2, 0x52, 0x62, 0xEA}, 11, 0},
    {0x81, (uint8_t []){0x26, 0x52, 0x72, 0x27}, 4, 0},
    {0x84, (uint8_t []){0x92, 0x25}, 2, 0},
    {0x87, (uint8_t []){0x10, 0x10, 0x58, 0x00, 0x02, 0x3A}, 6, 0},
    {0x88, (uint8_t []){0x00, 0x00, 0x2C, 0x10, 0x04, 0x00, 0x00, 0x00, 0x01, 0x01, 0x01, 0x01, 0x01, 0x00, 0x06}, 15, 0},
    {0x89, (uint8_t []){0x00, 0x00, 0x00}, 3, 0},
    {0x8A, (uint8_t []){0x13, 0x00, 0x2C, 0x00, 0x00, 0x2C, 0x10, 0x10, 0x00, 0x3E, 0x19}, 11, 0},
    {0x8B, (uint8_t []){0x15, 0xB1, 0xB1, 0x44, 0x96, 0x2C, 0x10, 0x97, 0x8E}, 9, 0},
    {0x8C, (uint8_t []){0x1D, 0xB1, 0xB1, 0x44, 0x96, 0x2C, 0x10, 0x50, 0x0F, 0x01, 0xC5, 0x12, 0x09}, 13, 0},
    {0x8D, (uint8_t []){0x0C}, 1, 0},
    {0x8E, (uint8_t []){0x33, 0x01, 0x0C, 0x13, 0x01, 0x01}, 6, 0},
    {0xB3, (uint8_t []){0x00, 0x30}, 2, 0},
    {0xF1, (uint8_t []){0x00}, 1, 0},
    {0x71, (uint8_t []){0xD0}, 1, 0},//0xC0
    {0x66, (uint8_t []){0x02, 0x3F}, 2,  0},
    {0xBE, (uint8_t []){0x26, 0x00, 0x9D}, 3, 0},//0x24
    {0x70, (uint8_t []){0x01, 0xA6, 0x11, 0x40, 0xE0, 0x00, 0x11, 0x60, 0x11, 0x00, 0x00, 0x1A}, 12, 0}, //2-0xA0 8-0x69
    {0x90, (uint8_t []){0x04, 0x04, 0x55, 0x74, 0x00, 0x40, 0x43, 0x2D, 0x2D}, 9, 0},//8,9-0x27
    {0x91, (uint8_t []){0x04, 0x04, 0x55, 0x75, 0x00, 0x40, 0x42, 0x2D, 0x2D}, 9, 0},//8,9-0x27
    {0x92, (uint8_t []){0x04, 0x44, 0x55, 0xC0, 0x06, 0x00, 0x07, 0x05, 0x90, 0x2D}, 10, 0},//10-0x27
    {0x93, (uint8_t []){0x04, 0x43, 0x11, 0x00, 0x00, 0x00, 0x00, 0x05, 0x90, 0x2D}, 10, 0},//10-0x27
    {0x94, (uint8_t []){0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, 6, 0},
    {0x95, (uint8_t []){0x96, 0x16, 0x00, 0x00, 0xFF}, 5, 0},
    {0x96, (uint8_t []){0x44, 0x53, 0x03, 0x12, 0x23, 0x24, 0x06, 0x05, 0x9A, 0x2D, 0x00, 0x44}, 12, 0},//9-0x94,10-0x27
    {0x97, (uint8_t []){0x44, 0x53, 0x47, 0x56, 0x20, 0x20, 0x02, 0x01, 0x9A, 0x2D, 0x00, 0x44}, 12, 0},//9-0x94,10-0x27
    {0xBA, (uint8_t []){0x55, 0x9A, 0x2D, 0x9A, 0x2D}, 5, 0}, //2,4-0x94,5-0x27
    {0x9A, (uint8_t []){0x40, 0x00, 0x06, 0x00, 0x00, 0x00, 0x00}, 7, 0},
    {0x9B, (uint8_t []){0x00, 0x00, 0x06, 0x00, 0x00, 0x00, 0x00}, 7, 0},
    {0x9C, (uint8_t []){0x5C, 0x12, 0x00, 0x00, 0x10, 0x12, 0x00, 0x00, 0x10, 0x02, 0x00, 0x00, 0x00}, 13, 0},
    {0x9D, (uint8_t []){0x8A, 0x51, 0x00, 0x00, 0x00, 0x80, 0x1E, 0x01}, 8, 0},
    {0x9E, (uint8_t []){0x51, 0x00, 0x00, 0x00, 0x80, 0x1E, 0x01}, 7, 0},
    {0xB4, (uint8_t []){0x1D, 0x1C, 0x1E, 0x0B, 0x14, 0x02, 0x13, 0x09, 0x1E, 0x00, 0x1E, 0x10}, 12, 0},
    {0xB5, (uint8_t []){0x1D, 0x1C, 0x1E, 0x0A, 0x15, 0x03, 0x11, 0x08, 0x1E, 0x01, 0x1E, 0x12}, 12, 0},
    {0xB6, (uint8_t []){0x77, 0x77, 0x00, 0x0A, 0xFF, 0x0A, 0xFF}, 7, 0},
    {0x86, (uint8_t []){0xC6, 0x04, 0xB1, 0x02, 0x58, 0x12, 0x58, 0x0C, 0x13, 0x01, 0xA5, 0x00, 0xA5, 0xA5}, 14, 0},//1-0xCD
    {0xB7, (uint8_t []){0x07, 0x0A, 0x0E, 0x06, 0x05, 0x03, 0x2B, 0x03, 0x03, 0x42, 0x07, 0x10, 0x10, 0x2E, 0x3F, 0x0D}, 16, 0},
    {0xB8, (uint8_t []){0x07, 0x0A, 0x0D, 0x05, 0x05, 0x02, 0x2B, 0x02, 0x03, 0x42, 0x06, 0x10, 0x0F, 0x2E, 0x3F, 0x0D}, 16, 0},
    {0xB9, (uint8_t []){0x23, 0x23}, 2, 0},
    {0xBF, (uint8_t []){0x10, 0x14, 0x14, 0x0B, 0x0B, 0x0B}, 6, 0},
    {0xF2, (uint8_t []){0x00}, 1, 0},
    {0x73, (uint8_t []){0x04, 0xDA, 0x12, 0x54, 0x47}, 5, 0},
    {0x77, (uint8_t []){0x6B, 0x5B, 0xFD, 0xC3, 0xC5}, 5, 0},
    {0x7A, (uint8_t []){0x15, 0x27}, 2, 0},
    {0x7B, (uint8_t []){0x04, 0x57}, 2, 0},
    {0x7E, (uint8_t []){0x01, 0x0E}, 2, 0},
    {0xBF, (uint8_t []){0x36}, 1, 0},
    {0xE3, (uint8_t []){0x40, 0x40}, 2, 0},
    {0xF0, (uint8_t []){0x00}, 1, 0},
    {0xD0, (uint8_t []){0x00}, 1, 0},
    {0x2A, (uint8_t []){0x00, 0x00, 0x01, 0x3F}, 4, 0},
    {0x2B, (uint8_t []){0x00, 0x00, 0x01, 0xDF}, 4, 0},
    {0x21, (uint8_t []){0x00}, 0, 0},
    {0x11, (uint8_t []){0x00}, 0, 120},
    {0x29, (uint8_t []){0x00}, 0, 0},
    {0x2C, (uint8_t []){0x00}, 0, 0},
    {0x3A, (uint8_t []){0x01}, 1, 0},//0x01
    {0x36, (uint8_t []){0x00}, 1, 0},
    {0x35, (uint8_t []){0x01}, 1, 20},
};
// clang-format on

// ST77922 bắt buộc vùng vẽ theo trục X chia hết cho 4 điểm ảnh, nếu không hình bị vỡ.
// Xoay 90 hoặc 270 độ thì trục X của tấm màn là trục Y của giao diện.
static void st77922_rounder_cb(lv_event_t* e) {
    lv_area_t* area = (lv_area_t*)lv_event_get_param(e);
    const auto rotation = lv_display_get_rotation(static_cast<lv_display_t*>(lv_event_get_target(e)));
    if (rotation == LV_DISPLAY_ROTATION_90 || rotation == LV_DISPLAY_ROTATION_270) {
        area->y1 = (area->y1 >> 2) << 2;
        area->y2 = ((area->y2 >> 2) << 2) + 3;
        return;
    }
    area->x1 = (area->x1 >> 2) << 2;
    area->x2 = ((area->x2 >> 2) << 2) + 3;
}

class St77922Display : public LcdDisplay {
private:
    void LvglInit(bool mirror_x, bool mirror_y, bool swap_xy) {
        lv_init();
        lvgl_port_cfg_t port_cfg = ESP_LVGL_PORT_INIT_CONFIG();
        port_cfg.task_priority = 1;
#if CONFIG_SOC_CPU_CORES_NUM > 1
        port_cfg.task_affinity = 1;
#endif
        lvgl_port_init(&port_cfg);

        const lvgl_port_display_cfg_t display_cfg = {
            .io_handle = panel_io_,
            .panel_handle = panel_,
            .control_handle = nullptr,
            .buffer_size = static_cast<uint32_t>(DISPLAY_BUFFER_SIZE),
            .double_buffer = false,
            .trans_size = 0,
            .hres = static_cast<uint32_t>(DISPLAY_WIDTH),
            .vres = static_cast<uint32_t>(DISPLAY_HEIGHT),
            .monochrome = false,
            .rotation =
                {
                    .swap_xy = swap_xy,
                    .mirror_x = mirror_x,
                    .mirror_y = mirror_y,
                },
            .color_format = LV_COLOR_FORMAT_RGB565,
            .flags =
                {
                    .buff_dma = 1,
                    .buff_spiram = 0,
                    // ST77922 nối QSPI không đổi được trục X, Y nên phải xoay bằng phần mềm.
                    .sw_rotate = 1,
                    .swap_bytes = 1,
                    .full_refresh = 0,
                    .direct_mode = 0,
                },
        };
        display_ = lvgl_port_add_disp(&display_cfg);
        if (display_ != nullptr) {
            lv_display_add_event_cb(display_, st77922_rounder_cb, LV_EVENT_INVALIDATE_AREA,
                                    nullptr);
        }
    }

public:
    St77922Display(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_handle_t panel, int width,
                   int height, int offset_x, int offset_y, bool mirror_x, bool mirror_y,
                   bool swap_xy)
        : LcdDisplay(panel_io, panel, width, height) {
        LvglInit(mirror_x, mirror_y, swap_xy);
        if (offset_x != 0 || offset_y != 0) {
            lv_display_set_offset(display_, offset_x, offset_y);
        }
    }
};

class MakersgS3Lcd35Board : public WifiBoard {
private:
    Button boot_button_;
    i2c_master_bus_handle_t i2c_bus_;
    MakersgDisplay<St77922Display>* display_ = nullptr;
    AdcBatteryMonitor* battery_monitor_ = nullptr;
#if CONFIG_MAKERSG_BOARD_TOUCH
    St77922Touch touch_;
#endif

    void InitializeI2c() {
        i2c_master_bus_config_t i2c_bus_cfg = {
            .i2c_port = I2C_NUM_0,
            .sda_io_num = AUDIO_CODEC_I2C_SDA_PIN,
            .scl_io_num = AUDIO_CODEC_I2C_SCL_PIN,
            .clk_source = I2C_CLK_SRC_DEFAULT,
            .glitch_ignore_cnt = 7,
            .intr_priority = 0,
            .trans_queue_depth = 0,
            .flags =
                {
                    .enable_internal_pullup = 1,
                },
        };
        ESP_ERROR_CHECK(i2c_new_master_bus(&i2c_bus_cfg, &i2c_bus_));
    }

    void InitializeQspiBus() {
        spi_bus_config_t buscfg = {};
        buscfg.sclk_io_num = DISPLAY_CLK_PIN;
        buscfg.data0_io_num = DISPLAY_DATA0_PIN;
        buscfg.data1_io_num = DISPLAY_DATA1_PIN;
        buscfg.data2_io_num = DISPLAY_DATA2_PIN;
        buscfg.data3_io_num = DISPLAY_DATA3_PIN;
        buscfg.max_transfer_sz = DISPLAY_BUFFER_SIZE * sizeof(uint16_t);
        ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO));
    }

    void InitializeLcdDisplay() {
        esp_lcd_panel_io_handle_t panel_io = nullptr;
        esp_lcd_panel_handle_t panel = nullptr;

        ESP_LOGD(TAG, "Install QSPI panel IO");
        esp_lcd_panel_io_spi_config_t io_config = {};
        io_config.cs_gpio_num = DISPLAY_CS_PIN;
        io_config.dc_gpio_num = GPIO_NUM_NC;
        io_config.spi_mode = 0;
        io_config.pclk_hz = 80 * 1000 * 1000;
        io_config.trans_queue_depth = 10;
        io_config.lcd_cmd_bits = 32;
        io_config.lcd_param_bits = 8;
        io_config.flags.quad_mode = true;
        ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(SPI2_HOST, &io_config, &panel_io));

        ESP_LOGD(TAG, "Install ST77922 LCD driver");
        st77922_vendor_config_t vendor_config = {
            .init_cmds = lcd_init_cmds,
            .init_cmds_size = sizeof(lcd_init_cmds) / sizeof(st77922_lcd_init_cmd_t),
            .flags = {.use_qspi_interface = 1},
        };
        esp_lcd_panel_dev_config_t panel_config = {};
        panel_config.reset_gpio_num = DISPLAY_RST_PIN;
        panel_config.rgb_ele_order = DISPLAY_RGB_ORDER;
        panel_config.bits_per_pixel = 16;
        panel_config.vendor_config = (void*)&vendor_config;
        ESP_ERROR_CHECK(esp_lcd_new_panel_st77922(panel_io, &panel_config, &panel));

        ESP_ERROR_CHECK(esp_lcd_panel_reset(panel));
        ESP_ERROR_CHECK(esp_lcd_panel_init(panel));
        ESP_ERROR_CHECK(esp_lcd_panel_invert_color(panel, DISPLAY_INVERT_COLOR));
        ESP_ERROR_CHECK(esp_lcd_panel_mirror(panel, DISPLAY_MIRROR_X, DISPLAY_MIRROR_Y));
        ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel, true));

        display_ = new MakersgDisplay<St77922Display>(
            panel_io, panel, DISPLAY_WIDTH, DISPLAY_HEIGHT, DISPLAY_OFFSET_X, DISPLAY_OFFSET_Y,
            DISPLAY_MIRROR_X, DISPLAY_MIRROR_Y, DISPLAY_SWAP_XY);
    }

#if CONFIG_MAKERSG_BOARD_TOUCH
    void InitializeTouch() {
        if (!touch_.Initialize(i2c_bus_)) {
            return;
        }
        // Task LVGL đã chạy từ lúc tạo màn nên phải giữ khoá.
        DisplayLockGuard lock(display_);
        lv_indev_t* indev = lv_indev_create();
        lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
        lv_indev_set_user_data(indev, &touch_);
        lv_indev_set_read_cb(indev, St77922Touch::ReadCallback);
        lv_indev_set_display(indev, lv_display_get_default());
        display_->SetTouch(true);
    }
#endif

    void InitializeBatteryMonitor() {
        // Chân CHRG của TP4054 không nối về ESP32-S3 nên trạng thái sạc do thư viện ước lượng.
        battery_monitor_ = new AdcBatteryMonitor(BATTERY_ADC_UNIT, BATTERY_ADC_CHANNEL,
                                                 BATTERY_UPPER_RESISTOR, BATTERY_LOWER_RESISTOR);
    }

    void InitializeButtons() {
        // Bấm BOOT lúc đang khởi động thì vào cài Wi-Fi, lúc khác thì bật/tắt hội thoại.
        boot_button_.OnClick([this]() {
            auto& app = Application::GetInstance();
            if (app.GetDeviceState() == kDeviceStateStarting) {
                EnterWifiConfigMode();
                return;
            }
            app.ToggleChatState();
        });
        // Giữ BOOT 3 giây để đổi Wi-Fi, dùng được cả khi máy đang ở màn chờ.
        boot_button_.OnLongPress([this]() { EnterWifiConfigMode(); });
    }

public:
    MakersgS3Lcd35Board() : boot_button_(BOOT_BUTTON_GPIO, false, 3000) {
        InitializeI2c();
        InitializeQspiBus();
        InitializeLcdDisplay();
#if CONFIG_MAKERSG_BOARD_TOUCH
        InitializeTouch();
#endif
        InitializeButtons();
        InitializeBatteryMonitor();
        display_->RegisterTools();
        GetBacklight()->RestoreBrightness();
    }

    virtual AudioCodec* GetAudioCodec() override {
        static Es8311AudioCodec audio_codec(
            i2c_bus_, I2C_NUM_0, AUDIO_INPUT_SAMPLE_RATE, AUDIO_OUTPUT_SAMPLE_RATE,
            AUDIO_I2S_GPIO_MCLK, AUDIO_I2S_GPIO_BCLK, AUDIO_I2S_GPIO_WS, AUDIO_I2S_GPIO_DOUT,
            AUDIO_I2S_GPIO_DIN, AUDIO_CODEC_PA_PIN, AUDIO_CODEC_ES8311_ADDR, true, true);
        return &audio_codec;
    }

    virtual Display* GetDisplay() override { return display_; }

    virtual Backlight* GetBacklight() override {
        static PwmBacklight backlight(DISPLAY_BACKLIGHT_PIN, DISPLAY_BACKLIGHT_OUTPUT_INVERT);
        return &backlight;
    }

    virtual Led* GetLed() override {
        static MakersgLed led(BUILTIN_LED_GPIO);
        return &led;
    }

    virtual bool GetBatteryLevel(int& level, bool& charging, bool& discharging) override {
        charging = battery_monitor_->IsCharging();
        discharging = battery_monitor_->IsDischarging();
        level = battery_monitor_->GetBatteryLevel();
        return true;
    }
};

DECLARE_BOARD(MakersgS3Lcd35Board);
