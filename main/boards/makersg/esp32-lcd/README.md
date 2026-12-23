# MakerSG ESP32-32E LCD 2.8", 3.5", 4.0" (mic I2S gắn ngoài)

Dùng cho nhóm bo LCDWIKI ESP32-32E: E32R28T/E32N28T, E32R35T/E32N35T, E32R40T/E32N40T. Không dùng cho E32R28T-1/E32N28T-1 (màn ST7789).

## Kết luận khả thi

| Cỡ | Mã bo | Kết luận | Phải chấp nhận |
|---|---|---|---|
| 2.8" | E32R28T, E32N28T | Làm được, có điều kiện | gắn mic I2S ngoài vào hai đầu cắm; không dùng thẻ nhớ |
| 3.5" | E32R35T, E32N35T | Làm được, có điều kiện | gắn mic I2S ngoài; mất cổng I2C; SRAM ít hơn bản 2.8" khoảng 3 KB |
| 4.0" | E32R40T, E32N40T | Làm được, có điều kiện | như bản 3.5" |

Điều kiện chung cho cả ba cỡ:

- Không có từ đánh thức: repo chỉ bật WakeNet trên ESP32 khi có PSRAM. Bắt đầu nói bằng nút BOOT, hoặc chạm màn hình ở bản R.
- Không có khử vọng (AEC): không ngắt lời máy bằng giọng nói được.
- Không cập nhật OTA: flash 4 MB chỉ đủ một phân vùng ứng dụng, muốn lên bản mới phải nạp qua USB.
- SRAM còn lại khi đang trò chuyện là rủi ro lớn nhất và **chưa đo**. Phải đo trên bo thật trước khi công bố hỗ trợ.

## Nguồn thông tin

