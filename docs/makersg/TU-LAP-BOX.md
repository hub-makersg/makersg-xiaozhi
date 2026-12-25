# Tự lắp Box AI

Bạn mua vỏ của MakerSG (hoặc tự in), mua bo màn hình, nạp firmware trong repo này là có một trợ lý giọng nói tiếng Việt.

Thông tin vỏ lấy từ trang sản phẩm makersg.com, đọc ngày 25/12/2026. Giá và số lượng xem tại trang.

## Chọn vỏ

| Vỏ | Bo lắp vừa | Pin | Mua |
|---|---|---|---|
| Vỏ Box AI 2.8" Slim (R04), 60 × 99 × 23,3 mm | ES3C28P; ES3N28P cùng vị trí lỗ | LiPo 103040 | [makersg.com/store/3](https://makersg.com/store/3) |
| Vỏ Box AI 2.8" pin 18650 (R02), 60 × 99 mm, sâu khoảng 54 mm | ES3C28P | một cell 18650 | [makersg.com/store/4](https://makersg.com/store/4) |

Hai sản phẩm trên **chỉ gồm vỏ in 3D**, không kèm bo, pin, loa và công tắc. Lúc đặt hàng, chọn phiên bản "Cảm ứng" hoặc "Không cảm ứng" theo bo của bạn.

- **Tự in:** trang [Box 2.8" Slim](https://makersg.com/project/8) có file STL, thông số in và 6 bước lắp.
- **Bo 3.5" và 4.0":** cửa hàng chưa bán vỏ. Bạn có thể tự thiết kế bằng [Enclosure Maker](https://makersg.com/project/1) hoặc [đặt in 3D](https://makersg.com/3d-printing).
- **Vỏ "module rời"** ở cửa hàng dành cho bo ESP32-S3 và màn TFT rời. Firmware MakerSG trong repo này không dành cho loại đó.

## Linh kiện cần thêm

| Linh kiện | Slim | Pin 18650 |
|---|---|---|
| Bo ES3C28P | 1 | 1 |
| Pin | LiPo 103040 | cell 18650 và đế pin 1 cell |
| Loa 352507 (8 Ω, 2 W) | 1 | 1, thêm vòng xốp loa |
| Công tắc gạt SS-12D10L4 | 1 | 1 |
| Vít | 4 vít M2 ngắn | 6 vít M2 × 5 tự ren |

## Các bước

1. **Thử bo trước khi lắp.** Cắm USB, [nạp firmware](../../README.md#nạp-firmware), kiểm tra màn, cảm ứng, mic và loa.
2. **Lắp loa, pin, công tắc** vào khay trong.
3. **Bắt bo vào mặt trước**, nối dây.
4. **Bật thử khi vỏ còn mở**, rồi mới đóng lưng.

Hướng dẫn có hình cho bản Slim: [makersg.com/project/8](https://makersg.com/project/8).

## An toàn pin

- Đối chiếu cực dương, âm trên đầu cắm của pin với nhãn trên bo trước khi cắm. Màu dây hoặc kiểu đầu cắm giống nhau chưa chắc đúng cực.
- Không dùng pin phồng, móp hoặc rách vỏ. Không để vít hay cạnh nhựa tì vào pin.
- Hàn dây khi đã tháo pin.
