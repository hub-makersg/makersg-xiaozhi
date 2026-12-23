// Phần cấu hình I2S của mic viết theo main/audio/codecs/no_audio_codec.cc
// (78/xiaozhi-esp32, MIT, (c) 2025 Shenzhen Xinzhi Future Technology Co., Ltd.
// và Project Contributors).
#include "pdm_speaker_codec.h"

#include <driver/i2s_pdm.h>
#include <driver/i2s_std.h>
#include <esp_log.h>
#include <freertos/task.h>
#include <algorithm>

#define TAG "PdmSpeakerCodec"

PdmSpeakerCodec::PdmSpeakerCodec(int input_sample_rate, int output_sample_rate, gpio_num_t spk_pdm,
                                 gpio_num_t spk_enable, gpio_num_t mic_sck, gpio_num_t mic_ws,
                                 gpio_num_t mic_din)
    : spk_enable_(spk_enable) {
    duplex_ = false;
    input_sample_rate_ = input_sample_rate;
    output_sample_rate_ = output_sample_rate;

    // Tắt ampli trước khi chân PDM bắt đầu chạy
    gpio_set_level(spk_enable_, 1);
    gpio_config_t enable_config = {};
    enable_config.pin_bit_mask = 1ULL << spk_enable_;
    enable_config.mode = GPIO_MODE_OUTPUT;
    ESP_ERROR_CHECK(gpio_config(&enable_config));

    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(XIAOZHI_I2S_PORT(0), I2S_ROLE_MASTER);
    chan_cfg.dma_desc_num = AUDIO_CODEC_DMA_DESC_NUM;
    chan_cfg.dma_frame_num = AUDIO_CODEC_DMA_FRAME_NUM;
    chan_cfg.auto_clear_after_cb = true;
    ESP_ERROR_CHECK(i2s_new_channel(&chan_cfg, &tx_handle_, nullptr));

    // Stereo với hai kênh giống nhau: ở chế độ mono 16 bit, ESP32 đảo thứ tự từng cặp mẫu.
    i2s_pdm_tx_config_t pdm_cfg = {
        .clk_cfg = I2S_PDM_TX_CLK_DEFAULT_CONFIG((uint32_t)output_sample_rate_),
        .slot_cfg =
            I2S_PDM_TX_SLOT_PCM_FMT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg =
            {
                .clk = I2S_GPIO_UNUSED,
                .dout = spk_pdm,
                .invert_flags =
                    {
                        .clk_inv = false,
                    },
            },
    };
    ESP_ERROR_CHECK(i2s_channel_init_pdm_tx_mode(tx_handle_, &pdm_cfg));

    chan_cfg.id = XIAOZHI_I2S_PORT(1);
    ESP_ERROR_CHECK(i2s_new_channel(&chan_cfg, nullptr, &rx_handle_));

    i2s_std_config_t mic_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG((uint32_t)input_sample_rate_),
        .slot_cfg =
            I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO),
        .gpio_cfg =
            {
                .mclk = I2S_GPIO_UNUSED,
                .bclk = mic_sck,
                .ws = mic_ws,
                .dout = I2S_GPIO_UNUSED,
                .din = mic_din,
                .invert_flags =
                    {
                        .mclk_inv = false,
                        .bclk_inv = false,
                        .ws_inv = false,
                    },
            },
    };
    ESP_ERROR_CHECK(i2s_channel_init_std_mode(rx_handle_, &mic_cfg));
    ESP_LOGI(TAG, "PDM speaker on GPIO %d, I2S mic on GPIO %d/%d/%d", spk_pdm, mic_sck, mic_ws,
             mic_din);
}

void PdmSpeakerCodec::EnableOutput(bool enable) {
    if (enable == output_enabled_) {
        return;
    }
    if (enable) {
        NoAudioCodec::EnableOutput(true);
        // Chờ điện áp trung bình ở ngõ vào ampli ổn định rồi mới bật, để bớt tiếng "bụp"
        vTaskDelay(pdMS_TO_TICKS(20));
        gpio_set_level(spk_enable_, 0);
    } else {
        gpio_set_level(spk_enable_, 1);
        NoAudioCodec::EnableOutput(false);
    }
}

int PdmSpeakerCodec::Write(const int16_t* data, int samples) {
    std::lock_guard<std::mutex> lock(data_if_mutex_);

    // Cùng đường cong âm lượng với NoAudioCodec: (volume / 100)^2, 65536 là giữ nguyên
    const int32_t volume_factor = output_volume_ * output_volume_ * 65536 / 10000;
    int written = 0;
    while (written < samples) {
        const int frames = std::min(samples - written, kChunkFrames);
        for (int i = 0; i < frames; i++) {
            const int16_t value = (data[written + i] * volume_factor) >> 16;
            chunk_[2 * i] = value;
            chunk_[2 * i + 1] = value;
        }
        size_t bytes_written = 0;
        esp_err_t err = i2s_channel_write(tx_handle_, chunk_, frames * 2 * sizeof(int16_t),
                                          &bytes_written, portMAX_DELAY);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Speaker write failed: %s", esp_err_to_name(err));
            break;
        }
        written += frames;
    }
    return written;
}
