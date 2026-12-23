# MakerSG ESP32-S3 2.8"

Firmware cho hai bo LCDWIKI 2.8" ([trang hãng](https://www.lcdwiki.com/2.8inch_ESP32-S3_Display)). Hai bo chung sơ đồ mạch, chỉ khác tấm cảm ứng.

| Mã bo | Cảm ứng | Bản firmware |
|---|---|---|
| ES3C28P | FT6336G | `s3-lcd-2.8-touch` |
| ES3N28P | không | `s3-lcd-2.8` |

ESP32-S3, flash 16 MB, PSRAM 8 MB, màn IPS ILI9341V 240×320 đặt ngang thành 320×240.

Mã viết tiếp từ `main/boards/quandong/esp32-s3-spi-2.8`. Phần chạm để nói lấy từ `main/boards/guition/jc4827w543`.

## Cách dùng

- **Nút BOOT:** bấm để bắt đầu hoặc dừng trò chuyện. Bấm lúc máy đang khởi động để vào cài đặt Wi-Fi.
- **Chạm màn (bản touch):** chạm chỗ nào cũng được, tác dụng như nút BOOT khi máy đã chạy. Kéo để cuộn tin nhắn thì không tính là chạm.
- **LED:** xanh dương nháy khi khởi động hoặc cài Wi-Fi, đỏ khi đang nghe, xanh lá khi đang nói, tắt khi rảnh.
- **Pin:** biểu tượng pin ở thanh trạng thái, pin yếu thì có thông báo và tiếng kêu.

Nạp nhầm bản touch lên ES3N28P thì máy ghi cảnh báo `No FT6336G at 0x38` rồi chạy tiếp, không treo.

## Bảng chân

Đối chiếu ngày 24/12/2026 với bảng chân trên trang hãng và sơ đồ mạch `2.8inch_ESP32-S3_Display_Schematic.pdf`. Chưa đo trên bo thật.

| Chân | Nối với | Firmware |
|---|---|---|
| IO0 | Nút BOOT | dùng |
| IO1 | Bật ampli, mức thấp là bật | kéo xuống thấp từ lúc khởi động, không tắt |
| IO4 | I2S MCLK | dùng |
| IO5 | I2S BCLK | dùng |
| IO6 | I2S dữ liệu vào (mic, từ ES8311) | dùng |
| IO7 | I2S WS (LRCK) | dùng |
| IO8 | I2S dữ liệu ra (loa, tới ES8311) | dùng |
| IO9 | Đo pin, ADC1 kênh 8 | dùng |
| IO10 | Màn CS | dùng |
| IO11 | Màn MOSI | dùng |
| IO12 | Màn SCK | dùng |
| IO13 | Màn MISO | không dùng, chỉ ghi ra màn |
| IO15 | I2C SCL: ES8311, cảm ứng, cổng I2C ngoài | dùng |
| IO16 | I2C SDA: như trên | dùng |
| IO17 | Cảm ứng INT, mức thấp khi chạm | bản touch |
| IO18 | Cảm ứng RST, mức thấp là reset | bản touch |
| IO42 | LED WS2812B, một bóng | dùng |
| IO45 | Đèn nền, mức cao là sáng | dùng (PWM) |
| IO46 | Màn DC | dùng |
| IO2, IO3, IO14, IO21 | Cổng mở rộng | để trống |
| IO38, IO40 | Thẻ nhớ CLK, CMD | chưa dùng |
| IO39, IO41, IO48, IO47 | Thẻ nhớ D0, D1, D2, D3 | chưa dùng |
| IO19, IO20 | USB D−, D+ | nạp và xem log |
| IO43, IO44 | UART0 TX, RX | cổng nối tiếp 4 chân |
| EN | Nút RESET, chung với reset màn | |

Địa chỉ I2C: ES8311 `0x18`, FT6336G `0x38`.

### Chiều cảm ứng

Màn đặt `SWAP_XY=true`, `MIRROR_X=false`, `MIRROR_Y=true`. Cảm ứng trả toạ độ theo khung dọc 240×320, driver lật trước rồi mới đổi trục:

| Màn ngang | Tính từ cảm ứng |
|---|---|
| x (0–319) | 319 − y |
| y (0–239) | x |

