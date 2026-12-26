// MakerSG board, derived from main/boards/quandong/esp32-s3-spi-4.0/esp32-s3-spi-4.0.cc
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
#include <esp_lcd_st7796.h>
#include <esp_log.h>
#if CONFIG_MAKERSG_BOARD_TOUCH
#include <esp_lcd_touch_ft5x06.h>
#include <esp_lvgl_port.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#endif

#define TAG "MakersgS3Lcd40Board"

class MakersgS3Lcd40Board : public WifiBoard {
private:
    Button boot_button_;
    i2c_master_bus_handle_t i2c_bus_ = nullptr;
    MakersgDisplay<SpiLcdDisplay>* display_ = nullptr;
    AdcBatteryMonitor* battery_monitor_ = nullptr;

    // IO1 bật ampli ở mức thấp, phải kéo xuống ngay lúc khởi tạo
    void InitializeAudioEnable() {
        gpio_config_t io_conf = {};
        io_conf.pin_bit_mask = (1ULL << AUDIO_PA_ENABLE_PIN);
        io_conf.mode = GPIO_MODE_OUTPUT;
        io_conf.pull_up_en = GPIO_PULLUP_DISABLE;
        io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
        io_conf.intr_type = GPIO_INTR_DISABLE;
        gpio_config(&io_conf);
        gpio_set_level(AUDIO_PA_ENABLE_PIN, 0);
    }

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

    void InitializeSpi() {
        spi_bus_config_t buscfg = {};
        buscfg.mosi_io_num = DISPLAY_SPI_MOSI_PIN;
        buscfg.miso_io_num = DISPLAY_SPI_MISO_PIN;
        buscfg.sclk_io_num = DISPLAY_SPI_SCK_PIN;
        buscfg.quadwp_io_num = GPIO_NUM_NC;
        buscfg.quadhd_io_num = GPIO_NUM_NC;
        buscfg.max_transfer_sz = DISPLAY_WIDTH * DISPLAY_HEIGHT * sizeof(uint16_t);
        ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO));
    }

    void InitializeLcdDisplay() {
        esp_lcd_panel_io_handle_t panel_io = nullptr;
        esp_lcd_panel_handle_t panel = nullptr;

        ESP_LOGD(TAG, "Install panel IO");
        esp_lcd_panel_io_spi_config_t io_config = {};
        io_config.cs_gpio_num = DISPLAY_SPI_CS_PIN;
        io_config.dc_gpio_num = DISPLAY_DC_PIN;
        io_config.spi_mode = DISPLAY_SPI_MODE;
        io_config.pclk_hz = 40 * 1000 * 1000;
        io_config.trans_queue_depth = 10;
        io_config.lcd_cmd_bits = 8;
        io_config.lcd_param_bits = 8;
        ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(SPI2_HOST, &io_config, &panel_io));

        ESP_LOGD(TAG, "Install ST7796 LCD driver");
        esp_lcd_panel_dev_config_t panel_config = {};
        panel_config.reset_gpio_num = DISPLAY_RST_PIN;
        panel_config.rgb_ele_order = DISPLAY_RGB_ORDER;
        panel_config.bits_per_pixel = 16;
        // Không đặt vendor_config: dùng chuỗi khởi tạo ST7796 có sẵn trong component
        ESP_ERROR_CHECK(esp_lcd_new_panel_st7796(panel_io, &panel_config, &panel));

        esp_lcd_panel_reset(panel);
        esp_lcd_panel_init(panel);
        esp_lcd_panel_invert_color(panel, DISPLAY_INVERT_COLOR);
        esp_lcd_panel_swap_xy(panel, DISPLAY_SWAP_XY);
        esp_lcd_panel_mirror(panel, DISPLAY_MIRROR_X, DISPLAY_MIRROR_Y);
        esp_lcd_panel_disp_on_off(panel, true);

        display_ = new MakersgDisplay<SpiLcdDisplay>(
            panel_io, panel, DISPLAY_WIDTH, DISPLAY_HEIGHT, DISPLAY_OFFSET_X, DISPLAY_OFFSET_Y,
            DISPLAY_MIRROR_X, DISPLAY_MIRROR_Y, DISPLAY_SWAP_XY);
    }

