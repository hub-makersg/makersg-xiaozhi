// MakerSG board, viết tiếp từ main/boards/bread-compact-esp32-lcd/esp32_bread_board_lcd.cc
// (78/xiaozhi-esp32, MIT, (c) 2025 Shenzhen Xinzhi Future Technology Co., Ltd.
// và Project Contributors).
#include "application.h"
#include "backlight.h"
#include "button.h"
#include "config.h"
#include "display/lcd_display.h"
#include "pdm_speaker_codec.h"
#include "wifi_board.h"

#include <driver/spi_common.h>
#include <esp_lcd_ili9341.h>
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_st7796.h>
#include <esp_log.h>
#include <esp_rom_sys.h>

#define TAG "MakersgEsp32Lcd"

#if CONFIG_MAKERSG_BOARD_TOUCH
#define TOUCH_BUTTON_GPIO TOUCH_IRQ_PIN
#else
#define TOUCH_BUTTON_GPIO GPIO_NUM_NC
#endif

class MakersgEsp32LcdBoard : public WifiBoard {
private:
    Button boot_button_;
    // Chân IRQ của XPT2046 xuống thấp khi có chạm, nên dùng như một nút bấm.
    Button touch_button_;
    LcdDisplay* display_ = nullptr;

    // Gọi trước InitializeSpi: bản 3.5"/4.0" dùng chung SCK và MOSI với màn.
    void InitializeTouchController() {
        // Giữ CS ở mức cao để XPT2046 không nghe dữ liệu gửi cho màn
        gpio_set_level(TOUCH_CS_PIN, 1);
        gpio_config_t io_conf = {};
        io_conf.pin_bit_mask = 1ULL << TOUCH_CS_PIN;
        io_conf.mode = GPIO_MODE_OUTPUT;
        ESP_ERROR_CHECK(gpio_config(&io_conf));

#if CONFIG_MAKERSG_BOARD_TOUCH
        gpio_set_level(TOUCH_SCK_PIN, 0);
        gpio_set_level(TOUCH_MOSI_PIN, 0);
        io_conf.pin_bit_mask = (1ULL << TOUCH_SCK_PIN) | (1ULL << TOUCH_MOSI_PIN);
        ESP_ERROR_CHECK(gpio_config(&io_conf));

        // Một lượt đo bỏ đi, với PD1 = PD0 = 0: chip ngủ giữa các lượt đo và bật chân IRQ
        constexpr uint32_t kCommand = 0xD0u << 16;
        gpio_set_level(TOUCH_CS_PIN, 0);
        for (int bit = 23; bit >= 0; bit--) {
            gpio_set_level(TOUCH_MOSI_PIN, (kCommand >> bit) & 1);
            esp_rom_delay_us(1);
            gpio_set_level(TOUCH_SCK_PIN, 1);
            esp_rom_delay_us(1);
            gpio_set_level(TOUCH_SCK_PIN, 0);
        }
        gpio_set_level(TOUCH_CS_PIN, 1);
#endif
    }

