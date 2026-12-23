#ifndef _BOARD_CONFIG_H_
#define _BOARD_CONFIG_H_

#include <driver/gpio.h>
#include <string_view>

// Bảng chân: trang bo và sơ đồ nguyên lý LCDWIKI của E32R28T/E32N28T, E32R35T/E32N35T,
// E32R40T/E32N40T. Cách nối mic: README.md trong thư mục này.

// Cỡ màn lấy từ tên bản build (scripts/build.py --name ...), không cần thêm tuỳ chọn Kconfig.
constexpr std::string_view kBuildName{BOARD_NAME};
constexpr bool kIsLcd28 = kBuildName.starts_with("esp32-lcd-2.8");
constexpr bool kIsLcd35 = kBuildName.starts_with("esp32-lcd-3.5");
constexpr bool kIsLcd40 = kBuildName.starts_with("esp32-lcd-4.0");
static_assert(
    kIsLcd28 || kIsLcd35 || kIsLcd40,
    "Build with scripts/build.py makersg/esp32-lcd --name esp32-lcd-<2.8|3.5|4.0>[-touch]");

#define AUDIO_INPUT_SAMPLE_RATE 16000
#define AUDIO_OUTPUT_SAMPLE_RATE 24000

// Mic I2S gắn ngoài (INMP441, L/R nối GND)
// 2.8": IO18, IO27 ở đầu SPI P3; 3.5"/4.0": IO25, IO32 ở đầu I2C P4
#define AUDIO_I2S_MIC_GPIO_SCK (kIsLcd28 ? GPIO_NUM_18 : GPIO_NUM_25)
#define AUDIO_I2S_MIC_GPIO_WS (kIsLcd28 ? GPIO_NUM_27 : GPIO_NUM_32)
#define AUDIO_I2S_MIC_GPIO_DIN GPIO_NUM_35

// Loa trên bo: PDM ra IO26, qua bộ lọc RC rồi vào ampli. IO4 mức thấp là bật ampli.
#define AUDIO_SPK_GPIO_PDM GPIO_NUM_26
#define AUDIO_SPK_GPIO_ENABLE GPIO_NUM_4

#define BOOT_BUTTON_GPIO GPIO_NUM_0

// Màn nằm đúng bộ chân IOMUX của SPI2. Chân reset nối chung EN.
#define DISPLAY_SCK_PIN GPIO_NUM_14
#define DISPLAY_MOSI_PIN GPIO_NUM_13
#define DISPLAY_CS_PIN GPIO_NUM_15
#define DISPLAY_DC_PIN GPIO_NUM_2
#define DISPLAY_RST_PIN GPIO_NUM_NC

#define DISPLAY_BACKLIGHT_PIN (kIsLcd28 ? GPIO_NUM_21 : GPIO_NUM_27)
#define DISPLAY_BACKLIGHT_OUTPUT_INVERT false

// 2.8": ILI9341V 240x320, MADCTL 0x08. 3.5"/4.0": ST7796 320x480, MADCTL 0x48.
// Màn TN, chuỗi khởi tạo của hãng không bật đảo màu.
#define DISPLAY_WIDTH (kIsLcd28 ? 240 : 320)
#define DISPLAY_HEIGHT (kIsLcd28 ? 320 : 480)
#define DISPLAY_MIRROR_X (!kIsLcd28)
#define DISPLAY_MIRROR_Y false
#define DISPLAY_SWAP_XY false
#define DISPLAY_INVERT_COLOR false
#define DISPLAY_RGB_ORDER LCD_RGB_ELEMENT_ORDER_BGR
#define DISPLAY_OFFSET_X 0
#define DISPLAY_OFFSET_Y 0

// XPT2046: 2.8" có bus riêng, 3.5"/4.0" chung SCK/MOSI với màn
#define TOUCH_SCK_PIN (kIsLcd28 ? GPIO_NUM_25 : DISPLAY_SCK_PIN)
#define TOUCH_MOSI_PIN (kIsLcd28 ? GPIO_NUM_32 : DISPLAY_MOSI_PIN)
#define TOUCH_CS_PIN GPIO_NUM_33
#define TOUCH_IRQ_PIN GPIO_NUM_36

#endif  // _BOARD_CONFIG_H_