#if CONFIG_MAKERSG_BOARD_TOUCH
    // Bo không trả lời I2C (hỏng hoặc đã tháo tấm cảm ứng) thì ghi cảnh báo rồi chạy tiếp.
    void InitializeTouch() {
        // Driver chỉ chờ 10 ms sau khi nhả reset, còn datasheet FT6336U ghi Trst >= 5 ms và
        // Trsi 300 ms, nên tự reset ở đây và không giao chân RST cho driver.
        gpio_config_t rst_cfg = {};
        rst_cfg.pin_bit_mask = 1ULL << TOUCH_RST_PIN;
        rst_cfg.mode = GPIO_MODE_OUTPUT;
        ESP_ERROR_CHECK(gpio_config(&rst_cfg));
        gpio_set_level(TOUCH_RST_PIN, 0);
        vTaskDelay(pdMS_TO_TICKS(10));
        gpio_set_level(TOUCH_RST_PIN, 1);
        vTaskDelay(pdMS_TO_TICKS(300));

        esp_err_t err = i2c_master_probe(i2c_bus_, ESP_LCD_TOUCH_IO_I2C_FT5x06_ADDRESS, 100);
        if (err != ESP_OK) {
            ESP_LOGW(TAG, "Touch controller not responding (%s), continuing without touch",
                     esp_err_to_name(err));
            return;
        }

        esp_lcd_panel_io_handle_t tp_io = nullptr;
        esp_lcd_panel_io_i2c_config_t tp_io_config = ESP_LCD_TOUCH_IO_I2C_FT5x06_CONFIG();
        tp_io_config.scl_speed_hz = 400 * 1000;
        err = esp_lcd_new_panel_io_i2c(i2c_bus_, &tp_io_config, &tp_io);
        if (err != ESP_OK) {
            ESP_LOGW(TAG, "Failed to create touch IO (%s), continuing without touch",
                     esp_err_to_name(err));
            return;
        }

        esp_lcd_touch_config_t tp_cfg = {};
        tp_cfg.x_max = DISPLAY_WIDTH;
        tp_cfg.y_max = DISPLAY_HEIGHT;
        tp_cfg.rst_gpio_num = GPIO_NUM_NC;
        tp_cfg.int_gpio_num = TOUCH_INT_PIN;
        tp_cfg.flags.swap_xy = TOUCH_SWAP_XY;
        tp_cfg.flags.mirror_x = TOUCH_MIRROR_X;
        tp_cfg.flags.mirror_y = TOUCH_MIRROR_Y;
        esp_lcd_touch_handle_t tp = nullptr;
        err = esp_lcd_touch_new_i2c_ft5x06(tp_io, &tp_cfg, &tp);
        if (err != ESP_OK) {
            ESP_LOGW(TAG, "Failed to initialize touch (%s), continuing without touch",
                     esp_err_to_name(err));
            esp_lcd_panel_io_del(tp_io);
            return;
        }

        lvgl_port_touch_cfg_t touch_cfg = {};
        touch_cfg.disp = lv_display_get_default();
        touch_cfg.handle = tp;
        if (lvgl_port_add_touch(&touch_cfg) == nullptr) {
            ESP_LOGW(TAG, "Failed to register touch with LVGL, continuing without touch");
            esp_lcd_touch_del(tp);
            esp_lcd_panel_io_del(tp_io);
            return;
        }
        display_->SetTouch(true);
        ESP_LOGI(TAG, "Touch controller FT6336U ready");
    }
#endif  // CONFIG_MAKERSG_BOARD_TOUCH

    void InitializeBatteryMonitor() {
        battery_monitor_ = new AdcBatteryMonitor(BATTERY_ADC_UNIT, BATTERY_ADC_CHANNEL,
                                                 BATTERY_UPPER_RESISTOR, BATTERY_LOWER_RESISTOR);
    }

    void InitializeButtons() {
        // Bấm BOOT lúc đang khởi động thì vào cài Wi-Fi, còn lại là bật/tắt trò chuyện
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
    MakersgS3Lcd40Board() : boot_button_(BOOT_BUTTON_GPIO, false, 3000) {
        InitializeAudioEnable();
        InitializeI2c();
        InitializeSpi();
        InitializeLcdDisplay();
#if CONFIG_MAKERSG_BOARD_TOUCH
        InitializeTouch();
#endif
        InitializeBatteryMonitor();
        InitializeButtons();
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

    virtual Led* GetLed() override {
        static MakersgLed led(BUILTIN_LED_GPIO);
        return &led;
    }

    virtual bool GetBatteryLevel(int& level, bool& charging, bool& discharging) override {
        level = battery_monitor_->GetBatteryLevel();
        charging = battery_monitor_->IsCharging();
        discharging = battery_monitor_->IsDischarging();
        return true;
    }

    virtual Backlight* GetBacklight() override {
        static PwmBacklight backlight(DISPLAY_BACKLIGHT_PIN, DISPLAY_BACKLIGHT_OUTPUT_INVERT);
        return &backlight;
    }
};

DECLARE_BOARD(MakersgS3Lcd40Board);
