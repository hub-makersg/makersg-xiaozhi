# Giao diện MakerSG

Dùng chung cho bo 2.8", 3.5" và 4.0". Có hai nhân vật: MakerSG (mặt lục giác, mặc định) và Đôi mắt. Mã nằm ở `main/boards/makersg/ui/`.

![Các tình huống khác: bật máy, nối Wi-Fi, kích hoạt, đang kết nối, câu dài, mất mạng, pin yếu, bản không cảm ứng](images/tinh-huong.png)

| File | Việc |
|---|---|
| `makersg_ui.h`, `makersg_ui.cc` | Vẽ màn hình. Chỉ dùng LVGL nên chạy được trên máy tính |
| `makersg_display.h` | Nối giao diện với firmware: trạng thái máy, câu thoại, pin, mạng, cài đặt |
| `makersg_led.h` | Đèn vàng khi nghe |
| `sprites_*`, `fonts.c` | Hình và phông, do script sinh ra. Đừng sửa tay |
| `licenses/` | Giấy phép các phông |

## Xoay màn

Nút Xoay trong cài đặt quay màn thêm 90 độ mỗi lần bấm. Trợ lý xoay được qua công cụ MCP `self.screen.rotate`. Chiều đang chọn lưu ở `makersg_ui/rotation`.

![Màn 2.8 inch đặt ngang và dọc, màn 3.5 và 4.0 inch đặt ngang](images/xoay-man.png)

- Có bốn khung hình: 320×240, 240×320, 320×480 và 480×320 (`Ui::Shape`). Sửa bố cục thì xem đủ cả bốn.
- Bo 2.8" và 4.0" xoay bằng chip màn. Bo 3.5" xoay bằng phần mềm, vì ST77922 nối QSPI không đổi được trục X và Y.

## Xem thử trên máy tính

Không cần bo. Script biên dịch giao diện bằng đúng mã LVGL của firmware, chụp từng màn ra PNG, thử chạm và thử trình tự trạng thái. Cần gcc, Python, Pillow và một lần build firmware trước đó (để có `managed_components`).

```
python scripts/makersg_ui/preview.py --lvgl <thư mục build>/managed_components/lvgl__lvgl --out <thư mục ra>
```

Ảnh nằm trong `<thư mục ra>/shots`. Dòng cuối in `ĐẠT` là mọi phép thử đều qua.

## Đổi hình nhân vật

1. Sửa SVG trong `scripts/makersg_ui/art.py`. MakerSG nằm ở `FACE` (mắt và miệng), Đôi mắt nằm ở `EYE` (kiểu mắt) và `EYES` (ghép kiểu mắt cho từng biểu cảm). Ba màu dùng được là `currentColor`, `var(--bad)` và `var(--br)`.
2. Sinh lại hình. Cần Google Chrome, Pillow và numpy:

```
python scripts/makersg_ui/build_assets.py
```

3. Chạy lại phần xem thử ở trên, rồi build firmware.

Toàn bộ chữ dùng phông Hanken Grotesk. Muốn đổi phông, sửa bảng `FONTS` trong `build_assets.py` rồi chạy lại với `--fonts <thư mục chứa TTF>`. Phông mới phải có đủ dấu tiếng Việt.

Đổi màu: sửa bảng màu trong `Ui::Render()`. Đổi chữ: sửa `kStringsVi` và `kStringsEn`.

## Quy tắc khi sửa

- **Cỡ chữ:** 16 cho thanh trạng thái và ô chọn, 18 cho chỉ dẫn, 20 cho thanh trượt, 22 đến 24 cho tiêu đề và câu thoại. Đừng dùng cỡ dưới 16: trên màn 3.5" chữ chỉ còn cao khoảng 1,3 mm.
- **Tương phản:** chữ từ 4,5:1 trở lên so với nền, kể cả trên thẻ.
- **Vùng chạm:** cao từ 44 điểm ảnh trên màn 2.8" và 56 trên màn lớn, riêng nút Xoay của màn 2.8" đặt ngang cao 38, cách nhau từ 8. Cả góc trên bên phải mở cài đặt. Hai lần chạm cách nhau dưới 0,7 giây chỉ tính một.
- **Không báo bằng màu suông:** trạng thái nào cũng có chữ hoặc hình đi kèm.
- **Báo lỗi:** nói chuyện gì xảy ra và làm gì tiếp, không hiện địa chỉ máy chủ hay mã lỗi.
- **Việc khó quay lại** như đổi Wi-Fi phải chạm hai lần.

`preview.py` tự báo lỗi khi chữ tràn màn, chữ đè nhau hoặc đè thanh trượt, cho cả tiếng Việt và tiếng Anh.

## Giới hạn

- Mới chạy trên bo 2.8". Độ mượt của chuyển động và màu trên tấm màn thật đang chờ thử.
- Cột sóng lúc nghe của Đôi mắt là hình trang trí, không đo âm lượng mic.
- Tên cảm xúc do máy chủ gửi xuống. Tên lạ thì khuôn mặt giữ nguyên.
- Thời gian lật đoạn của câu dài tính theo số ký tự, có thể lệch vài giây so với tiếng nói.
