"""Hình nhân vật của giao diện MakerSG: nhân vật MakerSG (mặt lục giác) và Đôi mắt.

Mỗi hình là SVG phẳng. build_assets.py tách theo lớp màu rồi đổi thành mặt nạ cho LVGL.
Ba màu trong nét mặt: currentColor (nét chính), var(--bad) (đỏ), var(--br) (xanh).
"""

EMOTIONS = [
    "neutral", "happy", "laughing", "funny", "sad", "angry", "crying", "loving", "embarrassed", "surprised", "shocked",
    "thinking", "winking", "cool", "relaxed", "delicious", "kissy", "confident", "sleepy", "silly", "confused",
]


def st(d, w=9, c="currentColor"):
    return f'<path d="{d}" fill="none" stroke="{c}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"/>'


def bar(x, y=94, h=32):
    return f'<rect x="{x-7}" y="{y-h//2}" width="14" height="{h}" rx="7" fill="currentColor"/>'


def arcup(x, y=96):
    return st(f"M{x-13} {y+6} Q{x} {y-16} {x+13} {y+6}")


def arcdn(x, y=94):
    return st(f"M{x-13} {y-4} Q{x} {y+14} {x+13} {y-4}")


def ringeye(x, y=94, r=14, p=5, dx=0, dy=0):
    return (f'<circle cx="{x}" cy="{y}" r="{r}" fill="none" stroke="currentColor" stroke-width="7"/>'
            f'<circle cx="{x+dx}" cy="{y+dy}" r="{p}" fill="currentColor"/>')


def heart(x, y, s=1.0):
    def k(a, b):
        return f"{x+a*s:.1f} {y+b*s:.1f}"
    return (f'<path fill="var(--bad)" d="M{k(0,16)} C{k(-22,2)} {k(-18,-15)} {k(-8,-15)} C{k(-3,-15)} {k(0,-11)} {k(0,-8)} '
            f'C{k(0,-11)} {k(3,-15)} {k(8,-15)} C{k(18,-15)} {k(22,2)} {k(0,16)} Z"/>')


def drop(x, y):
    return (f'<path fill="var(--br)" d="M{x} {y-12} C{x+4} {y-4} {x+8} {y} {x+8} {y+5} A8 8 0 0 1 {x-8} {y+5} '
            f'C{x-8} {y} {x-4} {y-4} {x} {y-12} Z"/>')


L, R = 71, 129
TINY = st("M90 132 Q100 139 110 132", 8)
SMILE = st("M80 127 Q100 150 120 127")
GRIN = '<path d="M74 122 H126 Q124 154 100 154 Q76 154 74 122 Z" fill="currentColor"/>'
FLAT = st("M86 136 H114")
FROWN = st("M82 143 Q100 123 118 143")
SMALL_O = '<ellipse cx="100" cy="137" rx="8" ry="10" fill="currentColor"/>'
BIG_O = '<ellipse cx="100" cy="138" rx="13" ry="16" fill="currentColor"/>'
SMIRK = st("M86 137 Q106 141 118 126")
WAVY = st("M78 136 Q86 126 93 134 T108 134 T122 132", 8)
TONGUE = '<path d="M90 137 V150 A10 10 0 0 0 110 150 V137 Z" fill="var(--bad)"/>' + st("M78 128 Q100 146 122 128")
KISS = st("M96 124 Q110 126 99 134 Q110 141 96 146", 7)

