# MakerSG Xiaozhi

Firmware mã nguồn mở biến bo màn hình ESP32-S3 2.8", 3.5" và 4.0" thành trợ lý giọng nói tiếng Việt. MakerSG phát triển cho cộng đồng tự lắp Box AI, dựa trên dự án [xiaozhi-esp32](https://github.com/78/xiaozhi-esp32) 2.6.0.

*Open-source Vietnamese voice assistant firmware for ESP32-S3 display boards, based on xiaozhi-esp32. The original README is in [README_xiaozhi.md](README_xiaozhi.md).*

[Tự lắp Box AI](docs/makersg/TU-LAP-BOX.md) · [Cửa hàng](https://makersg.com/store) · [Nhật ký dự án](https://makersg.com/projects/makersg-xiaozhi-tro-ly-giong-noi-tieng-viet-cho-man-2-8-3-5-0926d) · [Báo lỗi](https://github.com/hub-makersg/makersg-xiaozhi/issues)

> **Trạng thái ngày 25/12/2026:** mã của cả ba cỡ đã build được, **chưa bản nào thử trên bo thật**. Chưa có file nạp sẵn, muốn dùng ngay thì bạn tự build. Hãy sao lưu firmware gốc trước khi nạp.

## Tự lắp một chiếc Box AI

1. **Vỏ:** mua [vỏ 2.8" Slim](https://makersg.com/store/3) hoặc [vỏ 2.8" pin 18650](https://makersg.com/store/4) của MakerSG. Bản Slim có [file STL để tự in](https://makersg.com/project/8).
2. **Linh kiện:** bo ES3C28P, pin, loa, công tắc và vít. Các món này không kèm theo vỏ.
3. **Firmware:** build và nạp bản đúng với bo.

Danh sách linh kiện, bảng chọn vỏ và lưu ý về pin: [Tự lắp Box AI](docs/makersg/TU-LAP-BOX.md).

Bạn được sửa mã, đổi giao diện, làm máy riêng và bán lại. Điều kiện nằm ở mục [Giấy phép](#giấy-phép).

## Bo hỗ trợ

| Cỡ | Mã bo | Bản có cảm ứng | Bản không cảm ứng | Vỏ MakerSG |
|---|---|---|---|---|
| [2.8"](main/boards/makersg/s3-lcd-2.8/README.md) | ES3C28P, ES3N28P | `s3-lcd-2.8-touch` | `s3-lcd-2.8` | đang bán |
| [3.5"](main/boards/makersg/s3-lcd-3.5/README.md) | ES3C35P, ES3C35P-NS | `s3-lcd-3.5-touch` | `s3-lcd-3.5` | chưa bán |
| [4.0"](main/boards/makersg/s3-lcd-4.0/README.md) | ES3C40P | `s3-lcd-4.0-touch` | `s3-lcd-4.0` | chưa bán |

Các bo trên đều có ESP32-S3, 16 MB flash, 8 MB PSRAM và mic. Bảng chân và danh sách cần thử nằm trong README của từng bo. Bo ESP32-32E đang được nghiên cứu, chưa hỗ trợ. Xem thêm [PHAN-CUNG.md](docs/makersg/PHAN-CUNG.md).

## Tính năng

- Giao diện và giọng thông báo tiếng Việt.
- Đánh thức bằng giọng nói hoặc nút BOOT. Bo 2.8" có cảm ứng còn chạm màn để nói.
- LED báo trạng thái, đo pin, chỉnh độ sáng màn.
- Cảm ứng hỏng hoặc đã tháo thì máy bỏ qua và chạy tiếp.
- Điều khiển thiết bị qua [MCP](docs/mcp-usage.md), kế thừa từ dự án gốc.

## Build

Cần ESP-IDF 6.0.1 trở lên, khuyên dùng nhánh `release/v6.1`. ESP-IDF 5.x không build được.

```
git clone https://github.com/hub-makersg/makersg-xiaozhi.git
```

```
python scripts/build.py makersg/s3-lcd-2.8 --name s3-lcd-2.8-touch --language vi-VN --zip
```

File zip nằm trong `releases/`. Đổi tên bo và tên bản theo bảng ở trên. Cách build trên Windows: [BUILD.md](docs/makersg/BUILD.md).

## Nạp firmware

Thay `COM5` bằng cổng của máy bạn.

1. Giữ BOOT, bấm RESET rồi thả BOOT để vào chế độ nạp.
2. Sao lưu firmware gốc:

```
python -m esptool --chip esp32s3 --port COM5 read_flash 0x0 0x1000000 backup.bin
```

3. Giải nén zip, làm lại bước 1 nếu bo đã tự khởi động lại, rồi nạp `merged-binary.bin` từ địa chỉ `0x0`. Bước này ghi đè firmware đang có trên bo:

```
python -m esptool --chip esp32s3 --port COM5 write_flash 0x0 merged-binary.bin
```

4. Bấm RESET. Lần đầu máy phát Wi-Fi để bạn cài đặt mạng.

## Máy chủ AI và dữ liệu giọng nói

Firmware mặc định kết nối dịch vụ [xiaozhi.me](https://xiaozhi.me) của dự án gốc. Tiếng nói của bạn được gửi tới đó để xử lý. Dịch vụ này không thuộc MakerSG và có điều khoản riêng; README gốc ghi miễn phí cho người dùng cá nhân. Nếu bạn bán máy, hãy tự kiểm tra điều khoản dùng cho kinh doanh.

Muốn tự quản dữ liệu thì chạy máy chủ riêng, ví dụ [xiaozhi-esp32-server](https://github.com/xinnan-tech/xiaozhi-esp32-server), rồi đổi địa chỉ OTA trong menu cấu hình khi build.

## Giấy phép

Firmware này dựa trên xiaozhi-esp32 của Shenzhen Xinzhi Future Technology và các cộng tác viên, giấy phép MIT. Phần MakerSG viết thêm thuộc bản quyền MakerSG, cũng phát hành theo MIT. Xem [LICENSE](LICENSE).

| Bạn muốn | Điều kiện |
|---|---|
| Dùng, sửa, chia sẻ, bán máy đã nạp firmware | Kèm `LICENSE`, `NOTICE.md` và giấy phép thư viện. Giữ nguyên mọi dòng bản quyền |
| Đặt tên sản phẩm của bạn | Dùng tên riêng. MIT không cấp quyền dùng tên và logo MakerSG hay xiaozhi |
| Dùng mã của bo hãng khác trong repo | Xem [NOTICE.md](NOTICE.md) trước. Vài bo có file GPL, không theo MIT |

Giấy phép MIT ở đây chỉ áp dụng cho firmware, không áp dụng cho thiết kế vỏ và file STL trên makersg.com.

## Đóng góp

- **Đã thử trên bo thật?** Mở [issue](https://github.com/hub-makersg/makersg-xiaozhi/issues), ghi mã bo, tên bản, phần nào chạy, phần nào lỗi. Đây là thứ dự án cần nhất lúc này.
- **Sửa bo MakerSG:** gửi pull request vào repo này. Mã bạn gửi được phát hành theo MIT.
- **Sửa phần lõi dùng chung:** nên gửi về [dự án gốc](https://github.com/78/xiaozhi-esp32) để mọi người cùng dùng.

## Cảm ơn

- [78/xiaozhi-esp32](https://github.com/78/xiaozhi-esp32): toàn bộ firmware gốc.
- [TienHuyIoT/xiaozhi-esp32_vietnam](https://github.com/TienHuyIoT/xiaozhi-esp32_vietnam): bản tiếng Việt để tham khảo.
- [LCDWIKI](https://www.lcdwiki.com/Main_Page#ESP32_Display_Module): thông số và sơ đồ bo.
