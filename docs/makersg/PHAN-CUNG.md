# Phần cứng hỗ trợ

Nguồn: trang từng bo trên LCDWIKI và README của board gốc trong repo xiaozhi, đọc ngày 24/12/2026. Chưa đo trên bo thật.

## Nhóm A: ESP32-S3 (16 MB flash, 8 MB PSRAM, có mic và ES8311)

| Cỡ | Mã bo | Màn | Cảm ứng | Bản firmware |
|---|---|---|---|---|
| 2.8" | ES3C28P | ILI9341V, 240×320, SPI | FT6336G, I2C `0x38` | `makersg-s3-lcd-2.8-touch` |
| 2.8" | ES3N28P | như trên | không | `makersg-s3-lcd-2.8` |
| 3.5" | ES3C35P, ES3C35P-NS (không kèm loa) | ST77922, 320×480, QSPI | trong ST77922, I2C `0x55` | `makersg-s3-lcd-3.5-touch` |
| 3.5" | LCDWIKI không bán bản S3 không cảm ứng | như trên | tắt | `makersg-s3-lcd-3.5` |
| 4.0" | ES3C40P | ST7796S, 320×480, SPI | FT6336U, I2C `0x38` | `makersg-s3-lcd-4.0-touch` |
| 4.0" | LCDWIKI không bán bản S3 không cảm ứng | như trên | tắt | `makersg-s3-lcd-4.0` |

Bản 3.5" và 4" không cảm ứng dùng cho bo hỏng hoặc tháo tấm cảm ứng, hay bo tự làm cùng chân.

## Nhóm B: ESP32-32E (4 MB flash, trang hãng không ghi PSRAM hay mic)

| Cỡ | Có cảm ứng (điện trở, XPT2046) | Không cảm ứng | Màn |
|---|---|---|---|
| 2.8" | E32R28T | E32N28T | ILI9341V |
| 3.5" | E32R35T | E32N35T | ST7796U |
| 4.0" | E32R40T | E32N40T | ST7796S |

Loa chạy bằng DAC ở IO26, chân bật ampli IO4 (mức thấp là bật). Muốn trò chuyện phải gắn thêm mic I2S. Nhóm này cần kiểm tra khả thi (chân trống, SRAM) trước khi hứa hỗ trợ.

Không trộn với E32R28T-1/E32N28T-1: hai bo đó dùng màn ST7789.

## Trạng thái

Trạng thái và kết quả thử nằm trong README của từng board (`main/boards/makersg/<board>/README.md`). Chỉ ghi "chạy được" khi đã nạp lên bo thật, kèm ngày và mã bo.
