# Build

- Cần ESP-IDF 6.0.1 trở lên, khuyên dùng nhánh `release/v6.1`. ESP-IDF 5.x không build được.
- Ngôn ngữ truyền lúc build bằng `--language vi-VN`. Không đặt `CONFIG_LANGUAGE_*` trong `config.json`: bộ kiểm thử của repo gốc chặn việc này.

```
python scripts/build.py makersg/s3-lcd-2.8 --name s3-lcd-2.8-touch --language vi-VN --zip
```

Trên máy xưởng, đường dẫn kho có dấu cách nên build qua bản chép tạm:

```
powershell -File scripts\makersg_build.ps1 -Board makersg/s3-lcd-2.8 -Name s3-lcd-2.8-touch
```

Bản build qua `makersg_build.ps1` có zip kèm `LICENSE`, `NOTICE.md` và `THIRD-PARTY-LICENSES.txt`, dùng để phát hành được. Zip tạo thẳng từ `build.py --zip` chỉ có `merged-binary.bin`: chạy thêm lệnh sau trước khi phát hành.

```
python scripts/makersg_package.py releases/v2.6.0.1_makersg-s3-lcd-2.8-touch.zip dist/v2.6.0.1_makersg-s3-lcd-2.8-touch.zip --components managed_components --idf $IDF_PATH
```

Chạy test trên Windows cần đặt `PYTHONUTF8=1`. Năm test trong `test_build.py` báo lỗi khoá thư mục tạm hoặc thiếu môi trường trên Windows, ở bản gốc chưa sửa cũng vậy.