Cờ của cảm ứng vì vậy trùng với cờ của màn: `swap_xy=1`, `mirror_x=0`, `mirror_y=1`. Cách tính này khớp với cấu hình xoay 90° của cùng bo trong [xiaozhi-esp32_vietnam](https://github.com/TienHuyIoT/xiaozhi-esp32_vietnam) (chỉ tham khảo, không chép mã). Vẫn phải thử trên bo.

### Đo pin

Sơ đồ mạch: `BAT+` – R14 200K – `BAT_ADC` (IO9) – R15 200K – `GND`. ADC đọc được một nửa điện áp pin.

IC sạc TP4054 không nối chân báo sạc về ESP32. Trạng thái đang sạc do thư viện đoán theo chiều điện áp, nên có thể chậm hoặc sai.

## Build

Cần ESP-IDF 6, xem [BUILD.md](../../../../docs/makersg/BUILD.md).

```powershell
powershell -File scripts\makersg_build.ps1 -Board makersg/s3-lcd-2.8 -Name s3-lcd-2.8-touch
```

```powershell
powershell -File scripts\makersg_build.ps1 -Board makersg/s3-lcd-2.8 -Name s3-lcd-2.8
```

File `.zip` nằm trong `releases\`, bên trong là `merged-binary.bin`.

## Nạp

1. Cắm cáp USB-C vào bo. Không thấy cổng COM thì giữ BOOT, bấm RESET, thả BOOT.
2. Giải nén, rồi nạp `merged-binary.bin` vào địa chỉ `0x0`. Thay `COM5` bằng cổng của bo:

```powershell
python -m esptool --chip esp32s3 -p COM5 -b 460800 write-flash 0x0 merged-binary.bin
```

3. Bấm RESET. Lần đầu máy phát Wi-Fi để cài đặt.

`merged-binary.bin` ghi đè từ đầu flash nên xoá Wi-Fi và cài đặt đã lưu.

## Cần thử trên bo thật

Ghi mã bo, ngày và kết quả vào bảng trạng thái.

- [ ] **Màn:** hình không ngược, không bị soi gương; màu đúng (đỏ ra đỏ, nền không bị đảo); đủ 320×240, không lệch viền.
- [ ] **Chiều cảm ứng:** chạm bốn góc, xem dòng log `Tap at x,y`. Trên trái gần `0,0`, trên phải gần `319,0`, dưới trái gần `0,239`, dưới phải gần `319,239`.
- [ ] **Chạm để nói:** chạm một lần bắt đầu nghe, chạm lần nữa dừng. Chạm lên bong bóng tin nhắn cũng được.
- [ ] **Kéo cuộn:** kéo tin nhắn không làm bật hoặc tắt trò chuyện.
- [ ] **Không có cảm ứng:** nạp bản touch lên ES3N28P, máy vẫn chạy và có cảnh báo trong log.
- [ ] **Mic:** gọi từ đánh thức và nói câu dài, máy nhận đúng.
- [ ] **Loa:** tiếng rõ, không rè; nghe thử tiếng xì khi máy rảnh vì ampli luôn bật.
- [ ] **I2C chung:** chạm liên tục lúc máy đang nói, tiếng không ngắt.
- [ ] **LED:** đúng màu theo từng trạng thái ở mục Cách dùng.
- [ ] **Pin:** đo điện áp pin bằng đồng hồ, so với mức pin hiện trên màn, lúc đầy và lúc gần cạn.
- [ ] **Chỉ cắm USB, không pin:** không hiện cảnh báo pin yếu sai.
- [ ] **Sạc:** cắm và rút USB khi có pin, xem biểu tượng sạc đổi sau bao lâu.

## Trạng thái

| Ngày | Bản | Kết quả |
|---|---|---|
| 24/12/2026 | mã khởi đầu | chưa build, chưa nạp lên bo |
| 24/12/2026 | `s3-lcd-2.8-touch`, `s3-lcd-2.8`: thêm cảm ứng, LED, đo pin | chưa build vì máy chưa có ESP-IDF 6; mới kiểm cú pháp file board bằng trình biên dịch của ESP-IDF 5.5. Chưa nạp lên bo |
| 24/12/2026 | `s3-lcd-2.8-touch`, tiếng Việt | build được bằng ESP-IDF 6.1.1, không có cảnh báo biên dịch. `xiaozhi.bin` 2.755.472 byte, phân vùng ứng dụng còn trống 33%. Chưa nạp lên bo |
| 24/12/2026 | `s3-lcd-2.8`, tiếng Việt | build được bằng ESP-IDF 6.1.1, không có cảnh báo biên dịch. `xiaozhi.bin` 2.746.320 byte, phân vùng ứng dụng còn trống 33%. Chưa nạp lên bo |
