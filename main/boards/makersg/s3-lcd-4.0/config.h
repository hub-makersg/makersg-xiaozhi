#ifndef _BOARD_CONFIG_H_
#define _BOARD_CONFIG_H_

#include <driver/gpio.h>

#define AUDIO_INPUT_SAMPLE_RATE 24000
#define AUDIO_OUTPUT_SAMPLE_RATE 24000

#define AUDIO_I2S_GPIO_MCLK GPIO_NUM_4
#define AUDIO_I2S_GPIO_WS GPIO_NUM_7
#define AUDIO_I2S_GPIO_BCLK GPIO_NUM_5
// DIN/DOUT tính từ phía ESP32: IO6 nhận tiếng mic (ASDOUT), IO8 gửi tiếng ra loa (DSDIN).
// Trang LCDWIKI gọi ngược lại vì tính từ phía ES8311.
#define AUDIO_I2S_GPIO_DIN GPIO_NUM_6
#define AUDIO_I2S_GPIO_DOUT GPIO_NUM_8

// IO1 mức thấp bật ampli (sơ đồ có R26 10K kéo lên 3V3 nên mặc định là tắt)
#define AUDIO_PA_ENABLE_PIN GPIO_NUM_1
#define AUDIO_CODEC_PA_PIN GPIO_NUM_NC
#define AUDIO_CODEC_I2C_SCL_PIN GPIO_NUM_15
#define AUDIO_CODEC_I2C_SDA_PIN GPIO_NUM_16
#define AUDIO_CODEC_ES8311_ADDR ES8311_CODEC_DEFAULT_ADDR

// WS2812B, một bóng
#define BUILTIN_LED_GPIO GPIO_NUM_42
#define BOOT_BUTTON_GPIO GPIO_NUM_0
#define VOLUME_UP_BUTTON_GPIO GPIO_NUM_NC
#define VOLUME_DOWN_BUTTON_GPIO GPIO_NUM_NC

// Màn ST7796S, SPI 4 dây. Chân reset của màn nối chung với EN của ESP32
#define DISPLAY_SPI_SCK_PIN GPIO_NUM_12
#define DISPLAY_SPI_MOSI_PIN GPIO_NUM_11
#define DISPLAY_SPI_MISO_PIN GPIO_NUM_13
#define DISPLAY_DC_PIN GPIO_NUM_46
#define DISPLAY_SPI_CS_PIN GPIO_NUM_10
#define DISPLAY_SPI_MODE 0
#define DISPLAY_RST_PIN GPIO_NUM_NC

#define DISPLAY_BACKLIGHT_PIN GPIO_NUM_45
#define DISPLAY_BACKLIGHT_OUTPUT_INVERT false

#define DISPLAY_WIDTH 320
#define DISPLAY_HEIGHT 480
#define DISPLAY_MIRROR_X true
#define DISPLAY_MIRROR_Y false
#define DISPLAY_SWAP_XY false

#define DISPLAY_RGB_ORDER LCD_RGB_ELEMENT_ORDER_BGR
#define DISPLAY_INVERT_COLOR true

#define DISPLAY_OFFSET_X 0
#define DISPLAY_OFFSET_Y 0

// Cảm ứng điện dung FT6336U, chung I2C0 với ES8311 và cổng I2C mở rộng.
// Toạ độ thô của chip theo chiều dọc của tấm cảm ứng, không đi qua MADCTL của ST7796S, nên
// DISPLAY_MIRROR_X không kéo theo TOUCH_MIRROR_X. Chưa thử trên bo: chạm 4 góc để kiểm.
#define TOUCH_RST_PIN GPIO_NUM_18
#define TOUCH_INT_PIN GPIO_NUM_17
#define TOUCH_SWAP_XY false
#define TOUCH_MIRROR_X false
#define TOUCH_MIRROR_Y false

// Đo pin: BAT+ -> R14 100K -> BAT_ADC (IO9) -> R15 100K -> GND, theo sơ đồ mạch LCDWIKI ES3C40P.
// Chân CHRG của TP4054 không nối về ESP32 nên trạng thái sạc chỉ là ước lượng.
#define BATTERY_ADC_UNIT ADC_UNIT_1
#define BATTERY_ADC_CHANNEL ADC_CHANNEL_8
#define BATTERY_UPPER_RESISTOR 100000
#define BATTERY_LOWER_RESISTOR 100000

#endif  // _BOARD_CONFIG_H_
