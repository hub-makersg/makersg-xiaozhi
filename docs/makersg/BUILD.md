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

Chạy test trên Windows cần đặt `PYTHONUTF8=1`. Năm test trong `test_build.py` báo lỗi khoá thư mục tạm hoặc thiếu môi trường trên Windows, ở bản gốc chưa sửa cũng vậy.
