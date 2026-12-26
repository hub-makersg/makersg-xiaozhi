#ifndef _BOARD_CONFIG_H_
#define _BOARD_CONFIG_H_

#include <driver/gpio.h>
#include <driver/spi_master.h>
#include <hal/adc_types.h>

#define AUDIO_INPUT_SAMPLE_RATE 24000
#define AUDIO_OUTPUT_SAMPLE_RATE 24000

#define AUDIO_I2S_GPIO_MCLK GPIO_NUM_17
#define AUDIO_I2S_GPIO_WS GPIO_NUM_21
#define AUDIO_I2S_GPIO_BCLK GPIO_NUM_18
#define AUDIO_I2S_GPIO_DIN GPIO_NUM_16
#define AUDIO_I2S_GPIO_DOUT GPIO_NUM_15

// IO1 mức thấp là bật ampli (pa_inverted = true trong .cc)
#define AUDIO_CODEC_PA_PIN GPIO_NUM_1
#define AUDIO_CODEC_I2C_SCL_PIN GPIO_NUM_39
#define AUDIO_CODEC_I2C_SDA_PIN GPIO_NUM_38
#define AUDIO_CODEC_ES8311_ADDR ES8311_CODEC_DEFAULT_ADDR

// WS2812B (LED2)
#define BUILTIN_LED_GPIO GPIO_NUM_40
#define BOOT_BUTTON_GPIO GPIO_NUM_0
#define VOLUME_UP_BUTTON_GPIO GPIO_NUM_NC
#define VOLUME_DOWN_BUTTON_GPIO GPIO_NUM_NC

// Pin: IO8 = ADC1 kênh 7, cầu chia R14/R15 = 100K/100K (điện áp pin = 2 x điện áp đọc)
#define BATTERY_ADC_UNIT ADC_UNIT_1
#define BATTERY_ADC_CHANNEL ADC_CHANNEL_7
#define BATTERY_UPPER_RESISTOR 100000
#define BATTERY_LOWER_RESISTOR 100000

// ST77922 qua QSPI, không có chân DC. Chân reset màn nối chung EN nên để NC.
#define DISPLAY_CS_PIN GPIO_NUM_10
#define DISPLAY_CLK_PIN GPIO_NUM_12
#define DISPLAY_DATA0_PIN GPIO_NUM_11
#define DISPLAY_DATA1_PIN GPIO_NUM_13
#define DISPLAY_DATA2_PIN GPIO_NUM_14
#define DISPLAY_DATA3_PIN GPIO_NUM_9
#define DISPLAY_RST_PIN GPIO_NUM_NC

#define DISPLAY_BACKLIGHT_PIN GPIO_NUM_41
#define DISPLAY_BACKLIGHT_OUTPUT_INVERT false

#define DISPLAY_WIDTH 320
#define DISPLAY_HEIGHT 480
#define DISPLAY_MIRROR_X false
#define DISPLAY_MIRROR_Y false
#define DISPLAY_SWAP_XY false
// Chuỗi khởi tạo ghi 0x36=0x00 đè lên giá trị này, nên khai RGB cho khớp với thực tế.
#define DISPLAY_RGB_ORDER LCD_RGB_ELEMENT_ORDER_RGB
// Phải là true: false sẽ gửi 0x20, tắt mất 0x21 trong chuỗi khởi tạo. Xem README.
#define DISPLAY_INVERT_COLOR true

#define DISPLAY_OFFSET_X 0
#define DISPLAY_OFFSET_Y 0

// Hai bộ đệm cỡ này nằm trong RAM trong: một để vẽ, một để xoay màn.
#define DISPLAY_BUFFER_LINES 40
#define DISPLAY_BUFFER_SIZE (DISPLAY_WIDTH * DISPLAY_BUFFER_LINES)

// Cảm ứng trong ST77922, chung bus I2C với ES8311 và giắc I2C mở rộng
#define TOUCH_I2C_ADDR 0x55
#define TOUCH_RST_PIN GPIO_NUM_48
#define TOUCH_INT_PIN GPIO_NUM_47

#endif  // _BOARD_CONFIG_H_
