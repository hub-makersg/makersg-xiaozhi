#ifndef _MAKERSG_PDM_SPEAKER_CODEC_H_
#define _MAKERSG_PDM_SPEAKER_CODEC_H_

#include "codecs/no_audio_codec.h"

// Mic I2S chuẩn trên I2S1, loa phát PDM trên I2S0 (ESP32 chỉ có bộ đổi PCM sang PDM ở I2S0).
// Phần đọc mic dùng lại NoAudioCodec.
class PdmSpeakerCodec : public NoAudioCodec {
public:
    // spk_enable: chân bật ampli, mức thấp là bật
    PdmSpeakerCodec(int input_sample_rate, int output_sample_rate, gpio_num_t spk_pdm,
                    gpio_num_t spk_enable, gpio_num_t mic_sck, gpio_num_t mic_ws,
                    gpio_num_t mic_din);

    void EnableOutput(bool enable) override;

private:
    static constexpr int kChunkFrames = 120;

    gpio_num_t spk_enable_;
    // Đặt trong đối tượng vì ngăn xếp của tác vụ audio_output chỉ có 2 KB.
    int16_t chunk_[kChunkFrames * 2];

    int Write(const int16_t* data, int samples) override;
};

#endif  // _MAKERSG_PDM_SPEAKER_CODEC_H_
