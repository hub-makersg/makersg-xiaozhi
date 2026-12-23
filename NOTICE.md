# Nguồn gốc và giấy phép

Repo này là bản dành cho cộng đồng MakerSG, dựng trên mã nguồn mở. Toàn bộ mã trong repo phát hành theo giấy phép MIT, xem [LICENSE](LICENSE).

| Nguồn | Dùng gì | Giấy phép |
|---|---|---|
| [78/xiaozhi-esp32](https://github.com/78/xiaozhi-esp32) | Toàn bộ firmware gốc, bản 2.6.0 (commit `caf76ef1`) | MIT, © 2025 Shenzhen Xinzhi Future Technology Co., Ltd. và Project Contributors |
| [TienHuyIoT/xiaozhi-esp32_vietnam](https://github.com/TienHuyIoT/xiaozhi-esp32_vietnam) | Tham khảo bản tiếng Việt và board ES3N28P. Chưa chép mã nào vào repo này | MIT, cùng nội dung LICENSE với bản gốc |
| [LCDWIKI](https://www.lcdwiki.com/Main_Page#ESP32_Display_Module) | Tra thông số và chân bo | Chỉ tham khảo, không chép tài liệu của họ vào repo |

## Phần của MakerSG

- Các board trong `main/boards/makersg/`, tài liệu trong `docs/makersg/`: © 2026 MakerSG, giấy phép MIT.
- Board S3 của MakerSG viết tiếp từ `main/boards/quandong/`; đầu mỗi file `.cc` có ghi nguồn.

## Quy tắc khi phát hành

1. Giữ nguyên các dòng bản quyền gốc trong `LICENSE`. Giấy phép MIT bắt buộc kèm chúng trong mọi bản sao, kể cả bản bán theo máy. MakerSG thêm dòng của mình, không thay dòng cũ.
2. Chép mã từ nơi khác vào thì thêm một dòng vào bảng trên và giữ phần ghi bản quyền trong file.
3. Bản `.bin` phát hành phải kèm `LICENSE` và `NOTICE.md`.
4. Thư viện do ESP-IDF Component Manager tải về (`managed_components/`) giữ giấy phép riêng. Giấy phép của ESP-SR chỉ cho dùng trên chip Espressif.
5. MIT không cấp quyền dùng tên và logo. Tên, logo MakerSG thuộc MakerSG; không dùng logo xiaozhi như thể MakerSG là bên phát hành gốc.
