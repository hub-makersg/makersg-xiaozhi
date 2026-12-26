# MakerSG ESP32-S3 3.5"

Firmware cho bo LCDWIKI [ES3C35P và ES3C35P-NS](https://www.lcdwiki.com/3.5inch_ESP32-S3_Display) (NS là bản không kèm loa): ESP32-S3, 16 MB flash, 8 MB PSRAM, màn ST77922 320×480 qua QSPI, cảm ứng nằm trong ST77922, codec ES8311. Danh sách các bo khác: [PHAN-CUNG.md](../../../../docs/makersg/PHAN-CUNG.md).

| Bản | Dùng cho |
|---|---|
| `s3-lcd-3.5-touch` | ES3C35P, ES3C35P-NS còn cảm ứng |
| `s3-lcd-3.5` | Bo hỏng hoặc đã tháo tấm cảm ứng |

Trang sản phẩm LCDWIKI không bán bản S3 3.5" không cảm ứng. Sổ tay người dùng của hãng có ghi mã ES3N35P ở đầu trang nhưng không mô tả gì thêm.

Nếu cảm ứng không trả lời, bản `-touch` ghi cảnh báo trong log, bỏ qua cảm ứng rồi chạy tiếp.

Mã viết tiếp từ `main/boards/quandong/esp32-s3-qspi-3.5` (78/xiaozhi-esp32, MIT).

Giao diện dùng chung cho ba cỡ màn: [GIAO-DIEN.md](../../../../docs/makersg/GIAO-DIEN.md).

## Trạng thái

| Ngày | Bản | Kết quả |
|---|---|---|
| 24/12/2026 | mã khởi đầu | chưa build, chưa nạp lên bo |
| 24/12/2026 | cả hai bản, thêm LED, đo pin, cảm ứng lỗi không treo máy | chưa build (máy chưa có ESP-IDF 6), chưa nạp lên bo. Riêng file board biên dịch được bằng trình biên dịch của ESP-IDF 5.5.1, không có cảnh báo |
| 24/12/2026 | `s3-lcd-3.5-touch`, tiếng Việt | build được bằng ESP-IDF 6.1.1, không có cảnh báo biên dịch. `xiaozhi.bin` 2.766.864 byte, phân vùng ứng dụng còn trống 33%. Chưa nạp lên bo |
| 24/12/2026 | `s3-lcd-3.5`, tiếng Việt | build được bằng ESP-IDF 6.1.1, không có cảnh báo biên dịch. `xiaozhi.bin` 2.765.360 byte, phân vùng ứng dụng còn trống 33%. Chưa nạp lên bo |
| 26/12/2026 | `s3-lcd-3.5-touch`, `s3-lcd-3.5`, tiếng Việt, giao diện MakerSG (MakerSG, Đôi mắt), xoay màn bốn hướng | build được bằng ESP-IDF 6.1.1. `xiaozhi.bin` 3.219.376 và 3.217.920 byte, phân vùng ứng dụng còn trống 22%. Giao diện đã chạy thử trên máy tính. Chưa nạp lên bo. Bản này xoay màn bằng phần mềm và giảm bộ đệm vẽ từ 80 xuống 40 dòng, cần xem độ mượt trên bo |
| 26/12/2026 | `s3-lcd-3.5-touch`, `s3-lcd-3.5`, bản 2.6.0.1: thêm cập nhật qua Wi-Fi | build được bằng ESP-IDF 6.1.1. `xiaozhi.bin` 3.223.312 và 3.221.824 byte, phân vùng ứng dụng còn trống 22%. Chưa nạp lên bo. |

## Bảng chân

Đối chiếu ngày 24/12/2026 với trang sản phẩm và [sơ đồ mạch](https://www.lcdwiki.com/res/ES3C35P/ESP32-S3%E5%8E%9F%E7%90%86%E5%9B%BE.pdf) của LCDWIKI. Các chân firmware dùng đều khớp.

| Chân | Nối tới | Firmware |
|---|---|---|
| IO0 | Nút BOOT | bật/tắt trò chuyện; bấm lúc đang khởi động thì vào cài Wi-Fi |
| IO1 | Bật ampli, mức thấp là bật | có |
| IO10 / IO12 | Màn CS / CLK | có |
| IO11 / IO13 / IO14 / IO9 | Màn D0 / D1 / D2 / D3 | có |
| IO41 | Đèn nền, mức cao là sáng | có, chỉnh độ sáng |
| IO42 | Màn TE (chỉ có trên sơ đồ mạch) | chưa dùng |
| IO38 / IO39 | I2C SDA / SCL, chung cho ES8311, cảm ứng và cổng I2C ngoài | có |
| IO47 / IO48 | Cảm ứng INT / RST, mức thấp là tác động | chỉ bản `-touch`; INT đặt làm ngõ vào, chưa dùng ngắt |
| IO17 / IO18 / IO21 | I2S MCLK / BCLK / WS | có |
| IO15 | Tiếng ra loa: ESP32 → ES8311 | có |
| IO16 | Tiếng từ mic: ES8311 → ESP32 | có |
| IO40 | LED WS2812B, một bóng, nguồn 5 V | có |
| IO8 | Đo điện áp pin | có |
| IO5 / IO4 | Thẻ nhớ CLK / CMD | chưa dùng |
| IO6 / IO7 / IO2 / IO3 | Thẻ nhớ D0 / D1 / D2 / D3 | chưa dùng |
| IO45 / IO46 | Cổng mở rộng | để trống |
| IO43 / IO44 | UART TXD0 / RXD0 | cổng nối tiếp |
| IO19 / IO20 | USB D- / D+ | cổng Type-C |
| EN | Nút RESET, chung với chân reset của màn | |

## Màn: vì sao đảo màu là `true`

Repo gốc có hai board cho cùng bo này, đặt khác nhau:

| | `quandong/esp32-s3-qspi-3.5` | `lcdwiki-es3c35p` |
|---|---|---|
| Người viết | goodtft, 10/2026; PR ghi đã thử trên phần cứng | Eivs, 7/2026; PR không ghi có thử hay không |
| `DISPLAY_INVERT_COLOR` | `true` | `false` |
| LED | không khai báo | IO40 |
| Chuỗi khởi tạo | 63 lệnh, 9 lệnh có số khác | 63 lệnh |

**Đảo màu: chọn `true`.**

- Cả hai chuỗi khởi tạo đều gửi `0x21` (bật đảo màu).
- Bản đầu của `lcdwiki-es3c35p` (commit `ac3212d7`) khai `false` nhưng không hề gọi hàm đảo màu, nên màn vẫn ở trạng thái đảo.
- Commit sửa build cho IDF 6 (`38bc4f44`) thêm lời gọi hàm đó. Driver nhận `false` thì gửi `0x20`, tắt mất đảo màu.
- Vậy `false` là lỗi phát sinh khi sửa build, không phải kết quả thử trên bo.
- Bản xiaozhi 2.0.4 cũ của MakerSG cũng để `false`, và README của nó ghi là chưa kiểm trên bo.

**Chuỗi khởi tạo: chọn bản quandong.** Bản này mới hơn. Tác giả ghi số cũ trong chú thích bên cạnh số mới, và số cũ khớp với bản `lcdwiki-es3c35p`. Chín lệnh khác nhau là `0x70`, `0x86`, `0x90` đến `0x93`, `0x96`, `0x97`, `0xBA`. Không có tài liệu nào nói lý do đổi, nên phải nhìn trên bo thật. Bản MakerSG 2.0.4 dùng chuỗi cũ.

**Thứ tự màu: `RGB`.** Hai board gốc khai `BGR` nhưng không có tác dụng: chuỗi khởi tạo gửi `0x36 = 0x00` và driver (đã xem 2.0.2, 2.1.0 và 2.1.1; bản build dùng 2.1.1) lấy số này đè lên. Khai `RGB` cho khớp với thứ thực sự gửi tới màn. Log có dòng cảnh báo `The 36h command has been used` và `The 3Ah command has been used`, đây là chuyện bình thường.

ST77922 không đổi được trục X/Y, nên firmware chỉ chạy màn dọc.

## Cảm ứng

- I2C `0x55`, thanh ghi 16 bit, mỗi điểm 7 byte. Firmware hỏi vòng, không dùng ngắt.
- Lúc khởi động thử đọc 3 lần. Không được thì ghi `Touch disabled` và chạy tiếp.
- Đang chạy mà đọc lỗi 5 lần liền thì ghi cảnh báo và giãn còn 1 lần/giây, để không chiếm bus I2C chung với ES8311.
- Toạ độ dùng thẳng, không lật, giống hai board gốc.

## LED và pin

- LED2 là WS2812B ở IO40, dùng lớp `MakersgLed`: vàng khi nghe, xanh lá khi nói, xanh dương khi kết nối. LED chạy nguồn 5 V còn tín hiệu là 3,3 V, nên cần thử xem màu có ổn định không.
- Theo sơ đồ mạch, R14 = R15 = 100K, nên IO8 đọc một nửa điện áp pin. Sổ tay người dùng vẽ 200K/200K, tỉ lệ vẫn là nhân 2.
- Chân báo sạc của TP4054 không nối về ESP32. Trạng thái sạc là ước lượng từ chiều tăng giảm của điện áp, có thể chậm vài phút.
- Cắm USB mà không lắp pin thì số đo là điện áp của mạch sạc, không có ý nghĩa.

## Build

```
powershell -File scripts\makersg_build.ps1 -Board makersg/s3-lcd-3.5 -Name s3-lcd-3.5-touch
```

```
powershell -File scripts\makersg_build.ps1 -Board makersg/s3-lcd-3.5 -Name s3-lcd-3.5
```

Cần ESP-IDF 6.0.1 trở lên, xem [BUILD.md](../../../../docs/makersg/BUILD.md). File zip nằm trong `releases\`. Từ đánh thức mặc định là "Hi ESP".

## Nạp

1. Giải nén file zip, lấy `merged-binary.bin`.
2. Cắm cáp USB Type-C. Giữ BOOT, bấm RESET rồi thả BOOT để vào chế độ nạp.
3. Lệnh nạp ghi đè firmware đang có. Muốn giữ bản gốc thì sao lưu trước, thay `COM5` bằng cổng của máy bạn:

```
python -m esptool --chip esp32s3 --port COM5 read_flash 0x0 0x1000000 backup.bin
```

4. Nạp từ địa chỉ `0x0`:

```
python -m esptool --chip esp32s3 --port COM5 write_flash 0x0 merged-binary.bin
```

5. Bấm RESET. Lần đầu máy phát Wi-Fi để cài đặt.

## Cần thử trên bo thật

Chưa mục nào được thử. Thử xong thì ghi ngày, mã bo, bản và kết quả vào bảng trạng thái.

| Mục | Cách thử | Đạt khi |
|---|---|---|
| Đảo màu | Xem nền và chữ ở giao diện sáng rồi tối | trắng ra trắng, đen ra đen. Nếu ngược thì đổi `DISPLAY_INVERT_COLOR` |
| Thứ tự màu | Xem biểu tượng cảm xúc hoặc ảnh có màu đỏ và xanh dương | đỏ và xanh không đổi chỗ. Nếu đổi chỗ thì sửa lệnh `0x36` trong chuỗi khởi tạo từ `0x00` sang `0x08`; sửa `DISPLAY_RGB_ORDER` không có tác dụng |
| Chuỗi khởi tạo | Nhìn nền xám và chuyển màu; so với chuỗi của `lcdwiki-es3c35p` nếu thấy lạ | không nhấp nháy, không sọc, không ám màu |
| Vùng vẽ | Xem chữ chạy và mép màn | không vỡ hình, không lệch mép |
| Đèn nền | Nhờ trợ lý chỉnh độ sáng 10% rồi 100% | sáng tối theo, khởi động lại vẫn giữ mức |
| Cảm ứng nhận chip | Xem log của bản `-touch` | có dòng `Touch ready, max points` |
| Chiều cảm ứng | Chạm lần lượt 4 góc, xem dòng `Touch down x= y=` trong log | góc trên trái gần 0,0; góc dưới phải gần 319,479 |
| Nhả cảm ứng | Chạm rồi nhả nhiều lần, giữ lâu rồi nhả | mỗi lần chạm đúng một dòng `Touch down` |
| Cảm ứng hỏng | Chạy bản `-touch` trên bo hỏng cảm ứng | log có `Touch disabled`, máy chạy bình thường |
| Bản tắt cảm ứng | Nạp `s3-lcd-3.5` | màn, mic, loa chạy, log của board không nhắc tới cảm ứng |
| Mic | Nói cách 1 m | nhận đúng câu |
| Loa | Nghe trả lời ở âm lượng 50% và 100% (bo NS phải gắn thêm loa) | rõ, không rè |
| Vừa chạm vừa nghe | Chạm liên tục lúc máy đang nói | tiếng không ngắt, không có lỗi I2C |
| LED | Xem lúc cài Wi-Fi, đang nghe, đang nói | xanh dương, vàng, xanh lá; không chập chờn |
| Giao diện | Chạm khuôn mặt để nói, mở cài đặt, kéo âm lượng và độ sáng, đổi nền, đổi nhân vật | chạm đâu trúng đó; tắt mở máy còn nguyên lựa chọn; miệng và tay cử động đều |
| Pin | Đo điện áp pin bằng đồng hồ, so với IO8 nhân 2 | lệch không quá 0,1 V |
| Báo sạc | Cắm rồi rút USB khi có pin | biểu tượng đổi sau vài phút |
| Chạy lâu | Để 1 giờ có trò chuyện | không tự khởi động lại |