# tên -> (mắt và chi tiết, miệng, tâm miệng để co lại lúc nói)
FACE = {
    "neutral": (bar(L) + bar(R), TINY, 135),
    "happy": (bar(L) + bar(R), SMILE, 135),
    "laughing": (st("M60 84 L82 94 L60 104") + st("M140 84 L118 94 L140 104"), GRIN, 128),
    "funny": (arcup(L) + arcup(R) + drop(50, 116) + drop(150, 116), GRIN, 128),
    "sad": (bar(L, 100, 22) + bar(R, 100, 22) + st("M58 82 L82 72", 7) + st("M142 82 L118 72", 7), FROWN, 136),
    "angry": (bar(L, 102, 22) + bar(R, 102, 22) + st("M56 76 L84 88") + st("M144 76 L116 88"), FROWN, 136),
    "crying": (arcdn(L, 88) + arcdn(R, 88) + st(f"M{L} 104 V132", 10, "var(--br)") + st(f"M{R} 104 V132", 10, "var(--br)"), BIG_O, 138),
    "loving": (heart(L, 94, 1.05) + heart(R, 94, 1.05), SMILE, 135),
    "embarrassed": (ringeye(L, 90, 12, 4) + ringeye(R, 90, 12, 4) + st("M52 118 H66", 8, "var(--bad)") + st("M134 118 H148", 8, "var(--bad)"), FLAT, 136),
    "surprised": (bar(L, 94, 26) + bar(R, 94, 26) + st("M60 70 Q71 62 82 70", 7) + st("M118 70 Q129 62 140 70", 7), SMALL_O, 137),
    "shocked": (ringeye(L, 90, 16, 5) + ringeye(R, 90, 16, 5), BIG_O, 138),
    "thinking": (bar(L, 96, 24) + bar(R, 96, 24) + st("M118 72 Q130 62 142 70", 7) + st("M60 78 H82", 7), st("M88 138 L112 133"), 135),
    "winking": (bar(L) + arcup(R), SMILE, 135),
    "cool": ('<path fill="currentColor" d="M46 80 H154 V88 H147 V96 A17 17 0 0 1 113 96 V88 H87 V96 A17 17 0 0 1 53 96 V88 H46 Z"/>', SMIRK, 134),
    "relaxed": (arcdn(L) + arcdn(R), SMILE, 135),
    "delicious": (arcup(L) + arcup(R), TONGUE, 135),
    "kissy": (bar(L) + arcup(R) + heart(136, 138, .8), KISS, 135),
    "confident": (st("M58 86 H84") + st("M116 86 H142") + bar(L, 97, 20) + bar(R, 97, 20), SMIRK, 134),
    "sleepy": (arcdn(L, 98) + arcdn(R, 98) + st("M126 50 H140 L126 66 H140", 6, "var(--br)"), SMALL_O, 137),
    "silly": (ringeye(L, 92, 14, 5) + st("M140 84 L118 94 L140 104"), TONGUE, 135),
    "confused": (ringeye(L, 92, 14, 5, 4, -4) + bar(R, 96, 18), WAVY, 132),
}

# (tỉ lệ, tâm dọc) để nét mặt nằm gọn trong khung
FIT_A = {"thinking": (1.0, 110), "sleepy": (1.0, 106), "sad": (1.12, 110), "angry": (1.12, 110), "surprised": (1.08, 106), "shocked": (1.14, 112),
         "funny": (1.05, 112), "embarrassed": (1.1, 112), "cool": (1.12, 110), "silly": (1.14, 114), "delicious": (1.16, 114), "kissy": (1.12, 112),
         "confused": (1.14, 112), "confident": (1.14, 112), "crying": (1.12, 114)}
FACE_LAYERS = ["eyes", "blink", "mouth", "talk", "red", "blue"]


def _only(svg, keep):
    for c in ("currentColor", "var(--bad)", "var(--br)"):
        svg = svg.replace(f'"{c}"', '"#000"' if c == keep else '"none"')
    return svg


def _squash(svg, y, k):
    return f'<g transform="translate(0 {y}) scale(1 {k}) translate(0 -{y})">{svg}</g>'


def face_layer(name, layer):
    eyes, mouth, my = FACE[name]
    s, cy = FIT_A.get(name, (1.24, 112))
    if layer == "eyes":
        g = _only(eyes, "currentColor")
    elif layer == "blink":
        g = _squash(_only(eyes, "currentColor"), 94, .12)
    elif layer == "mouth":
        g = _only(mouth, "currentColor")
    elif layer == "talk":
        g = _squash(_only(mouth, "currentColor"), my, .45)
    else:
        g = _only(eyes + mouth, "var(--bad)" if layer == "red" else "var(--br)")
    return f'<g transform="translate(100 104) scale({s}) translate(-100 -{cy})">{g}</g>'


