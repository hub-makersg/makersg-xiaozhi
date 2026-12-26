#pragma once

#include <charconv>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

// Hỏi MakerSG xem có firmware mới không. Chỉ đọc một file công khai theo tên bản build, không gửi mã máy.
// Máy chỉ cập nhật khi người dùng đồng ý. Việc tải và ghi flash dùng lại Application::UpgradeFirmware.
namespace makersg_update {

struct Release {
    std::string version;
    std::string url;
    size_t size = 0;    // số byte, để biết đã tải đủ
    std::string notes;  // có gì mới, một hai câu
};

// nullopt: không hỏi được hoặc trả lời sai dạng.
std::optional<Release> Fetch(bool vietnamese);

// Chạy việc có mạng trong tác vụ riêng, không giữ tác vụ chính và LVGL.
void RunTask(std::function<void()> work);

// So từng số của "2.6.0.1". Chuỗi sai dạng thì coi như không mới, để không bao giờ cập nhật nhầm.
inline bool IsNewer(std::string_view offered, std::string_view current) {
    const auto next = [](std::string_view& s, int& out) {
        const size_t dot = s.find('.');
        const std::string_view part = s.substr(0, dot);
        const auto [end, error] = std::from_chars(part.data(), part.data() + part.size(), out);
        s = dot == std::string_view::npos ? std::string_view() : s.substr(dot + 1);
        return !part.empty() && error == std::errc() && end == part.data() + part.size() && out >= 0;
    };
    if (offered.empty() || current.empty()) {
        return false;
    }
    int order = 0;
    while (!offered.empty() || !current.empty()) {
        int a = 0, b = 0;
        if ((!offered.empty() && !next(offered, a)) || (!current.empty() && !next(current, b))) {
            return false;
        }
        if (order == 0) {
            order = a - b;
        }
    }
    return order > 0;
}

}  // namespace makersg_update
