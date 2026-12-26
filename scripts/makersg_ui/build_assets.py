"""Sinh hình và phông chữ cho giao diện MakerSG (main/boards/makersg/ui/).

    python scripts/makersg_ui/build_assets.py --fonts <thư mục chứa TTF> [--chrome <chrome.exe>]

Cần Pillow, numpy và Google Chrome (dùng để vẽ SVG). Thư mục phông có HankenGrotesk.ttf, là file
HankenGrotesk[wght].ttf lấy từ github.com/google/fonts (ofl/hankengrotesk).

Mỗi lớp hình là mặt nạ 16 mức, nén theo loạt: một byte gồm 4 bit mức và 4 bit (độ dài - 1).
"""
import argparse
import pathlib
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

import numpy as np
from PIL import Image, ImageFont

import art

REPO = pathlib.Path(__file__).resolve().parents[2]
OUT = REPO / "main/boards/makersg/ui"
PAD = 14
NOTE = "// Sinh bằng scripts/makersg_ui/build_assets.py. Đừng sửa tay.\n"

# tên bộ, nhân vật, bề ngang (điểm ảnh), hướng màn dùng tới
SETS = [("hex_big", "hex", 186, "land"), ("hex_mid", "hex", 148, "land"), ("hex_small", "hex", 78, "land"),
        ("eyes_big", "eyes", 280, "land"), ("eyes_mid", "eyes", 200, "land"), ("eyes_small", "eyes", 90, "land"),
        ("hex_big", "hex", 250, "port"), ("hex_mid", "hex", 190, "port"), ("eyes_big", "eyes", 300, "port"), ("eyes_mid", "eyes", 240, "port")]
VIEW = {"hex": (200, 200, 0, 0), "eyes": (280, 150, 0, 0)}


def shoot(chrome, html, w, h):
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
        tmp = pathlib.Path(tmp)
        (tmp / "p.html").write_text(html, encoding="utf-8")
        subprocess.run([chrome, "--headless=new", "--disable-gpu", "--hide-scrollbars", "--force-device-scale-factor=1", "--default-background-color=00000000",
                        f"--window-size={w},{h}", f"--user-data-dir={tmp / 'prof'}", f"--screenshot={tmp / 'o.png'}", (tmp / "p.html").as_uri()],
                       check=True, capture_output=True, timeout=120)
        with Image.open(tmp / "o.png") as im:
            a = np.array(im.convert("RGBA"))[:, :, 3]
    if a.shape != (h, w):
        raise SystemExit(f"Chrome chụp sai cỡ: {a.shape}, cần {(h, w)}")
    return a


