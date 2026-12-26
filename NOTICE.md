# Nguồn gốc và giấy phép

Repo này là bản dành cho cộng đồng MakerSG, dựng trên mã nguồn mở. Mã trong repo phát hành theo giấy phép MIT, xem [LICENSE](LICENSE), trừ các file nêu ở mục [Phần không theo MIT](#phần-không-theo-mit).

| Nguồn | Dùng gì | Giấy phép |
|---|---|---|
| [78/xiaozhi-esp32](https://github.com/78/xiaozhi-esp32) | Toàn bộ firmware gốc, bản 2.6.0 (commit `caf76ef1`) | MIT, © 2025 Shenzhen Xinzhi Future Technology Co., Ltd. và Project Contributors |
| [TienHuyIoT/xiaozhi-esp32_vietnam](https://github.com/TienHuyIoT/xiaozhi-esp32_vietnam) | Tham khảo bản tiếng Việt và board ES3N28P. Chưa chép mã nào vào repo này | MIT, cùng nội dung LICENSE với bản gốc |
| [Hanken Grotesk](https://github.com/marcologous/hanken-grotesk) | Chữ trên màn hình, đã đổi thành ảnh trong `main/boards/makersg/ui/fonts.c` | OFL 1.1, xem `main/boards/makersg/ui/licenses/` |
| [Lucide](https://lucide.dev) | Biểu tượng Wi-Fi, mic, loa… trong `sprites_icons.cc`, vẽ lại theo nét của Lucide | ISC |
| [LCDWIKI](https://www.lcdwiki.com/Main_Page#ESP32_Display_Module) | Tra thông số và chân bo | Chỉ tham khảo, không chép tài liệu của họ vào repo |

## Phần của MakerSG

- Các board trong `main/boards/makersg/`, tài liệu trong `docs/makersg/`: © 2026 MakerSG, giấy phép MIT. Riêng phông trong `ui/fonts.c` giữ giấy phép OFL 1.1: được bán kèm máy, không được bán riêng phông.
- Nhân vật MakerSG và Đôi mắt trong `main/boards/makersg/ui/` do MakerSG vẽ. Logo MakerSG ở màn bật máy không theo MIT; đổi thành logo của bạn nếu làm sản phẩm riêng.
- Board S3 của MakerSG viết tiếp từ `main/boards/quandong/`; đầu mỗi file `.cc` có ghi nguồn.

MakerSG giữ bản quyền phần mình viết. Phần còn lại vẫn thuộc các tác giả gốc; MakerSG được dùng, sửa và bán theo giấy phép MIT của họ, không phải là chủ sở hữu.

## Phần không theo MIT

Các file dưới đây có sẵn trong dự án gốc và tự ghi giấy phép khác ở đầu file. Chúng thuộc bo của hãng khác, **không được biên dịch vào firmware của bo MakerSG**.

| File | Giấy phép ghi trong file |
|---|---|
| `main/boards/otto-robot/oscillator.*`, `main/boards/lceda-course-examples/eda-robot-pro/oscillator.*`, `main/boards/lceda-course-examples/eda-super-bear/oscillator.*` | GPL |
| `pin_config.h` trong `main/boards/lilygo/` của `t-cameraplus-s3`, `t-circle-s3`, `t-display-s3-pro-mvsrlora` | GPL 3.0 |
| `hi8561_driver.h`, `rm69a10_driver.h` trong `main/boards/lilygo/t-display-p4/` | GPL 3.0 |
| File có dòng `SPDX-License-Identifier: Apache-2.0` | Apache-2.0 |

Không chép các file GPL sang bo MakerSG. Phát hành firmware có chứa chúng thì phải theo điều kiện của GPL.

## Quy tắc khi phát hành

1. Giữ nguyên các dòng bản quyền gốc trong `LICENSE`. Giấy phép MIT bắt buộc kèm chúng trong mọi bản sao, kể cả bản bán theo máy. MakerSG thêm dòng của mình, không thay dòng cũ.
2. Chép mã từ nơi khác vào thì thêm một dòng vào bảng trên và giữ phần ghi bản quyền trong file.
3. Bản `.bin` phát hành phải kèm `LICENSE`, `NOTICE.md` và giấy phép của các thư viện. `scripts/makersg_build.ps1` tự đóng cả ba vào zip; build bằng lệnh khác thì chạy thêm `scripts/makersg_package.py`.
4. Thư viện do ESP-IDF Component Manager tải về (`managed_components/`) giữ giấy phép riêng. Giấy phép của ESP-SR chỉ cho dùng trên chip Espressif.
5. MIT không cấp quyền dùng tên và logo. Tên, logo MakerSG thuộc MakerSG; không dùng logo xiaozhi như thể MakerSG là bên phát hành gốc.
