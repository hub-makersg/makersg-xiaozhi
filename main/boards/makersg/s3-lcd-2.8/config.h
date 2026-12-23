#ifndef _BOARD_CONFIG_H_
#define _BOARD_CONFIG_H_

#include <driver/gpio.h>

#define AUDIO_INPUT_SAMPLE_RATE 24000
#define AUDIO_OUTPUT_SAMPLE_RATE 24000

#define AUDIO_I2S_GPIO_MCLK GPIO_NUM_4
#define AUDIO_I2S_GPIO_WS GPIO_NUM_7
#define AUDIO_I2S_GPIO_BCLK GPIO_NUM_5
#define AUDIO_I2S_GPIO_DIN GPIO_NUM_6
#define AUDIO_I2S_GPIO_DOUT GPIO_NUM_8

#define AUDIO_CODEC_PA_PIN GPIO_NUM_NC
#define AUDIO_CODEC_I2C_SCL_PIN GPIO_NUM_15
#define AUDIO_CODEC_I2C_SDA_PIN GPIO_NUM_16
#define AUDIO_CODEC_ES8311_ADDR ES8311_CODEC_DEFAULT_ADDR

// GPIO1 拉低用于使能板载音频功放
#define AUDIO_PA_ENABLE_PIN GPIO_NUM_1

// WS2812B, một bóng
#define BUILTIN_LED_GPIO GPIO_NUM_42
#define BOOT_BUTTON_GPIO GPIO_NUM_0
#define VOLUME_UP_BUTTON_GPIO GPIO_NUM_NC
#define VOLUME_DOWN_BUTTON_GPIO GPIO_NUM_NC

#define DISPLAY_SPI_SCK_PIN GPIO_NUM_12
#define DISPLAY_SPI_MOSI_PIN GPIO_NUM_11
#define DISPLAY_DC_PIN GPIO_NUM_46
#define DISPLAY_SPI_CS_PIN GPIO_NUM_10

/******横屏显示******/
#define DISPLAY_WIDTH 320
#define DISPLAY_HEIGHT 240
#define DISPLAY_MIRROR_X false
#define DISPLAY_MIRROR_Y true
#define DISPLAY_SWAP_XY true

/******竖屏显示（可选）******/
/*
#define DISPLAY_WIDTH   240
#define DISPLAY_HEIGHT  320
#define DISPLAY_MIRROR_X false
#define DISPLAY_MIRROR_Y false
#define DISPLAY_SWAP_XY false
*/

#define DISPLAY_OFFSET_X 0
#define DISPLAY_OFFSET_Y 0

#define DISPLAY_BACKLIGHT_PIN GPIO_NUM_45
#define DISPLAY_BACKLIGHT_OUTPUT_INVERT false

// FT6336G (chỉ có trên ES3C28P), chung I2C0 với ES8311, địa chỉ 0x38
#define TOUCH_RST_PIN GPIO_NUM_18
#define TOUCH_INT_PIN GPIO_NUM_17

// Cảm ứng trả toạ độ theo khung dọc 240x320 của tấm màn. Driver lật trục trước rồi mới đổi
// x với y, nên giới hạn và cờ lật tính theo khung dọc. Hai bộ số ứng với hai hướng màn ở trên:
//   ngang (SWAP_XY, MIRROR_Y): x = 319 - y_cảm_ứng, y = x_cảm_ứng
//   dọc (không đổi trục, không lật): giữ nguyên
#define TOUCH_RAW_X_MAX 239
#define TOUCH_RAW_Y_MAX 319
#define TOUCH_SWAP_XY DISPLAY_SWAP_XY
#define TOUCH_MIRROR_X DISPLAY_MIRROR_X
#define TOUCH_MIRROR_Y DISPLAY_MIRROR_Y

// IO9 = ADC1 kênh 8. Sơ đồ mạch LCDWIKI: BAT+ - R14 200K - BAT_ADC - R15 200K - GND
#define BATTERY_ADC_UNIT ADC_UNIT_1
#define BATTERY_ADC_CHANNEL ADC_CHANNEL_8
#define BATTERY_UPPER_RESISTOR 200000
#define BATTERY_LOWER_RESISTOR 200000

#endif  // _BOARD_CONFIG_H_