def raster(chrome, cells, w, h):
    """cells: danh sách nội dung <svg>…</svg> cỡ (w+2*PAD, h+2*PAD); trả về mảng mức 0..15."""
    cw, ch = w + 2 * PAD, h + 2 * PAD
    cols = max(1, 3000 // cw)
    rows = -(-len(cells) // cols)
    body = "".join(f'<div style="position:absolute;left:{i%cols*cw}px;top:{i//cols*ch}px;width:{cw}px;height:{ch}px">{c}</div>' for i, c in enumerate(cells))
    a = shoot(chrome, f"<!doctype html><style>*{{margin:0}}svg{{display:block}}</style>{body}", cols * cw, rows * ch)
    q = np.rint(a / 17.0).astype(np.uint8)
    return [q[i // cols * ch:i // cols * ch + ch, i % cols * cw:i % cols * cw + cw] for i in range(len(cells))]


def rle(px):
    out = bytearray()
    px = px.ravel()
    i = 0
    while i < len(px):
        n = 1
        while n < 16 and i + n < len(px) and px[i + n] == px[i]:
            n += 1
        out.append(int(px[i]) << 4 | (n - 1))
        i += n
    return bytes(out)


class Blob:
    def __init__(self):
        self.data = bytearray()

    def add(self, m):
        ys, xs = np.nonzero(m)
        if not len(ys):
            return "{0, 0, 0, 0, 0}"
        y0, y1, x0, x1 = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1
        off = len(self.data)
        self.data += rle(m[y0:y1, x0:x1])
        return f"{{{x1-x0}, {y1-y0}, {x0-PAD}, {y0-PAD}, {off}}}"

    def c(self, name):
        rows = [", ".join(f"0x{b:02x}" for b in self.data[i:i + 24]) for i in range(0, len(self.data), 24)]
        return f"static const uint8_t {name}[] = {{\n    " + ",\n    ".join(rows) + ",\n};\n"


def svg(inner, char, w, h):
    vw, vh, vx, vy = VIEW[char]
    k = vw / w
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{w+2*PAD}" height="{h+2*PAD}" '
            f'viewBox="{vx-PAD*k} {vy-PAD*k} {vw+2*PAD*k} {vh+2*PAD*k}">{inner}</svg>')


def build_set(chrome, name, char, w):
    vw, vh, _, _ = VIEW[char]
    h = round(w * vh / vw)
    parts = art.PARTS_A if char == "hex" else {"listen": art.eyes_layer("listen", "eyes"), "listen_blink": art.eyes_layer("listen", "blink")}
    face = art.face_layer if char == "hex" else art.eyes_layer
    cells = [svg(p, char, w, h) for p in parts.values()]
    cells += [svg(face(e, lay), char, w, h) for e in art.EMOTIONS for lay in art.FACE_LAYERS]
    ms = raster(chrome, cells, w, h)
    blob = Blob()
    rows = [blob.add(m) for m in ms]
    n = len(parts)
    s = f"\n// {name}: {w} x {h}\n" + blob.c(f"{name}_data")
    s += f"static const Sprite {name}_parts[] = {{\n" + "".join(f"    {r},  // {k}\n" for k, r in zip(parts, rows)) + "};\n"
    s += f"static const Sprite {name}_faces[][kFaceLayerCount] = {{\n"
    for i, e in enumerate(art.EMOTIONS):
        s += "    {" + ", ".join(rows[n + i * 6:n + i * 6 + 6]) + f"}},  // {e}\n"
    s += "};\n" + f"const ActorSet k{''.join(x.title() for x in name.split('_'))} = {{{w}, {h}, {name}_data, {name}_parts, {name}_faces}};\n"
    return s, len(blob.data)


def build_icons(chrome):
    blob, s = Blob(), ""
    rows = []
    for px in (20, 24):
        cells = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{px+2*PAD}" height="{px+2*PAD}" viewBox="{-PAD*24/px} {-PAD*24/px} {24+2*PAD*24/px} {24+2*PAD*24/px}" '
                 f'fill="none" stroke="#000" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">{v}</svg>' for v in art.ICONS.values()]
        rows.append([blob.add(m) for m in raster(chrome, cells, px, px)])
    small = {}
    for px in (44, 68):
        cells = []
        for box, body in art.PREVIEWS.values():
            x, y, w, h = map(float, box.split())
            k = w / px
            cells.append(f'<svg xmlns="http://www.w3.org/2000/svg" width="{px+2*PAD}" height="{px+2*PAD}" viewBox="{x-PAD*k} {y-PAD*k} {w+2*PAD*k} {h+2*PAD*k}">{body}</svg>')
        small[px] = [blob.add(m) for m in raster(chrome, cells, px, px)]
    lw, lh = 78, 100
    k = 584 / lw
    logo = f'<svg xmlns="http://www.w3.org/2000/svg" width="{lw+2*PAD}" height="{lh+2*PAD}" viewBox="{129-PAD*k} {99-PAD*k} {584+2*PAD*k} {(lh+2*PAD)*k}">{art.LOGO}</svg>'
    logo = blob.add(raster(chrome, [logo], lw, lh)[0])
    s += blob.c("icon_data") + "const uint8_t* const kIconData = icon_data;\n"
    for px, r in zip((20, 24), rows):
        s += f"const Sprite kIcons{px}[] = {{\n" + "".join(f"    {x},  // {n}\n" for n, x in zip(art.ICONS, r)) + "};\n"
    for px, r in small.items():
        s += f"const Sprite kPreviews{px}[] = {{\n" + "".join(f"    {x},  // {n}\n" for n, x in zip(art.PREVIEWS, r)) + "};\n"
    return s + f"const Sprite kLogo = {logo};\n", len(blob.data)


# ---------- phông ----------
VN = "".join(chr(c) for c in [*range(0x20, 0x7f), *range(0xa0, 0x100), 0x102, 0x103, 0x110, 0x111, 0x128, 0x129, 0x168, 0x169, 0x1a0, 0x1a1, 0x1af, 0x1b0,
                              *range(0x1ea0, 0x1efa), 0x2013, 0x2014, 0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2026, 0x20ab])
H = "HankenGrotesk.ttf"
# Chữ sáng trên nền tối ở cỡ nhỏ dùng nét 450 thay vì 400 cho đỡ mảnh.
FONTS = [("text_22", H, 450, 22, 30, VN), ("text_18", H, 450, 18, 25, VN), ("bold_20", H, 600, 20, 27, VN), ("bold_16", H, 600, 16, 24, VN),
         ("big_24", H, 600, 24, 32, VN), ("title_24", H, 700, 24, 32, VN), ("clock_34", H, 700, 34, 40, "0123456789:"),
         ("clock_52", H, 700, 52, 56, "0123456789:"), ("clock_88", H, 700, 88, 92, "0123456789:"), ("code_38", H, 600, 38, 44, "0123456789 ")]

def build_font(folder, name, file, weight, size, lh, chars):
    f = ImageFont.truetype(str(folder / file), size, layout_engine=ImageFont.Layout.BASIC)
    if weight:
        f.set_variation_by_axes([weight])
    asc, desc = f.getmetrics()
    base = lh - round((lh - (asc + desc)) / 2 + asc)
    bits, dsc, codes, missing = bytearray(), [], [], f.getmask("\uffff").getbbox()
    for ch in sorted(set(chars)):
        x0, y0, x1, y1 = f.getbbox(ch, anchor="ls")
        w, h = x1 - x0, y1 - y0
        adv = round(f.getlength(ch) * 16)
        if w <= 0 or h <= 0 or not ch.strip("\u00a0 "):
            dsc.append((len(bits), adv, 0, 0, 0, 0))
        else:
            im = Image.new("L", (w, h))
            from PIL import ImageDraw
            ImageDraw.Draw(im).text((-x0, -y0), ch, font=f, fill=255, anchor="ls")
            q = np.rint(np.array(im) / 17.0).astype(np.uint8)
            ys, xs = np.nonzero(q)
            if not len(ys):
                raise SystemExit(f"{file}: ký tự U+{ord(ch):04X} vẽ ra rỗng")
            q = q[ys.min():ys.max() + 1, xs.min():xs.max() + 1]
            ox, oy = x0 + int(xs.min()), -(y0 + int(ys.max()) + 1)
            p = q.ravel()
            if len(p) % 2:
                p = np.append(p, 0)
            dsc.append((len(bits), adv, q.shape[1], q.shape[0], ox, oy))
            bits += (p[0::2] << 4 | p[1::2]).astype(np.uint8).tobytes()
        codes.append(ord(ch))
    sym = f"font_makersg_{name}"
    rows = [", ".join(f"0x{b:02x}" for b in bits[i:i + 24]) for i in range(0, len(bits), 24)]
    c = f"\n// {file} {size} px, {len(codes)} ký tự\nstatic const uint8_t {name}_bitmap[] = {{\n    " + ",\n    ".join(rows) + ",\n};\n"
    c += f"static const lv_font_fmt_txt_glyph_dsc_t {name}_dsc[] = {{\n    {{.bitmap_index = 0, .adv_w = 0, .box_w = 0, .box_h = 0, .ofs_x = 0, .ofs_y = 0}},\n"
    c += "".join("    {.bitmap_index = %d, .adv_w = %d, .box_w = %d, .box_h = %d, .ofs_x = %d, .ofs_y = %d},\n" % d for d in dsc) + "};\n"
    c += f"static const uint16_t {name}_list[] = {{" + ", ".join(str(x - codes[0]) for x in codes) + "};\n"
    c += (f"static const lv_font_fmt_txt_cmap_t {name}_cmap[] = {{{{.range_start = {codes[0]}, .range_length = {codes[-1]-codes[0]+1}, .glyph_id_start = 1, "
          f".unicode_list = {name}_list, .glyph_id_ofs_list = NULL, .list_length = {len(codes)}, .type = LV_FONT_FMT_TXT_CMAP_SPARSE_TINY}}}};\n")
    c += (f"static const lv_font_fmt_txt_dsc_t {name}_font_dsc = {{.glyph_bitmap = {name}_bitmap, .glyph_dsc = {name}_dsc, .cmaps = {name}_cmap, .kern_dsc = NULL, "
          f".kern_scale = 0, .cmap_num = 1, .bpp = 4, .kern_classes = 0, .bitmap_format = 0}};\n")
    c += (f"const lv_font_t {sym} = {{.get_glyph_dsc = lv_font_get_glyph_dsc_fmt_txt, .get_glyph_bitmap = lv_font_get_bitmap_fmt_txt, .line_height = {lh}, .base_line = {base}, "
          f".subpx = LV_FONT_SUBPX_NONE, .underline_position = -2, .underline_thickness = 1, .dsc = &{name}_font_dsc}};\n")
    return c, len(bits)


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    ap = argparse.ArgumentParser()
    ap.add_argument("--fonts", type=pathlib.Path)
    ap.add_argument("--chrome", default=r"C:\Program Files\Google\Chrome\Application\chrome.exe")
    a = ap.parse_args()
    with ThreadPoolExecutor(4) as ex:
        sets = list(ex.map(lambda s: build_set(a.chrome, *s[:3]), SETS))
        icons, n = build_icons(a.chrome)
    for d in ("land", "port"):
        mine = [r for r, s in zip(sets, SETS) if s[3] == d]
        (OUT / f"sprites_{d}.cc").write_text(NOTE + f'#include "makersg_ui_config.h"\n#if MAKERSG_UI_{d.upper()}\n#include "sprites.h"\n\nnamespace makersg_ui::{d} {{\n' +
                                            "".join(c for c, _ in mine) + f"\n}}  // namespace makersg_ui::{d}\n#endif\n", encoding="utf-8", newline="\n")
        print(d, sum(k for _, k in mine), "byte")
    (OUT / "sprites_icons.cc").write_text(NOTE + '#include "sprites.h"\n\nnamespace makersg_ui {\n' + icons + "\n}  // namespace makersg_ui\n", encoding="utf-8", newline="\n")
    print("icons", n, "byte")
    names = lambda d: "".join(f"    k{x[0].upper()}{x[1:]},\n" for x in d)
    (OUT / "sprites_index.h").write_text(NOTE + "#pragma once\n\nnamespace makersg_ui {\n\n" +
                                         "enum PartHex {\n" + names(["Hex" + "".join(w.title() for w in k.split("_")) for k in art.PARTS_A]) + "};\n" +
                                         "enum PartEyes {\n    kEyesListen,\n    kEyesListenBlink,\n};\n" +
                                         "enum FaceLayer {\n" + names(["Face" + k.title() for k in art.FACE_LAYERS]) + "    kFaceLayerCount,\n};\n" +
                                         "enum Icon {\n" + names(["Icon" + "".join(w.title() for w in k.split("_")) for k in art.ICONS]) + "};\n\n" +
                                         f"constexpr int kSpinFrames = {art.SPIN};\nconstexpr int kEmotionCount = {len(art.EMOTIONS)};\n" +
                                         "constexpr const char* kEmotions[kEmotionCount] = {\n" + "".join(f'    "{e}",\n' for e in art.EMOTIONS) + "};\n\n}  // namespace makersg_ui\n",
                                         encoding="utf-8", newline="\n")
    if a.fonts:
        fs = [build_font(a.fonts, *f) for f in FONTS]
        (OUT / "fonts.c").write_text(NOTE + "// Hanken Grotesk: giấy phép OFL 1.1, xem licenses/.\n#include <lvgl.h>\n" + "".join(c for c, _ in fs), encoding="utf-8", newline="\n")
        print("fonts", sum(k for _, k in fs), "byte")


if __name__ == "__main__":
    main()