# ---------- MakerSG (mặt lục giác), khung 200 x 200 ----------
HEX = "M100 14 L174 57 L174 143 L100 186 L26 143 L26 57 Z"
HEX_OPEN = "M139 37 L100 14 L26 57 L26 143 L100 186 L174 143 L174 88"
SPIN = 12


def _ring(d=HEX, extra="", w=10):
    return f'<path d="{d}" fill="none" stroke="#000" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round" {extra}/>'


PARTS_A = {
    "fill": f'<path d="{HEX}" fill="#000"/>', "ring": _ring(), "open": _ring(HEX_OPEN),
    "echo": f'<g transform="translate(100 100) scale(1.13) translate(-100 -100)">{_ring(w=4)}</g>',
    **{f"spin{i}": _ring(extra=f'pathLength="120" stroke-dasharray="30 90" stroke-dashoffset="{-i*120//SPIN}"') for i in range(SPIN)},
}

# ---------- Đôi mắt, khung 280 x 150, tâm mắt ở x = 76 và 204 ----------
# Mỗi mắt vẽ quanh gốc toạ độ, bên phải là bên trái lật gương. Chỗ cắt mí dùng mask của SVG.
EL, ER = 76, 204
_K = 'fill="none" stroke="#fff" stroke-linecap="round" stroke-linejoin="round"'


def _pill(w, h, y=0):
    return f'<rect x="{-w/2}" y="{y-h/2}" width="{w}" height="{h}" rx="{min(w, h)*.42:.0f}" fill="#fff"/>'


EYE = {
    "full": _pill(82, 108), "wide": _pill(94, 122), "mini": _pill(54, 66, 6),
    "up": f'<path d="M-36 24 Q0 -50 36 24" {_K} stroke-width="26"/>', "down": f'<path d="M-38 -4 Q0 38 38 -4" {_K} stroke-width="18"/>',
    "half": _pill(86, 50, 20), "smile": _pill(84, 104) + '<ellipse cy="66" rx="64" ry="42" fill="#000"/>',
    "squint": f'<path d="M-28 -36 L26 0 L-28 36" {_K} stroke-width="24"/>',
    "angry": _pill(84, 100) + '<path d="M-60 -66 H54 V2 L-60 -46 Z" fill="#000"/>', "sad": _pill(84, 100) + '<path d="M60 -66 H-54 V0 L60 -44 Z" fill="#000"/>',
    "round": '<circle r="50" fill="none" stroke="#fff" stroke-width="18"/><circle r="14" fill="#fff"/>',
    "lid": _pill(86, 100) + '<rect x="-60" y="-70" width="120" height="66" fill="#000"/>', "glass": '<path d="M-54 -40 H54 V0 Q50 44 6 44 H-6 Q-50 44 -54 0 Z" fill="#fff"/>',
    "heart": "", "listen": _pill(96, 126),
}
# tên -> (mắt trái, mắt phải, chi tiết thêm)
EYES = {
    "neutral": ("full", "full", ""), "happy": ("smile", "smile", ""), "laughing": ("squint", "squint", ""),
    "funny": ("up", "up", drop(14, 92) + drop(266, 92)), "sad": ("sad", "sad", ""), "angry": ("angry", "angry", ""),
    "crying": ("down", "down", st("M76 112 V138", 14, "var(--br)") + st("M204 112 V138", 14, "var(--br)")),
    "loving": ("heart", "heart", heart(EL, 78, 2.7) + heart(ER, 78, 2.7)),
    "embarrassed": ("mini", "mini", st("M30 128 H76", 12, "var(--bad)") + st("M204 128 H250", 12, "var(--bad)")), "surprised": ("wide", "wide", ""),
    "shocked": ("round", "round", ""), "thinking": ("half", "full", ""), "winking": ("full", "up", ""),
    "cool": ("glass", "glass", ""), "relaxed": ("up", "up", ""),
    "delicious": ("up", "up", '<path d="M122 106 H158 V122 A18 18 0 0 1 122 122 Z" fill="var(--bad)"/>'),
    "kissy": ("full", "up", heart(140, 124, 1.1)), "confident": ("lid", "lid", ""),
    "sleepy": ("down", "down", st("M232 14 H262 L232 46 H262", 10, "var(--br)")), "silly": ("round", "squint", ""), "confused": ("full", "mini", ""),
    "listen": ("listen", "listen", ""),
}


