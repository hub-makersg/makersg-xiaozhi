# Bản nháp đăng makersg.com/projects

Điền vào `/admin/noi-dung/maker`. Để trạng thái nháp tới khi chủ duyệt và repo có link công khai.

## Trang dự án

**Tên:** MakerSG Xiaozhi: trợ lý giọng nói tiếng Việt cho màn 2.8", 3.5", 4"

**Tóm tắt:** Firmware mã nguồn mở biến bo màn hình ESP32-S3 thành trợ lý giọng nói tiếng Việt. Dựng trên xiaozhi-esp32, giấy phép MIT. Đang phát triển, chưa có bản nạp.

**Giới thiệu:**

MakerSG đang làm một bản xiaozhi riêng cho cộng đồng, tập trung vào vài bo màn hình dễ mua và viết hướng dẫn bằng tiếng Việt.

Bo dự kiến hỗ trợ:

| Cỡ | Có cảm ứng | Không cảm ứng |
|---|---|---|
| 2.8" ESP32-S3 | ES3C28P | ES3N28P |
| 3.5" ESP32-S3 | ES3C35P | dùng bản tắt cảm ứng |
| 4.0" ESP32-S3 | ES3C40P | dùng bản tắt cảm ứng |

Nhóm bo ESP32-32E (E32R/E32N 2.8", 3.5", 4") không có mic trong bảng thông số của hãng. Chúng tôi đang xem có gắn mic ngoài được không rồi mới hứa hỗ trợ.

Dự án dùng mã của [78/xiaozhi-esp32](https://github.com/78/xiaozhi-esp32) và tham khảo [bản tiếng Việt của TienHuyIoT](https://github.com/TienHuyIoT/xiaozhi-esp32_vietnam). Cả hai theo giấy phép MIT. Cảm ơn các tác giả.

**Khó khăn & rủi ro:** Chưa bản nào được nạp thử lên bo thật. Đừng mua bo chỉ vì bài này trước khi có bài nhật ký ghi "đã chạy trên bo".

**Mã nguồn:** (điền khi repo lên GitHub)

## Nhật ký 1

**Tiêu đề:** Dựng nền chung trên xiaozhi 2.6.0

**Ngày:** 24/12/2026

**Nội dung:**

Chúng tôi tách một repo mới từ xiaozhi 2.6.0 thay vì sửa tiếp bản cũ 2.0.4. Bản gốc mới đã có mã cho cả ba cỡ màn, nên phần việc còn lại là hoàn thiện từng bo.

Ở bản gốc, bo 2.8" có tấm cảm ứng nhưng firmware chưa dùng tới. Đây là việc đầu tiên của nhánh 2.8".

**Mới:**
- Ba board MakerSG 2.8", 3.5", 4.0", mỗi board có bản cảm ứng và không cảm ứng
- Tài liệu phần cứng, cách build và ghi nguồn bằng tiếng Việt

**Việc tiếp theo:**
1. Hoàn thiện mã từng bo
2. Build và nạp thử trên bo thật: màn, cảm ứng, mic, loa
3. Đưa mã nguồn lên GitHub kèm file nạp
4. Viết hướng dẫn nạp cho người mới