Trang bo và sơ đồ nguyên lý trên LCDWIKI, đọc ngày 24/12/2026: [2.8"](https://www.lcdwiki.com/2.8inch_ESP32-32E_Display), [3.5"](https://www.lcdwiki.com/3.5inch_ESP32-32E_Display), [4.0"](https://www.lcdwiki.com/4.0inch_ESP32-32E_Display). Ba trang ghi ESP32-D0WD-V3, 520 KB SRAM, 4 MB flash; không ghi PSRAM hay mic. Các con số dưới đây lấy từ tài liệu hoặc tính ra, không phải số đo; riêng bảng dung lượng ứng dụng lấy từ log build.

## Bảng chân

| Chức năng | 2.8" | 3.5" và 4.0" |
|---|---|---|
| Màn SPI: SCK, MOSI, MISO, CS, DC | 14, 13, 12, 15, 2 | 14, 13, 12, 15, 2 |
| Reset màn | nối chung EN | nối chung EN |
| Đèn nền (mức cao là sáng) | 21 | 27 |
| Cảm ứng XPT2046: CLK, DIN, DOUT | 25, 32, 39 | 14, 13, 12 (chung bus màn) |
| Cảm ứng: CS, IRQ | 33, 36 | 33, 36 |
| Loa: tín hiệu, bật ampli (mức thấp là bật) | 26, 4 | 26, 4 |
| Thẻ nhớ: CS, MOSI, SCK, MISO | 5, 23, 18, 19 | 5, 23, 18, 19 |
| LED RGB (mức thấp là sáng), đo pin, BOOT | 22/16/17, 34, 0 | 22/16/17, 34, 0 |
| Đầu SPI (P3): chân 1, 2, 3, 4 | 23, 19, 18, 27 | 23, 19, 18, 21 |
| Đầu P4: chân 1, 2, 3, 4 | 3V3, 35, trống, GND | 3V3, 32 (SDA), 25 (SCL), GND |
| Đầu JP3: chân 1, 2 | không có | 35, 39 |

Bản 3.5" và 4.0" giống nhau về chân, độ phân giải và chuỗi khởi tạo màn của hãng.

## Nối mic INMP441

IO35 và IO39 chỉ vào được, nên chỉ hợp với chân dữ liệu của mic. BCLK và WS cần hai chân ra được.

**Bo 2.8"** (dùng P4 và P3):

```
INMP441          Bo 2.8"
VDD  ----------- P4 chân 1  (3V3)
GND  ----------- P4 chân 4  (GND)
L/R  ----------- GND
SD   ----------- P4 chân 2  (IO35)
SCK  ----------- P3 chân 3  (IO18)
WS   ----------- P3 chân 4  (IO27)
```

Mất: thẻ nhớ, vì IO18 là SCK của khe thẻ. Rút thẻ ra khi dùng firmware này. P3 không còn gắn được thiết bị SPI khác.

**Bo 3.5" và 4.0"** (dùng P4 và JP3):

```
INMP441          Bo 3.5" / 4.0"
VDD  ----------- P4 chân 1  (3V3)
GND  ----------- P4 chân 4  (GND)
L/R  ----------- GND
SCK  ----------- P4 chân 3  (IO25)
WS   ----------- P4 chân 2  (IO32)
SD   ----------- JP3 chân 1 (IO35)
```

Mất: cổng I2C. Các chân thẻ nhớ và đầu SPI vẫn trống, nhưng firmware không dùng thẻ nhớ. Hai điện trở kéo lên 10 kΩ của cổng I2C (R33, R34) nằm trên đường BCLK và WS.

Lưu ý:

- Số chân đầu cắm lấy từ sơ đồ nguyên lý. Trước khi cấp điện, đo thông mạch để xác định chân 1; cắm ngược sẽ đảo 3V3 và GND.
- L/R phải nối GND: firmware đọc kênh trái.
- Dùng IO35, không dùng IO39: ESP32 có lỗi phần cứng kéo IO36 và IO39 xuống thấp trong thời gian rất ngắn khi một số khối RTC bật nguồn.
- Giữ dây ngắn, xa ăng-ten và loa.

## Loa

Mạch trên bo: IO26, điện trở 4,7 kΩ, tụ 10 nF, rồi ampli (sơ đồ ghi SC8002B, trang bo dẫn tài liệu FM8002E). Bộ lọc này cắt ở khoảng 3,4 kHz, nên tiếng nói nghe được nhưng sẽ hơi đục, dùng cách phát nào cũng vậy.

Trong `main/audio/codecs` không có codec nào xuất ra DAC của ESP32. Ba hướng đã so:

| Hướng | Ưu | Nhược | Chọn |
|---|---|---|---|
| Codec dùng DAC 8 bit (`dac_continuous`) | đúng cách hãng dùng IO26 | từ ESP-IDF 6, `main` phải khai báo thêm `esp_driver_dac` trong `main/CMakeLists.txt`, tức là sửa mã lõi; API cũng khác nhau giữa các bản IDF | không |
| Codec phát PDM từ I2S0 ra IO26 | không thêm linh kiện, không sửa mã lõi; bộ lọc RC có sẵn trên bo đổi PDM thành tín hiệu tương tự | chưa thử trên bo thật | **có** |
| Ampli I2S ngoài MAX98357A | tiếng tốt hơn, không qua bộ lọc 3,4 kHz | thêm linh kiện và dây; cần một chân ra nữa (P3 còn IO23) và chạy chung xung nhịp với mic | dự phòng nếu PDM nghe không đạt |

Mã nằm ở `pdm_speaker_codec.cc` trong thư mục này. ESP32 chỉ phát PDM được ở I2S0, nên mic dùng I2S1.

## SRAM và flash

Board gần nhất là `bread-compact-esp32-lcd` (240×240, cũng không PSRAM). Phần khác nhau, tính từ mã nguồn, đơn vị byte:

| Khoản | Board gốc 240×240 | 2.8" 240×320 | 3.5"/4.0" 320×480 |
|---|---|---|---|
| Dải vẽ LVGL (rộng × 20 dòng × 2) | 9.600 | 9.600 | 12.800 |
| Bộ mô tả DMA của bus SPI | 696 | 72 | 96 |
| Bộ đệm DMA loa | 5.760 | 5.760 | 5.760 |
| Bộ đệm đổi mẫu của codec (cố định) | 0 | 480 | 480 |
| Vùng tạm mỗi khung 60 ms | 5.760 | 0 | 0 |
| **Cộng phần cố định so với board gốc** | 0 | −144 | +3.080 |

- Màn 320×480 không cần bộ đệm cả khung hình (307.200 byte), vì `SpiLcdDisplay` vẽ từng dải 20 dòng.
- `CONTRIBUTING.md` ghi một số board không PSRAM chỉ còn khoảng 10–20 KB SRAM khi chạy. Nếu bo rơi vào mức này, 3 KB của bản 3.5"/4.0" là đáng kể. Con số thật của nhóm bo này chưa có.
- Phân vùng `partitions/v2/4m.csv`: ứng dụng 3.080.192 byte, tài nguyên 1.048.576 byte, không có phân vùng OTA. Độ phân giải màn không làm firmware to thêm; phông 14 px đã đặt sẵn trong `main/CMakeLists.txt` cho board này.

Dung lượng ứng dụng (`xiaozhi.bin`) theo log build ngày 24/12/2026, ESP-IDF 6.1.1, ngôn ngữ `vi-VN`, so với phân vùng 3.080.192 byte. Cả 6 bản đều vừa:

| Bản | Ứng dụng (byte) | Đã dùng | Còn trống (byte) | Kết quả |
|---|---|---|---|---|
| `esp32-lcd-2.8-touch` | 2.070.608 | 67,2% | 1.009.584 | vừa |
| `esp32-lcd-2.8` | 2.070.464 | 67,2% | 1.009.728 | vừa |
| `esp32-lcd-3.5-touch` | 2.070.736 | 67,2% | 1.009.456 | vừa |
| `esp32-lcd-3.5` | 2.070.576 | 67,2% | 1.009.616 | vừa |
| `esp32-lcd-4.0-touch` | 2.070.736 | 67,2% | 1.009.456 | vừa |
| `esp32-lcd-4.0` | 2.070.576 | 67,2% | 1.009.616 | vừa |

Phần tài nguyên (`generated_assets.bin`) là 269.890 byte ở cả 6 bản, vừa phân vùng 1.048.576 byte. RAM tĩnh (`.data` cộng `.bss` trong file map) khoảng 52.750 byte; con số này không cho biết SRAM còn trống khi chạy.

## Cách build

```
python scripts/build.py makersg/esp32-lcd --name esp32-lcd-2.8-touch --language vi-VN --zip
```

| Bản | Bo |
|---|---|
| `esp32-lcd-2.8-touch`, `esp32-lcd-2.8` | E32R28T, E32N28T |
| `esp32-lcd-3.5-touch`, `esp32-lcd-3.5` | E32R35T, E32N35T |
| `esp32-lcd-4.0-touch`, `esp32-lcd-4.0` | E32R40T, E32N40T |

Cỡ màn được chọn theo tên bản lúc biên dịch, nên phải build bằng `scripts/build.py --name …`. Gọi `idf.py build` trực tiếp sẽ dừng với thông báo lỗi.

## Cách dùng

- BOOT: bấm để bắt đầu hoặc dừng nói. Bấm lúc đang khởi động để vào cài Wi-Fi.
- Bản cảm ứng: chạm bất kỳ đâu trên màn cũng như bấm BOOT, trừ lúc đang khởi động. Giao diện không có nút bấm trên màn, nên firmware chỉ dùng tín hiệu "có chạm" (IO36) và không đọc toạ độ; nhờ vậy không cần cân chỉnh và không tốn thêm SRAM.

## Trạng thái

| Ngày | Bản | Kết quả |
|---|---|---|
| 24/12/2026 | cả 6 bản | build được bằng ESP-IDF 6.1.1, không có cảnh báo biên dịch; **chưa nạp lên bo** |

### Phải thử trên bo thật

1. Mỗi cỡ màn: hướng hình, màu đỏ/xanh có bị đổi chỗ không, có bị âm bản không, đèn nền.
2. Bo vẫn khởi động và nạp được khi đã cắm mic.
3. Mic: đủ to, không bị rè; trên 3.5"/4.0" xem điện trở kéo lên của cổng I2C có ảnh hưởng không.
4. Loa: độ to, tiếng rít của PDM, tiếng "bụp" khi bật và tắt ampli.
5. SRAM trống thấp nhất trong một cuộc trò chuyện dài, nhất là bản 3.5"/4.0".
6. Chạm màn: nhận đúng một lần mỗi lần chạm, không tự kích khi màn đang vẽ.