def eyes_layer(name, layer):
    left, right, extra = EYES[name]
    if layer in ("red", "blue"):
        return _only(extra, "var(--bad)" if layer == "red" else "var(--br)")
    k = .1 if layer == "blink" else 1
    if layer in ("mouth", "talk"):
        return ""
    bridge = '<rect x="108" y="38" width="64" height="16" fill="#fff"/>' if left == "glass" else ""
    ident = f"{name}_{layer}"
    return (f'<mask id="{ident}" maskUnits="userSpaceOnUse" x="-40" y="-40" width="360" height="230"><g transform="translate({EL} 75) scale(1 {k})">{EYE[left]}</g>'
            f'<g transform="translate({ER} 75) scale(-1 {k})">{EYE[right]}</g>{bridge}</mask><rect x="-40" y="-40" width="360" height="230" fill="#000" mask="url(#{ident})"/>')


LOGO = ('<path d="M426 109 L139 280 L139 656 L420 838 L702 659 L702 446 L653 476 L653 628 L419 776 L188 628 L188 347 L437 499 L651 369 L651 431 '
        'L702 402 L702 275 L438 437 L212 297 L424 168 L599 274 L649 245 Z M253 644 L302 672 L302 554 L428 646 L591 539 L591 477 L427 582 L253 459 Z"/>')

# Biểu tượng nét kiểu Lucide (giấy phép ISC), vẽ trong khung 24 x 24
ICONS = {
    "wifi": '<path d="M2 8.8a15 15 0 0 1 20 0M5 12.9a10 10 0 0 1 14 0M8.5 16.4a5 5 0 0 1 7 0M12 20h.01"/>',
    "nowifi": '<path d="M12 20h.01M8.5 16.4a5 5 0 0 1 7 0M5 12.9a10 10 0 0 1 5.2-2.7M19 12.9a10 10 0 0 0-2-1.5M2 8.8a15 15 0 0 1 4.2-2.6M22 8.8a15 15 0 0 0-11.3-3.8M2 2l20 20"/>',
    "mic": '<path d="M12 2a3 3 0 0 0-3 3v7a3 3 0 0 0 6 0V5a3 3 0 0 0-3-3ZM19 10v2a7 7 0 0 1-14 0v-2M12 19v3"/>',
    "talk": '<path d="M4 10v4M8 6v12M12 3v18M16 7v10M20 10v4"/>',
    "dots": '<path stroke-width="4" d="M5 12h.01M12 12h.01M19 12h.01"/>',
    "volume": '<path d="M11 5 6 9H2v6h4l5 4ZM15.5 8.5a5 5 0 0 1 0 7M19 5a10 10 0 0 1 0 14"/>',
    "mute": '<path d="M11 5 6 9H2v6h4l5 4ZM22 9l-6 6M16 9l6 6"/>',
    "sun": '<circle cx="12" cy="12" r="4"/><path d="M12 2v2M12 20v2M4.9 4.9l1.4 1.4M17.7 17.7l1.4 1.4M2 12h2M20 12h2M4.9 19.1l1.4-1.4M17.7 6.3l1.4-1.4"/>',
    "sliders": '<path d="M4 21v-7M4 10V3M12 21v-9M12 8V3M20 21v-5M20 12V3M1 14h6M9 8h6M17 16h6"/>',
    "moon": '<path d="M12 3a6 6 0 0 0 9 9 9 9 0 1 1-9-9Z"/>',
    "rotate": '<path d="M21 12a9 9 0 1 1-9-9c2.5 0 4.9 1 6.7 2.7L21 8M21 3v5h-5"/>',
    "back": '<path d="m15 18-6-6 6-6"/>',
    "bolt": '<path fill="#000" d="M13 2 4 14h7l-1 8 9-12h-7Z"/>',
}

# Hình nhỏ để chọn nhân vật trong cài đặt: (khung, nội dung). Vẽ một màu.
PREVIEWS = {
    "hexagon": ("0 0 200 200", _ring(w=14) + "".join(face_layer("happy", k) for k in ("eyes", "mouth"))),
    "eyes": ("20 -40 240 240", eyes_layer("neutral", "eyes")),
}
