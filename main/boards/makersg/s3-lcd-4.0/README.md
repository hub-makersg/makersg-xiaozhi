# MakerSG ESP32-S3 4.0"

Firmware cho bo LCDWIKI [ES3C40P](https://www.lcdwiki.com/4.0inch_ESP32-S3_Display): ESP32-S3, 16 MB flash, 8 MB PSRAM, màn ST7796S 320×480, cảm ứng FT6336U, codec ES8311. Danh sách các bo khác: [PHAN-CUNG.md](../../../../docs/makersg/PHAN-CUNG.md).

| Bản | Dùng cho |
|---|---|
| `s3-lcd-4.0-touch` | ES3C40P còn cảm ứng |
| `s3-lcd-4.0` | ES3C40P hỏng hoặc đã tháo tấm cảm ứng. LCDWIKI không bán bản S3 4.0" không cảm ứng |

Bản `-touch` nạp vào bo không có cảm ứng vẫn chạy: máy ghi một dòng cảnh báo trong log rồi bỏ qua cảm ứng.

Mã viết tiếp từ `main/boards/quandong/esp32-s3-spi-4.0` (78/xiaozhi-esp32, MIT).

Giao diện dùng chung cho ba cỡ màn: [GIAO-DIEN.md](../../../../docs/makersg/GIAO-DIEN.md).

## Trạng thái

| Ngày | Bản | Kết quả |
|---|---|---|
| 24/12/2026 | mã khởi đầu | chưa build, chưa nạp lên bo |
| 24/12/2026 | cả hai bản, thêm LED, đo pin, cảm ứng lỗi không treo máy | chưa build (máy chưa có ESP-IDF 6), chưa nạp lên bo. File board qua kiểm cú pháp bằng trình biên dịch của ESP-IDF 5.5.1 |
| 24/12/2026 | cả hai bản, commit `c1108dad`, tiếng Việt | build được bằng ESP-IDF 6.1.1, không có cảnh báo; phân vùng ứng dụng còn trống 33%. Chưa nạp lên bo |
| 26/12/2026 | `s3-lcd-4.0-touch`, `s3-lcd-4.0`, tiếng Việt, giao diện MakerSG (MakerSG, Đôi mắt), xoay màn bốn hướng | build được bằng ESP-IDF 6.1.1. `xiaozhi.bin` 3.207.488 và 3.198.576 byte, phân vùng ứng dụng còn trống 22%. Giao diện đã chạy thử trên máy tính. Bản cảm ứng đã nạp lên bo ES3C40P: khởi động được, nhận chip cảm ứng và ES8311, phát Wi-Fi cài đặt. Người dùng xác nhận hình và cảm ứng đúng ở cả bốn hướng xoay. Đã nối Wi-Fi, kích hoạt và trả lời bằng tiếng Việt |
| 26/12/2026 | `s3-lcd-4.0-touch`, `s3-lcd-4.0`, bản 2.6.0.1: thêm cập nhật qua Wi-Fi | build được bằng ESP-IDF 6.1.1. `xiaozhi.bin` 3.211.424 và 3.202.464 byte, phân vùng ứng dụng còn trống 22%. Cập nhật qua Wi-Fi từ makersg.com chạy trọn vòng trên bo ES3C40P: tải 3,2 MB trong khoảng 95 giây, tự khởi động lại, giữ Wi-Fi và kích hoạt. Lần thử dùng một bản ghi số 2.6.0.0 để có bản mới mà cập nhật. |

## Bảng chân

Đối chiếu ngày 24/12/2026 với trang sản phẩm và [sơ đồ mạch](https://www.lcdwiki.com/res/ES3C40P/4.0inch_ESP32-S3_Display_Schematic.pdf) của LCDWIKI. Các chân firmware dùng đều khớp.

| Chân | Nối tới | Firmware |
|---|---|---|
| IO0 | Nút BOOT | bật/tắt trò chuyện; bấm lúc đang khởi động thì vào cài Wi-Fi |
| IO1 | Bật ampli, mức thấp là bật | kéo thấp từ lúc khởi động |
| IO4 / IO5 / IO7 | I2S MCLK / BCLK / WS | có |
| IO6 | Tiếng từ mic: ES8311 → ESP32 | có |
| IO8 | Tiếng ra loa: ESP32 → ES8311 | có |
| IO9 | Đo điện áp pin | có |
| IO10 / IO46 | Màn CS / DC | có |
| IO11 / IO12 / IO13 | Màn MOSI / SCK / MISO | có |
| IO45 | Đèn nền, mức cao là sáng | có, chỉnh độ sáng |
| IO15 / IO16 | I2C SCL / SDA, chung cho ES8311, FT6336U và cổng I2C ngoài | có |
| IO17 / IO18 | Cảm ứng INT / RST | chỉ bản `-touch` |
| IO42 | LED WS2812B, một bóng | có |
| IO38 / IO40 | Thẻ nhớ CLK / CMD | chưa dùng |
| IO39 / IO41 / IO48 / IO47 | Thẻ nhớ D0 / D1 / D2 / D3 | chưa dùng |
| IO2 / IO3 / IO14 / IO21 | Cổng mở rộng | để trống |
| IO43 / IO44 | UART TXD0 / RXD0 | cổng nối tiếp |
| IO19 / IO20 | USB D- / D+ | cổng Type-C |
| EN | Nút RESET, chung với chân reset của màn | |

Trang LCDWIKI ghi IO6 là "data out" và IO8 là "data in". Đó là tên tính từ phía ES8311: trên sơ đồ, IO6 nối chân ASDOUT, IO8 nối chân DSDIN. Vì vậy `config.h` đặt DIN là IO6 và DOUT là IO8.

## Cảm ứng

- Chip FT6336U, địa chỉ I2C `0x38`. Datasheet ghi cần 300 ms sau reset mới bắt đầu báo điểm chạm, còn driver chỉ chờ 10 ms. Mã board tự reset và chờ đủ, nên bản `-touch` khởi động lâu hơn khoảng 0,3 giây.
- **Chiều cảm ứng đã thử đúng trên bo ngày 26/12/2026.** `DISPLAY_MIRROR_X=true` khớp với lệnh `0x36 = 0x48` trong mã khởi tạo màn của hãng. Lệnh này chỉ đổi chiều quét của màn, không đổi toạ độ cảm ứng, nên cảm ứng giữ nguyên không lật, giống board gốc. Tài liệu LCDWIKI không ghi chiều toạ độ. Nếu chạm bị ngược, sửa `TOUCH_MIRROR_X`, `TOUCH_MIRROR_Y` hoặc `TOUCH_SWAP_XY` trong `config.h`.

## Pin

- Theo sơ đồ mạch, R14 = R15 = 100K, nên IO9 đọc một nửa điện áp pin.
- Chân báo sạc của TP4054 không nối về ESP32. Trạng thái sạc là ước lượng từ chiều tăng giảm của điện áp, có thể chậm vài phút.
- Cắm USB mà không lắp pin thì số đo là điện áp của mạch sạc, không có ý nghĩa.

## Build

Máy xưởng: môi trường ESP-IDF 6.1 cài bằng Python 3.11, còn `python` mặc định là bản khác. Đặt lại đường dẫn trong cùng cửa sổ PowerShell trước khi build:

```
$env:PATH = "C:\Espressif\tools\idf-python\3.11.2;$env:PATH"
```

```
powershell -File scripts\makersg_build.ps1 -Board makersg/s3-lcd-4.0 -Name s3-lcd-4.0-touch
```

```
powershell -File scripts\makersg_build.ps1 -Board makersg/s3-lcd-4.0 -Name s3-lcd-4.0
```

Cần ESP-IDF 6.0.1 trở lên, xem [BUILD.md](../../../../docs/makersg/BUILD.md). File zip nằm trong `releases\`.

## Nạp

1. Giải nén file zip, lấy `merged-binary.bin`.
2. Giữ BOOT, bấm RESET rồi thả BOOT để vào chế độ nạp. Cắm cáp USB Type-C.
3. Nạp từ địa chỉ `0x0`, thay `COM5` bằng cổng của máy bạn:

```
python -m esptool --chip esp32s3 --port COM5 write_flash 0x0 merged-binary.bin
```

4. Bấm RESET. Lần đầu máy phát Wi-Fi để cài đặt.

Nạp `merged-binary.bin` ghi đè firmware đang có trên bo. Muốn giữ bản gốc thì sao lưu trước:

```
python -m esptool --chip esp32s3 --port COM5 read_flash 0x0 0x1000000 backup.bin
```

## Cần thử trên bo thật

Ngày 26/12/2026 đạt các mục "Màn", "Cảm ứng nhận chip" và "Chiều cảm ứng" (bản `-touch`; người dùng xem và chạm thử ở cả bốn hướng, không đo toạ độ). Các mục còn lại chưa thử đủ. Thử xong thì ghi ngày, bản và kết quả vào bảng trạng thái.

| Mục | Cách thử | Đạt khi |
|---|---|---|
| Màn | Khởi động, xem chữ và biểu tượng | chữ không bị lật, màu đúng, không lệch mép |
| Đèn nền | Nhờ trợ lý chỉnh độ sáng 10% rồi 100% | sáng tối theo, khởi động lại vẫn giữ mức |
| Cảm ứng nhận chip | Xem log của bản `-touch` | có dòng `Touch controller FT6336U ready` |
| Chiều cảm ứng | Chạm lần lượt 4 góc, xem toạ độ LVGL nhận được (cần thêm log tạm) | góc trên trái gần 0,0; góc dưới phải gần 319,479 |
| Nhả cảm ứng | Chạm rồi nhả nhiều lần, giữ lâu rồi nhả | không bị kẹt ở trạng thái đang chạm |
| Thiếu cảm ứng | Rút cáp cảm ứng, chạy bản `-touch` | log có `continuing without touch`, máy chạy bình thường |
| Bản tắt cảm ứng | Nạp `s3-lcd-4.0` | màn, mic, loa chạy, log không nhắc tới cảm ứng |
| Từ đánh thức | Gọi "Hi ESP" (mặc định của bản tiếng Việt) | máy chuyển sang nghe |
| Mic | Nói cách 1 m | nhận đúng câu |
| Loa | Nghe trả lời ở âm lượng 50% và 100% | rõ, không rè; để ý tiếng xì lúc im lặng vì ampli luôn bật |
| LED | Xem lúc cài Wi-Fi, đang nghe, đang nói | xanh dương, vàng, xanh lá |
| Giao diện | Chạm khuôn mặt để nói, mở cài đặt, kéo âm lượng và độ sáng, đổi nền, đổi nhân vật | chạm đâu trúng đó; tắt mở máy còn nguyên lựa chọn; miệng và tay cử động đều |
| Pin | Đo điện áp pin bằng đồng hồ, so với IO9 nhân 2 | lệch không quá 0,1 V |
| Báo sạc | Cắm rồi rút USB khi có pin | biểu tượng đổi sau vài phút |
| Chạy lâu | Để 1 giờ có trò chuyện | không tự khởi động lại |
