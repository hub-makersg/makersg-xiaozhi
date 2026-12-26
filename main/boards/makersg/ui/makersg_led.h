#pragma once

#include "application.h"
#include "led/single_led.h"

// Đèn cùng màu với màn hình: vàng khi nghe. Các trạng thái khác giữ như SingleLed: xanh dương khi
// khởi động, cài Wi-Fi và kết nối, xanh lá khi nói, tắt khi chờ.
class MakersgLed : public SingleLed {
public:
    using SingleLed::SingleLed;

    void OnStateChanged() override {
        auto& app = Application::GetInstance();
        const DeviceState state = app.GetDeviceState();
        if (state != kDeviceStateListening && state != kDeviceStateAudioTesting) {
            SingleLed::OnStateChanged();
            return;
        }
        if (app.IsVoiceDetected()) {
            SetColor(16, 7, 0);
        } else {
            SetColor(4, 2, 0);
        }
        TurnOn();
    }
};
