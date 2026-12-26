# Nạp và cập nhật firmware

## Nạp lần đầu bằng trình duyệt

Mở [makersg.com/project/10](https://makersg.com/project/10) bằng Chrome hoặc Edge trên máy tính và làm theo từng bước trên trang: chọn cỡ màn, cắm cáp USB-C, chọn cách nạp, bấm nạp. Trang có đủ bản cho bo 2.8", 3.5" và 4.0". Không dùng được trình duyệt thì nạp bằng `esptool`, xem README của từng bo.

- **Cài mới** xoá sạch bo, dùng cho lần đầu.
- **Cập nhật** giữ Wi-Fi, kích hoạt và cài đặt.

## Cập nhật qua Wi-Fi

Từ bản 2.6.0.1, máy hỏi MakerSG mỗi ngày một lần xem có bản mới không. Có thì nút cài đặt hiện một chấm vàng. Vào Cài đặt, bấm **Cập nhật**, đọc phần có gì mới rồi bấm **Cập nhật** lần nữa. Máy tải khoảng 3 MB rồi tự khởi động lại, Wi-Fi và cài đặt vẫn còn.

- Máy không bao giờ tự cài. Pin từ 15% trở xuống mà không cắm sạc thì máy không cho cập nhật.
- Máy không gửi mã máy hay thông tin nào của bạn. Nó chỉ đọc một file công khai theo tên bản build, và máy chủ thấy địa chỉ mạng như khi bạn mở một trang web.
- Bản không cảm ứng: bảo trợ lý "cập nhật firmware".
- Bản mới không khởi động được thì máy tự quay về bản cũ.

## Khi bạn tự build

Bấm cập nhật là thay firmware của bạn bằng bản của MakerSG. Muốn tắt hẳn, đặt trong `sdkconfig`:

```
CONFIG_MAKERSG_UPDATE_URL=""
```

Muốn dùng máy chủ của bạn, đổi địa chỉ này rồi dựng thư mục phát hành bằng `scripts/makersg_ota.py` (sửa `BASE_URL` ở đầu file). Máy đọc `<địa chỉ>/ota/<bản>.json` và chỉ nhận firmware nằm dưới cùng địa chỉ đó.

## Số phiên bản

Ba số đầu theo xiaozhi-esp32, số cuối là lần phát hành của MakerSG. Ví dụ 2.6.0.1 là bản MakerSG thứ nhất dựa trên xiaozhi 2.6.0. Đổi ở `PROJECT_VER` trong `CMakeLists.txt`.
