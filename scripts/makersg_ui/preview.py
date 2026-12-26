"""Dựng và chạy giao diện MakerSG trên máy tính, xuất ảnh PNG từng màn.

    python scripts/makersg_ui/preview.py --lvgl <managed_components/lvgl__lvgl> --out <thư mục> [--gcc C:/msys64/ucrt64/bin]

Cần gcc và Pillow. Mã LVGL lấy từ managed_components của một lần build firmware. Trả mã khác 0 nếu có kiểm tra không đạt.
"""
import argparse
import os
import pathlib
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

from PIL import Image

HERE = pathlib.Path(__file__).resolve().parent
UI = HERE.parents[1] / "main/boards/makersg/ui"


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    ap = argparse.ArgumentParser()
    ap.add_argument("--lvgl", type=pathlib.Path, required=True)
    ap.add_argument("--out", type=pathlib.Path, required=True)
    ap.add_argument("--gcc", default="C:/msys64/ucrt64/bin")
    a = ap.parse_args()
    obj = a.out / "obj"
    obj.mkdir(parents=True, exist_ok=True)
    env = {**os.environ, "PATH": a.gcc + os.pathsep + os.environ["PATH"]}
    # makersg_display.h gọi các header của firmware; ở đây chúng đều trỏ về stubs.h
    stub = a.out / "stub"
    for n in ("esp_app_desc.h", "esp_timer.h", "wifi_manager.h", "application.h", "assets/lang_config.h", "audio_codec.h", "backlight.h", "board.h",
              "display/lvgl_display/lvgl_theme.h", "mcp_server.h", "settings.h", "wifi_board.h"):
        f = stub / n
        f.parent.mkdir(parents=True, exist_ok=True)
        if not f.exists():
            f.write_text('#include "stubs.h"\n', encoding="utf-8")
    flags = ["-O1", "-DLV_CONF_INCLUDE_SIMPLE", "-DMAKERSG_UI_PC", f"-I{HERE}", f"-I{a.lvgl}", f"-I{a.lvgl}/src", f"-I{UI}", f"-I{stub}"]
    src = [p for p in (a.lvgl / "src").rglob("*.c") if "drivers" not in p.parts]
    src += [UI / "fonts.c", *UI.glob("sprites_*.cc"), UI / "makersg_ui.cc", HERE / "preview.cc", HERE / "flow_test.cc"]
    head = max(p.stat().st_mtime for p in [HERE / "lv_conf.h", HERE / "stubs.h", *UI.glob("*.h")])

    def build(p):
        lv = a.lvgl in p.parents
        o = obj / ("_".join(p.relative_to(a.lvgl if lv else HERE.parents[1]).parts) + ".o")
        newest = max(p.stat().st_mtime, (HERE / "lv_conf.h").stat().st_mtime if lv else head)
        if o.exists() and o.stat().st_mtime > newest:
            return o, ""
        cpp = p.suffix == ".cc"
        r = subprocess.run([f"{a.gcc}/{'g++' if cpp else 'gcc'}.exe", *(["-std=gnu++23", "-Wall", "-Wextra"] if cpp else ["-w"]), *flags, "-c", str(p), "-o", str(o)],
                           env=env, capture_output=True, text=True, encoding="utf-8", errors="replace")
        if r.returncode:
            o.unlink(missing_ok=True)
        return o if not r.returncode else None, r.stderr

    with ThreadPoolExecutor(max(2, (os.cpu_count() or 4) - 2)) as ex:
        res = list(ex.map(build, src))
    for _, e in res:
        if e:
            print(e[:4000])
    if any(o is None for o, _ in res):
        sys.exit("Biên dịch lỗi")
    exe = a.out / "preview.exe"
    rsp = a.out / "obj.rsp"
    rsp.write_text("\n".join('"' + str(o).replace("\\", "/") + '"' for o, _ in res), encoding="utf-8")
    subprocess.run([f"{a.gcc}/g++.exe", f"@{rsp}", "-o", str(exe), "-static"], env=env, check=True)
    shots = a.out / "shots"
    shots.mkdir(exist_ok=True)
    r = subprocess.run([str(exe), str(shots)], env=env, capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=300)
    print(r.stdout[-6000:], r.stderr[-2000:])
    en = subprocess.run([str(exe), str(a.out), "en"], env=env, capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=300)
    print("tiếng Anh:", "ĐẠT" if en.returncode == 0 else en.stdout[-3000:])
    for p in a.out.glob("*.ppm"):
        p.unlink()
    for p in shots.glob("*.ppm"):
        with Image.open(p) as im:
            im.save(p.with_suffix(".png"))
        p.unlink()
    sys.exit(r.returncode or en.returncode)


if __name__ == "__main__":
    main()
