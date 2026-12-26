"""Đóng gói lại zip firmware MakerSG kèm giấy phép.

Zip do scripts/build.py tạo chỉ có merged-binary.bin. Firmware chứa mã MIT, Apache-2.0 và
thư viện của Espressif, các giấy phép này yêu cầu kèm nội dung giấy phép khi phát hành.

    python scripts/makersg_package.py <zip vào> <zip ra> --components <managed_components> --idf <esp-idf>
"""

import argparse
import re
import sys
import zipfile
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
LICENSE_NAME = re.compile(r"^(licen[cs]e|copying|notice)", re.IGNORECASE)
RULE = "=" * 78
# Phông và biểu tượng đã đổi sang ảnh, nằm thẳng trong mã giao diện MakerSG
UI_LICENSES = REPO / "main/boards/makersg/ui/licenses"


def read_text(path: Path) -> str:
    return path.read_text(encoding="utf-8", errors="replace").strip()


def manifest_field(component: Path, field: str) -> str:
    manifest = component / "idf_component.yml"
    if not manifest.is_file():
        return ""
    match = re.search(rf"^{field}:\s*(.+)$", read_text(manifest), re.MULTILINE)
    return match.group(1).strip().strip("'\"") if match else ""


def license_files(component: Path) -> list[Path]:
    return sorted(p for p in component.iterdir() if p.is_file() and LICENSE_NAME.match(p.name))


def third_party_text(components: Path, idf: Path) -> str:
    folders = sorted(p for p in components.iterdir() if p.is_dir())
    if not folders:
        raise ValueError(f"không có thư viện nào trong {components}")

    index: list[str] = []
    # Nhiều thư viện dùng chung nguyên văn Apache-2.0: in một lần, liệt kê các thư viện dùng nó.
    bodies: dict[str, list[str]] = {read_text(idf / "LICENSE"): ["ESP-IDF"]}
    for folder in folders:
        name = folder.name.replace("__", "/")
        title = f"{name} {manifest_field(folder, 'version')}".strip()
        declared = manifest_field(folder, "license")
        files = license_files(folder)
        if not files and not declared:
            raise ValueError(f"{name}: không có file giấy phép và cũng không khai giấy phép")
        for path in files:
            bodies.setdefault(read_text(path), []).append(title)
        note = "" if files else " (thư viện không kèm file giấy phép, ghi theo idf_component.yml)"
        index.append(f"- {title}: {declared or 'xem nội dung bên dưới'}{note}")

    for path in sorted(UI_LICENSES.glob("*.txt")):
        kind, _, title = path.stem.partition("-")
        bodies.setdefault(read_text(path), []).append(f"{title} (giao diện MakerSG)")
        index.append(f"- {title} (phông, biểu tượng của giao diện MakerSG): {kind}")

    parts = [
        "GIẤY PHÉP CỦA THƯ VIỆN BÊN THỨ BA",
        "Danh sách gồm mọi thư viện tải về khi build; không phải thư viện nào cũng nằm trong file nạp.",
        "\n".join(index),
    ]
    for body, users in bodies.items():
        parts.append(f"{RULE}\nDùng cho: {', '.join(users)}\n{RULE}\n\n{body}")
    return "\n\n".join(parts) + "\n"


def package(source: Path, target: Path, components: Path, idf: Path) -> None:
    if source.resolve() == target.resolve():
        raise ValueError("zip ra phải khác zip vào")
    with zipfile.ZipFile(source) as archive:
        if archive.namelist() != ["merged-binary.bin"]:
            raise ValueError(f"{source.name}: chỉ được chứa merged-binary.bin")
        firmware = archive.read("merged-binary.bin")
    third_party = third_party_text(components, idf)

    target.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(target, "w", compression=zipfile.ZIP_DEFLATED) as archive:
        archive.writestr("merged-binary.bin", firmware)
        archive.write(REPO / "LICENSE", "LICENSE")
        archive.write(REPO / "NOTICE.md", "NOTICE.md")
        archive.writestr("THIRD-PARTY-LICENSES.txt", third_party.encode("utf-8"))


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawTextHelpFormatter)
    parser.add_argument("source", type=Path)
    parser.add_argument("target", type=Path)
    parser.add_argument("--components", type=Path, required=True)
    parser.add_argument("--idf", type=Path, required=True)
    args = parser.parse_args()
    package(args.source, args.target, args.components, args.idf)
    return 0


if __name__ == "__main__":
    sys.exit(main())
