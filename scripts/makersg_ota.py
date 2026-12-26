"""Dựng thư mục phát hành firmware cho makersg.com/firmware từ các zip trong releases/.

    python scripts/makersg_ota.py --out releases/ota --notes-vi "Loa rõ hơn." --notes-en "Clearer sound."

Ra thư mục `xiaozhi/`:
  latest.json              trang dự án đọc để nạp qua USB
  ota/<bản>.json           máy đọc để biết có bản mới
  <phiên bản>/<bản>/*.bin  từng phần của flash, app.bin dùng cho cả OTA

Từng phần được cắt ra từ merged-binary.bin và kiểm lại trước khi ghi. Chép lên máy chủ thì chép thư mục
phiên bản trước, các file .json sau, để không máy nào thấy bản chưa có đủ file.
"""

import argparse
import datetime
import hashlib
import json
import re
import struct
import sys
import zipfile
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
PRODUCT = "xiaozhi"
BASE_URL = "https://makersg.com/firmware/xiaozhi"
CHIP = {"name": "ESP32-S3", "id": 9, "flash_mb": 16}
VARIANTS = ["s3-lcd-2.8-touch", "s3-lcd-2.8", "s3-lcd-3.5-touch", "s3-lcd-3.5", "s3-lcd-4.0-touch", "s3-lcd-4.0"]
APP_DESC = 32  # sau image header (24) và segment header (8)
MAX_NOTES = 160


def partitions(image: bytes) -> dict[str, tuple[int, int]]:
    """Bảng phân vùng ở 0x8000: tên -> (địa chỉ, độ dài)."""
    table = {}
    for at in range(0x8000, 0x8C00, 32):
        magic, _, _, offset, size, label = struct.unpack("<HBBII16s", image[at:at + 28])
        if magic != 0x50AA:
            break
        table[label.split(b"\0")[0].decode()] = (offset, size)
    return table


def image_length(image: bytes, start: int) -> int:
    """Độ dài thật của một ảnh ESP, gồm checksum và SHA-256 ở cuối. SHA-256 sai thì báo lỗi."""
    if image[start] != 0xE9:
        raise ValueError(f"không có ảnh ESP ở {start:#x}")
    at = start + 24
    for _ in range(image[start + 1]):
        at += 8 + struct.unpack_from("<I", image, at + 4)[0]
    end = start + (at - start) // 16 * 16 + 16
    if image[start + 23] != 1:
        raise ValueError(f"ảnh ở {start:#x} không kèm SHA-256")
    if hashlib.sha256(image[start:end]).digest() != image[end:end + 32]:
        raise ValueError(f"SHA-256 của ảnh ở {start:#x} không khớp")
    return end + 32 - start


def split(image: bytes) -> tuple[str, list[tuple[str, int, bytes]]]:
    """Phiên bản trong app và các phần cần nạp (tên, địa chỉ, dữ liệu)."""
    table = partitions(image)
    otadata, app, assets = table["otadata"][0], table["ota_0"][0], table["assets"][0]
    if struct.unpack_from("<H", image, app + 12)[0] != CHIP["id"]:
        raise ValueError("firmware không dành cho ESP32-S3")
    magic, _, _, version = struct.unpack_from("<II8s32s", image, app + APP_DESC)
    if magic != 0xABCD5432:
        raise ValueError("không đọc được phiên bản trong app")
    parts = [
        ("bootloader.bin", 0, image[:image_length(image, 0)]),
        ("partition-table.bin", 0x8000, image[0x8000:0x8C00]),
        ("otadata.bin", otadata, image[otadata:otadata + 0x2000]),
        ("app.bin", app, image[app:app + image_length(image, app)]),
        ("assets.bin", assets, image[assets:]),
    ]
    if any(not data for _, _, data in parts):
        raise ValueError("thiếu một phần của flash")
    return version.split(b"\0")[0].decode(), parts


def write_json(path: Path, data: dict) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(data, ensure_ascii=False, indent=1) + "\n", encoding="utf-8", newline="\n")


def build(releases: Path, out: Path, version: str, notes: dict[str, str], released: str, variants=None) -> Path:
    root = out / PRODUCT
    if (root / version).exists():
        raise ValueError(f"{root / version} đã có. Một phiên bản đã phát hành thì không ghi đè, hãy tăng PROJECT_VER")
    boards, updates, files = [], {}, {}
    for variant in variants or VARIANTS:
        source = releases / f"v{version}_makersg-{variant}.zip"
        with zipfile.ZipFile(source) as z:
            image = z.read("merged-binary.bin")
        inside, parts = split(image)
        if inside != version:
            raise ValueError(f"{source.name}: app bên trong là bản {inside}")
        entries = []
        for name, address, data in parts:
            path = f"{version}/{variant}/{name}"
            files[path] = data
            entries.append({"path": path, "address": address, "size": len(data), "sha256": hashlib.sha256(data).hexdigest()})
        boards.append({"id": variant, "chip": CHIP["name"], "flashMb": CHIP["flash_mb"], "parts": entries})
        updates[variant] = {"version": version, "url": f"{BASE_URL}/{version}/{variant}/app.bin", "size": entries[3]["size"],
                            "notes_vi": notes["vi"], "notes_en": notes["en"]}
    for path, data in files.items():
        (root / path).parent.mkdir(parents=True, exist_ok=True)
        (root / path).write_bytes(data)
    write_json(root / "latest.json", {"version": version, "released": released, "notes": notes, "boards": boards})
    for variant, update in updates.items():
        write_json(root / "ota" / f"{variant}.json", update)
    return root


def main() -> None:
    sys.stdout.reconfigure(encoding="utf-8")
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--releases", type=Path, default=REPO / "releases")
    ap.add_argument("--out", type=Path, default=REPO / "releases/ota")
    ap.add_argument("--notes-vi", required=True, help="có gì mới, hiện trên màn của máy")
    ap.add_argument("--notes-en", required=True)
    ap.add_argument("--date", default=datetime.date.today().isoformat())
    a = ap.parse_args()
    for text in (a.notes_vi, a.notes_en):
        if len(text) > MAX_NOTES:
            raise SystemExit(f"Phần có gì mới dài quá {MAX_NOTES} ký tự, màn 2.8 inch không hiện hết")
    version = re.search(r'^set\(PROJECT_VER "([\d.]+)"\)', (REPO / "CMakeLists.txt").read_text(encoding="utf-8"), re.MULTILINE).group(1)
    root = build(a.releases, a.out, version, {"vi": a.notes_vi, "en": a.notes_en}, a.date)
    size = sum(p.stat().st_size for p in (root / version).rglob("*.bin"))
    print(f"Bản {version}: {len(VARIANTS)} board, {size / 1e6:.1f} MB ở {root}")


if __name__ == "__main__":
    main()