    void InitializeSpi() {
        spi_bus_config_t buscfg = {};
        buscfg.mosi_io_num = DISPLAY_MOSI_PIN;
        buscfg.miso_io_num = GPIO_NUM_NC;
        buscfg.sclk_io_num = DISPLAY_SCK_PIN;
        buscfg.quadwp_io_num = GPIO_NUM_NC;
        buscfg.quadhd_io_num = GPIO_NUM_NC;
        // SpiLcdDisplay vẽ từng dải 20 dòng, không cần bộ mô tả DMA cho cả khung hình
        buscfg.max_transfer_sz = DISPLAY_WIDTH * 20 * sizeof(uint16_t);
        ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO));
    }

    void InitializeLcdDisplay() {
        esp_lcd_panel_io_handle_t panel_io = nullptr;
        esp_lcd_panel_handle_t panel = nullptr;

        esp_lcd_panel_io_spi_config_t io_config = {};
        io_config.cs_gpio_num = DISPLAY_CS_PIN;
        io_config.dc_gpio_num = DISPLAY_DC_PIN;
        io_config.spi_mode = 0;
        io_config.pclk_hz = 40 * 1000 * 1000;
        io_config.trans_queue_depth = 10;
        io_config.lcd_cmd_bits = 8;
        io_config.lcd_param_bits = 8;
        ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(SPI2_HOST, &io_config, &panel_io));

        // Dùng chuỗi khởi tạo có sẵn trong component của từng chip
        esp_lcd_panel_dev_config_t panel_config = {};
        panel_config.reset_gpio_num = DISPLAY_RST_PIN;
        panel_config.rgb_ele_order = DISPLAY_RGB_ORDER;
        panel_config.bits_per_pixel = 16;
        if constexpr (kIsLcd28) {
            ESP_ERROR_CHECK(esp_lcd_new_panel_ili9341(panel_io, &panel_config, &panel));
        } else {
            ESP_ERROR_CHECK(esp_lcd_new_panel_st7796(panel_io, &panel_config, &panel));
        }

        ESP_ERROR_CHECK(esp_lcd_panel_reset(panel));
        ESP_ERROR_CHECK(esp_lcd_panel_init(panel));
        ESP_ERROR_CHECK(esp_lcd_panel_invert_color(panel, DISPLAY_INVERT_COLOR));
        ESP_ERROR_CHECK(esp_lcd_panel_swap_xy(panel, DISPLAY_SWAP_XY));
        ESP_ERROR_CHECK(esp_lcd_panel_mirror(panel, DISPLAY_MIRROR_X, DISPLAY_MIRROR_Y));

        display_ = new SpiLcdDisplay(panel_io, panel, DISPLAY_WIDTH, DISPLAY_HEIGHT,
                                     DISPLAY_OFFSET_X, DISPLAY_OFFSET_Y, DISPLAY_MIRROR_X,
                                     DISPLAY_MIRROR_Y, DISPLAY_SWAP_XY);
    }

    void InitializeButtons() {
        boot_button_.OnClick([this]() {
            auto& app = Application::GetInstance();
            if (app.GetDeviceState() == kDeviceStateStarting) {
                EnterWifiConfigMode();
                return;
            }
            app.ToggleChatState();
        });

        // Không vào cài Wi-Fi bằng cách chạm, tránh bấm nhầm lúc khởi động
        touch_button_.OnClick([]() {
            auto& app = Application::GetInstance();
            if (app.GetDeviceState() != kDeviceStateStarting) {
                app.ToggleChatState();
            }
        });
    }

public:
    MakersgEsp32LcdBoard() : boot_button_(BOOT_BUTTON_GPIO), touch_button_(TOUCH_BUTTON_GPIO) {
        InitializeTouchController();
        InitializeSpi();
        InitializeLcdDisplay();
        InitializeButtons();
        GetBacklight()->RestoreBrightness();
    }

    virtual AudioCodec* GetAudioCodec() override {
        static PdmSpeakerCodec audio_codec(AUDIO_INPUT_SAMPLE_RATE, AUDIO_OUTPUT_SAMPLE_RATE,
                                           AUDIO_SPK_GPIO_PDM, AUDIO_SPK_GPIO_ENABLE,
                                           AUDIO_I2S_MIC_GPIO_SCK, AUDIO_I2S_MIC_GPIO_WS,
                                           AUDIO_I2S_MIC_GPIO_DIN);
        return &audio_codec;
    }

    virtual Display* GetDisplay() override { return display_; }

    virtual Backlight* GetBacklight() override {
        static PwmBacklight backlight(DISPLAY_BACKLIGHT_PIN, DISPLAY_BACKLIGHT_OUTPUT_INVERT);
        return &backlight;
    }
};

DECLARE_BOARD(MakersgEsp32LcdBoard);
