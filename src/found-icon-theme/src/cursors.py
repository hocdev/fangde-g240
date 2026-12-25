"""Original vector X11 cursor generator and Xcursor (Xcur) binary packer.

Generates both:
  - Found     (dark pointer: dark body + white outline)
  - FoundSnow (light pointer: white body + dark outline)
with complete X11 / GTK / Qt / CSS cursor name coverage and 12-frame spinners.
"""

from dataclasses import dataclass
import math
import struct
import zlib

CURSOR_SIZES = (24, 32, 48)
SPINNER_FRAMES = 12
SPINNER_DELAY_MS = 55


@dataclass(frozen=True)
class CursorPalette:
    fill: str
    stroke: str
    accent: str
    danger: str
    ok: str


DARK_CURSOR = CursorPalette(
    fill="#181e26",
    stroke="#ffffff",
    accent="#14b8a6",
    danger="#ef4444",
    ok="#22c55e",
)

LIGHT_CURSOR = CursorPalette(
    fill="#ffffff",
    stroke="#181e26",
    accent="#0d9488",
    danger="#dc2626",
    ok="#16a34a",
)


def _csvg(body: str) -> str:
    return (
        '<svg xmlns="http://www.w3.org/2000/svg" width="32" height="32" '
        f'viewBox="0 0 32 32">{body}</svg>\n'
    )


def _arrow_shape(c: CursorPalette) -> str:
    return (
        f'<path d="M5 3.5L5 25L10.4 19.8L14.2 27.6L17.4 26L13.6 18.4L21 18.2Z" '
        f'fill="{c.fill}" stroke="{c.stroke}" stroke-width="1.8" stroke-linejoin="round"/>'
    )


def _badge(cx: float, cy: float, bg: str, glyph: str) -> str:
    return (
        f'<circle cx="{cx}" cy="{cy}" r="6.2" fill="{bg}" stroke="#ffffff" stroke-width="1.3"/>'
        + glyph
    )


def _spinner_ring(cx: float, cy: float, r: float, frame: int, c: CursorPalette) -> str:
    angle = (360.0 / SPINNER_FRAMES) * frame
    return (
        f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="{c.fill}" fill-opacity="0.88" '
        f'stroke="{c.stroke}" stroke-width="1.5"/>'
        f'<g transform="rotate({angle:.1f} {cx} {cy})">'
        f'<path d="M{cx} {cy - r * 0.62:.2f} A{r * 0.62:.2f} {r * 0.62:.2f} 0 0 1 '
        f'{cx + r * 0.62:.2f} {cy}" fill="none" stroke="{c.accent}" '
        f'stroke-width="2.4" stroke-linecap="round"/>'
        f'<path d="M{cx} {cy + r * 0.62:.2f} A{r * 0.62:.2f} {r * 0.62:.2f} 0 0 1 '
        f'{cx - r * 0.62:.2f} {cy}" fill="none" stroke="{c.stroke}" stroke-opacity="0.65" '
        f'stroke-width="2.0" stroke-linecap="round"/>'
        "</g>"
    )


def _double_arrow_body(c: CursorPalette, angle: float) -> str:
    return (
        f'<g transform="rotate({angle} 16 16)">'
        f'<path d="M16 3.5L21.5 9.8H18V22.2H21.5L16 28.5L10.5 22.2H14V9.8H10.5Z" '
        f'fill="{c.fill}" stroke="{c.stroke}" stroke-width="1.6" stroke-linejoin="round"/>'
        "</g>"
    )


def _edge_resize_body(c: CursorPalette, angle: float) -> str:
    return (
        f'<g transform="rotate({angle} 16 16)">'
        f'<rect x="7" y="4" width="18" height="3.2" rx="1.2" fill="{c.fill}" '
        f'stroke="{c.stroke}" stroke-width="1.3"/>'
        f'<path d="M16 9.5L22 16.5H18V26.5H14V16.5H10Z" fill="{c.fill}" '
        f'stroke="{c.stroke}" stroke-width="1.5" stroke-linejoin="round"/>'
        "</g>"
    )


def _single_arrow_body(c: CursorPalette, angle: float) -> str:
    return (
        f'<g transform="rotate({angle} 16 16)">'
        f'<path d="M16 5L22.5 13.5H18.2V26.5H13.8V13.5H9.5Z" fill="{c.fill}" '
        f'stroke="{c.stroke}" stroke-width="1.6" stroke-linejoin="round"/>'
        "</g>"
    )


def _angle_body(c: CursorPalette, angle: float) -> str:
    return (
        f'<g transform="rotate({angle} 16 16)">'
        f'<path d="M8 22V8H22V12H12V22Z" fill="{c.fill}" stroke="{c.stroke}" '
        f'stroke-width="1.6" stroke-linejoin="round"/>'
        "</g>"
    )


def _tee_body(c: CursorPalette, angle: float) -> str:
    return (
        f'<g transform="rotate({angle} 16 16)">'
        f'<path d="M7 8H25V12H18V24H14V12H7Z" fill="{c.fill}" stroke="{c.stroke}" '
        f'stroke-width="1.6" stroke-linejoin="round"/>'
        "</g>"
    )


def build_canonical_cursors(c: CursorPalette) -> dict[str, tuple[tuple[int, int], list[str]]]:
    """Return canonical cursor definitions: key -> ((xhot_32, yhot_32), [svg_frames])."""
    out: dict[str, tuple[tuple[int, int], list[str]]] = {}

    # Core pointers
    out["left_ptr"] = ((5, 4), [_csvg(_arrow_shape(c))])
    out["right_ptr"] = (
        (27, 4),
        [_csvg(f'<g transform="translate(32 0) scale(-1 1)">{_arrow_shape(c)}</g>')],
    )

    # Text / I-beam
    out["xterm"] = (
        (16, 16),
        [_csvg(
            f'<path d="M11 5H21M11 27H21M16 5V27" fill="none" stroke="{c.stroke}" '
            f'stroke-width="4.4" stroke-linecap="round"/>'
            f'<path d="M11 5H21M11 27H21M16 5V27" fill="none" stroke="{c.fill}" '
            f'stroke-width="2.2" stroke-linecap="round"/>'
        )],
    )
    out["vertical-text"] = (
        (16, 16),
        [_csvg(
            f'<g transform="rotate(90 16 16)">'
            f'<path d="M11 5H21M11 27H21M16 5V27" fill="none" stroke="{c.stroke}" '
            f'stroke-width="4.4" stroke-linecap="round"/>'
            f'<path d="M11 5H21M11 27H21M16 5V27" fill="none" stroke="{c.fill}" '
            f'stroke-width="2.2" stroke-linecap="round"/></g>'
        )],
    )

    # Hands (pointer, open grab, closed grabbing)
    out["hand2"] = (
        (12, 4),
        [_csvg(
            f'<path d="M11.5 4.5A2 2 0 0 1 15.5 4.5V13H17.2A1.8 1.8 0 0 1 19.5 14.5V14'
            f'A1.8 1.8 0 0 1 22.8 15V15.5A1.8 1.8 0 0 1 25.5 17V22C25.5 25.8 22.5 28 18 28'
            f'H14.5C11.5 28 9.2 26 7.8 23.2L5.2 18.2A1.8 1.8 0 0 1 8.2 16.2L11.5 19Z" '
            f'fill="{c.fill}" stroke="{c.stroke}" stroke-width="1.6" stroke-linejoin="round"/>'
        )],
    )
    out["hand1"] = (
        (15, 14),
        [_csvg(
            f'<path d="M10 13V8.5A1.7 1.7 0 0 1 13.4 8.5V13M13.4 13V7A1.7 1.7 0 0 1 16.8 7V13'
            f'M16.8 13V8A1.7 1.7 0 0 1 20.2 8V13M20.2 13V10.5A1.7 1.7 0 0 1 23.6 10.5V20'
            f'C23.6 24.5 20.5 27.5 16 27.5H13.5C10 27.5 7.5 24.8 6.8 20.8L5.8 16'
            f'A1.6 1.6 0 0 1 9 15.2L10 17.5Z" '
            f'fill="{c.fill}" stroke="{c.stroke}" stroke-width="1.6" stroke-linejoin="round"/>'
        )],
    )
    out["grabbing"] = (
        (15, 16),
        [_csvg(
            f'<path d="M9.5 13A2 2 0 0 1 13.5 13A2 2 0 0 1 17.5 13A2 2 0 0 1 21.5 13'
            f'A2 2 0 0 1 24.5 15V21C24.5 25 21.2 27.5 16.5 27.5H14C10.2 27.5 7.5 24.8 7.5 20.5'
            f'V16A2 2 0 0 1 9.5 14Z" '
            f'fill="{c.fill}" stroke="{c.stroke}" stroke-width="1.6" stroke-linejoin="round"/>'
        )],
    )

    # Crosses & Plus & Cell
    out["cross"] = (
        (16, 16),
        [_csvg(
            f'<path d="M16 4V28M4 16H28" stroke="{c.stroke}" stroke-width="4.2" stroke-linecap="round"/>'
            f'<path d="M16 4V28M4 16H28" stroke="{c.fill}" stroke-width="2.0" stroke-linecap="round"/>'
        )],
    )
    out["tcross"] = (
        (16, 16),
        [_csvg(
            f'<path d="M16 5V13M16 19V27M5 16H13M19 16H27" stroke="{c.stroke}" stroke-width="3.6" stroke-linecap="round"/>'
            f'<path d="M16 5V13M16 19V27M5 16H13M19 16H27" stroke="{c.fill}" stroke-width="1.8" stroke-linecap="round"/>'
            f'<circle cx="16" cy="16" r="1.4" fill="{c.accent}"/>'
        )],
    )
    out["plus"] = (
        (16, 16),
        [_csvg(
            f'<path d="M13.5 5H18.5V13.5H27V18.5H18.5V27H13.5V18.5H5V13.5H13.5Z" '
            f'fill="{c.fill}" stroke="{c.stroke}" stroke-width="1.5" stroke-linejoin="round"/>'
        )],
    )
    out["cell"] = out["plus"]

    # Move / All-scroll
    out["all-scroll"] = (
        (16, 16),
        [_csvg(
            f'<path d="M16 3L20.5 8.5H17.8V14.2H23.5V11.5L29 16L23.5 20.5V17.8H17.8V23.5'
            f'H20.5L16 29L11.5 23.5H14.2V17.8H8.5V20.5L3 16L8.5 11.5V14.2H14.2V8.5H11.5Z" '
            f'fill="{c.fill}" stroke="{c.stroke}" stroke-width="1.4" stroke-linejoin="round"/>'
        )],
    )
    out["move"] = out["all-scroll"]
    out["pointer-move"] = (
        (5, 4),
        [_csvg(
            _arrow_shape(c)
            + _badge(
                23, 23, c.accent,
                '<path d="M23 19.5V26.5M19.5 23H26.5" stroke="#ffffff" stroke-width="1.8" stroke-linecap="round"/>',
            )
        )],
    )

    # Double arrows (resize)
    out["sb_v_double_arrow"] = ((16, 16), [_csvg(_double_arrow_body(c, 0))])
    out["sb_h_double_arrow"] = ((16, 16), [_csvg(_double_arrow_body(c, 90))])
    out["bd_double_arrow"] = ((16, 16), [_csvg(_double_arrow_body(c, -45))])
    out["fd_double_arrow"] = ((16, 16), [_csvg(_double_arrow_body(c, 45))])

    # Edge & corner resizes
    out["top_side"] = ((16, 6), [_csvg(_edge_resize_body(c, 0))])
    out["right_side"] = ((26, 16), [_csvg(_edge_resize_body(c, 90))])
    out["bottom_side"] = ((16, 26), [_csvg(_edge_resize_body(c, 180))])
    out["left_side"] = ((6, 16), [_csvg(_edge_resize_body(c, 270))])
    out["top_left_corner"] = ((8, 8), [_csvg(_edge_resize_body(c, -45))])
    out["top_right_corner"] = ((24, 8), [_csvg(_edge_resize_body(c, 45))])
    out["bottom_right_corner"] = ((24, 24), [_csvg(_edge_resize_body(c, 135))])
    out["bottom_left_corner"] = ((8, 24), [_csvg(_edge_resize_body(c, 225))])

    # Scrollbar single arrows, angles, tees
    out["sb_up_arrow"] = ((16, 6), [_csvg(_single_arrow_body(c, 0))])
    out["sb_right_arrow"] = ((26, 16), [_csvg(_single_arrow_body(c, 90))])
    out["sb_down_arrow"] = ((16, 26), [_csvg(_single_arrow_body(c, 180))])
    out["sb_left_arrow"] = ((6, 16), [_csvg(_single_arrow_body(c, 270))])
    out["ul_angle"] = ((9, 9), [_csvg(_angle_body(c, 0))])
    out["ur_angle"] = ((23, 9), [_csvg(_angle_body(c, 90))])
    out["lr_angle"] = ((23, 23), [_csvg(_angle_body(c, 180))])
    out["ll_angle"] = ((9, 23), [_csvg(_angle_body(c, 270))])
    out["top_tee"] = ((16, 10), [_csvg(_tee_body(c, 0))])
    out["right_tee"] = ((22, 16), [_csvg(_tee_body(c, 90))])
    out["bottom_tee"] = ((16, 22), [_csvg(_tee_body(c, 180))])
    out["left_tee"] = ((10, 16), [_csvg(_tee_body(c, 270))])

    # Badged pointer cursors
    out["context-menu"] = (
        (5, 4),
        [_csvg(
            _arrow_shape(c)
            + f'<rect x="17.5" y="18.5" width="11" height="10" rx="1.6" fill="{c.fill}" stroke="{c.stroke}" stroke-width="1.3"/>'
            f'<path d="M20 21.5H26M20 24H26M20 26.5H24" stroke="{c.stroke}" stroke-width="1.2" stroke-linecap="round"/>'
        )],
    )
    out["question_arrow"] = (
        (5, 4),
        [_csvg(
            _arrow_shape(c)
            + _badge(
                23, 23, "#0284c7",
                '<path d="M21 20.6A2.2 2.2 0 1 1 24.4 22.4C23.5 23 23 23.4 23 24.4" '
                'fill="none" stroke="#ffffff" stroke-width="1.7" stroke-linecap="round"/>'
                '<circle cx="23" cy="26.5" r="0.95" fill="#ffffff"/>',
            )
        )],
    )
    out["dnd-copy"] = (
        (5, 4),
        [_csvg(
            _arrow_shape(c)
            + _badge(
                23, 23, c.ok,
                '<path d="M23 19.6V26.4M19.6 23H26.4" stroke="#ffffff" stroke-width="2.0" stroke-linecap="round"/>',
            )
        )],
    )
    out["dnd-link"] = (
        (5, 4),
        [_csvg(
            _arrow_shape(c)
            + _badge(
                23, 23, "#0284c7",
                '<path d="M20.5 25.5L25.5 20.5M21.5 20.5H25.5V24.5" fill="none" stroke="#ffffff" '
                'stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"/>',
            )
        )],
    )
    out["link"] = out["dnd-link"]
    out["dnd-ask"] = out["question_arrow"]
    out["dnd-move"] = (
        (5, 4),
        [_csvg(
            _arrow_shape(c)
            + f'<rect x="17" y="18" width="11.5" height="10" rx="1.6" fill="{c.fill}" stroke="{c.stroke}" stroke-width="1.4"/>'
        )],
    )
    out["dnd-none"] = out["dnd-move"]
    out["dnd-no-drop"] = (
        (5, 4),
        [_csvg(
            _arrow_shape(c)
            + _badge(
                23, 23, c.danger,
                '<path d="M20 20L26 26" stroke="#ffffff" stroke-width="2.0" stroke-linecap="round"/>',
            )
        )],
    )
    out["crossed_circle"] = (
        (16, 16),
        [_csvg(
            f'<circle cx="16" cy="16" r="10.5" fill="{c.danger}" stroke="#ffffff" stroke-width="1.8"/>'
            f'<circle cx="16" cy="16" r="6.8" fill="none" stroke="#ffffff" stroke-width="2.2"/>'
            '<path d="M11.2 11.2L20.8 20.8" stroke="#ffffff" stroke-width="2.4" stroke-linecap="round"/>'
        )],
    )

    # Utility & tool cursors
    out["pencil"] = (
        (6, 26),
        [_csvg(
            f'<path d="M6 26L8.5 18.5L22.5 4.5L27.5 9.5L13.5 23.5Z" fill="{c.fill}" '
            f'stroke="{c.stroke}" stroke-width="1.6" stroke-linejoin="round"/>'
            f'<path d="M19.5 7.5L24.5 12.5" stroke="{c.stroke}" stroke-width="1.4"/>'
        )],
    )
    out["color-picker"] = (
        (6, 26),
        [_csvg(
            f'<path d="M6 26L9.5 20L19 10.5L21.5 13L12 22.5Z" fill="{c.fill}" '
            f'stroke="{c.stroke}" stroke-width="1.6" stroke-linejoin="round"/>'
            f'<path d="M17.5 9L22.5 4L28 9.5L23 14.5Z" fill="{c.accent}" stroke="{c.stroke}" stroke-width="1.4"/>'
        )],
    )
    out["zoom-in"] = (
        (13, 13),
        [_csvg(
            f'<circle cx="13.5" cy="13.5" r="8.2" fill="{c.fill}" stroke="{c.stroke}" stroke-width="1.8"/>'
            f'<path d="M19.5 19.5L27 27" stroke="{c.stroke}" stroke-width="4.2" stroke-linecap="round"/>'
            f'<path d="M19.5 19.5L27 27" stroke="{c.fill}" stroke-width="2.2" stroke-linecap="round"/>'
            f'<path d="M13.5 9.8V17.2M9.8 13.5H17.2" stroke="{c.stroke}" stroke-width="2.0" stroke-linecap="round"/>'
        )],
    )
    out["zoom-out"] = (
        (13, 13),
        [_csvg(
            f'<circle cx="13.5" cy="13.5" r="8.2" fill="{c.fill}" stroke="{c.stroke}" stroke-width="1.8"/>'
            f'<path d="M19.5 19.5L27 27" stroke="{c.stroke}" stroke-width="4.2" stroke-linecap="round"/>'
            f'<path d="M19.5 19.5L27 27" stroke="{c.fill}" stroke-width="2.2" stroke-linecap="round"/>'
            f'<path d="M9.8 13.5H17.2" stroke="{c.stroke}" stroke-width="2.0" stroke-linecap="round"/>'
        )],
    )
    out["dotbox"] = (
        (16, 16),
        [_csvg(
            f'<rect x="6" y="6" width="20" height="20" rx="2" fill="none" stroke="{c.stroke}" stroke-width="3.4"/>'
            f'<rect x="6" y="6" width="20" height="20" rx="2" fill="none" stroke="{c.fill}" stroke-width="1.8" stroke-dasharray="3 2"/>'
            f'<circle cx="16" cy="16" r="2.2" fill="{c.accent}" stroke="{c.stroke}" stroke-width="0.9"/>'
        )],
    )
    out["circle"] = (
        (16, 16),
        [_csvg(
            f'<circle cx="16" cy="16" r="9.5" fill="none" stroke="{c.stroke}" stroke-width="3.8"/>'
            f'<circle cx="16" cy="16" r="9.5" fill="none" stroke="{c.fill}" stroke-width="2.0"/>'
        )],
    )
    out["X_cursor"] = (
        (16, 16),
        [_csvg(
            f'<path d="M7 7L25 25M25 7L7 25" stroke="{c.stroke}" stroke-width="5.2" stroke-linecap="round"/>'
            f'<path d="M7 7L25 25M25 7L7 25" stroke="{c.fill}" stroke-width="2.8" stroke-linecap="round"/>'
        )],
    )

    # Animated 12-frame watch & left_ptr_watch spinners
    out["watch"] = (
        (16, 16),
        [_csvg(_spinner_ring(16, 16, 11.2, i, c)) for i in range(SPINNER_FRAMES)],
    )
    out["left_ptr_watch"] = (
        (5, 4),
        [_csvg(_arrow_shape(c) + _spinner_ring(22.5, 22.5, 7.2, i, c)) for i in range(SPINNER_FRAMES)],
    )
    return out


# Canonical cursor name -> symlinks for Found (dark pointer)
FOUND_CURSOR_SYMLINKS: dict[str, str] = {
    "00008160000006810000408080010102": "v_double_arrow",
    "028006030e0e7ebffc7f7070c0600140": "h_double_arrow",
    "03b6e0fcb3499374a867c041f52298f0": "crossed_circle",
    "08e8e1c95fe2fc01f976f1e063a24ccd": "left_ptr_watch",
    "1081e37283d90000800003c07f3ef6bf": "copy",
    "14fef782d02440884392942c11205230": "sb_h_double_arrow",
    "2870a09082c103050810ffdffffe0204": "sb_v_double_arrow",
    "3085a0e285430894940527032f8b26df": "link",
    "3ecb610c1bf2410f44200f48c40d3599": "left_ptr_watch",
    "4498f0e0c1937ffe01fd06f973665830": "move",
    "5c6cd98b3f3ebcb1f9c7f1c204630408": "question_arrow",
    "6407b0e94181790501fd1e167b474872": "copy",
    "640fb0e74195791501fd1ed57b41487f": "link",
    "9081237383d90e509aa00f00170e968f": "move",
    "9d800788f1b08800ae810202380a0822": "hand2",
    "alias": "dnd-link",
    "arrow": "left_ptr",
    "c7088f0f3e6c8088236ef8e1e3e70000": "bd_double_arrow",
    "col-resize": "sb_h_double_arrow",
    "copy": "dnd-copy",
    "cross_reverse": "cross",
    "crosshair": "cross",
    "d9ce0ab605698f320427677b458ad60b": "question_arrow",
    "default": "left_ptr",
    "diamond_cross": "cross",
    "dot_box_mask": "dotbox",
    "double_arrow": "sb_v_double_arrow",
    "draft_large": "right_ptr",
    "draft_small": "right_ptr",
    "draped_box": "dotbox",
    "e-resize": "right_side",
    "e29285e634086352946a0e7090d73106": "hand2",
    "ew-resize": "sb_h_double_arrow",
    "fcf1c3c7cd4491d801f1e1c78f100000": "fd_double_arrow",
    "fleur": "all-scroll",
    "grab": "hand1",
    "h_double_arrow": "sb_h_double_arrow",
    "hand": "hand2",
    "help": "question_arrow",
    "icon": "dotbox",
    "left_ptr_help": "question_arrow",
    "n-resize": "top_side",
    "ne-resize": "top_right_corner",
    "nesw-resize": "fd_double_arrow",
    "no-drop": "dnd-no-drop",
    "not-allowed": "crossed_circle",
    "ns-resize": "sb_v_double_arrow",
    "nw-resize": "top_left_corner",
    "nwse-resize": "bd_double_arrow",
    "pirate": "X_cursor",
    "pointer": "hand",
    "progress": "left_ptr_watch",
    "row-resize": "sb_v_double_arrow",
    "s-resize": "bottom_side",
    "se-resize": "bottom_right_corner",
    "size_all": "fleur",
    "size_bdiag": "fd_double_arrow",
    "size_fdiag": "bd_double_arrow",
    "size_hor": "h_double_arrow",
    "size_ver": "v_double_arrow",
    "sw-resize": "bottom_left_corner",
    "target": "dotbox",
    "text": "xterm",
    "top_left_arrow": "left_ptr",
    "v_double_arrow": "sb_v_double_arrow",
    "w-resize": "left_side",
    "wait": "watch",
}


# Pure-Python PNG -> RGBA decoder (stdlib only) + Xcursor binary packer
def decode_png_rgba(png_bytes: bytes) -> tuple[int, int, bytes]:
    """Decode an 8-bit PNG into (width, height, straight_rgba_bytes)."""
    if png_bytes[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError("Invalid PNG header")
    pos = 8
    w = h = bd = ct = 0
    idat = bytearray()
    while pos < len(png_bytes):
        length, ctype = struct.unpack(">I4s", png_bytes[pos : pos + 8])
        chunk = png_bytes[pos + 8 : pos + 8 + length]
        pos += 12 + length
        if ctype == b"IHDR":
            w, h, bd, ct = struct.unpack(">IIBB", chunk[:10])
        elif ctype == b"IDAT":
            idat.extend(chunk)
        elif ctype == b"IEND":
            break
    if bd != 8 or ct not in (0, 2, 4, 6):
        raise ValueError(f"Unsupported PNG format: bit_depth={bd}, color_type={ct}")

    bpp = {0: 1, 2: 3, 4: 2, 6: 4}[ct]
    stride = w * bpp
    raw = zlib.decompress(bytes(idat))
    prev = bytearray(stride)
    out = bytearray(w * h * 4)

    for y in range(h):
        row_start = y * (stride + 1)
        ftype = raw[row_start]
        row = bytearray(raw[row_start + 1 : row_start + 1 + stride])
        if ftype == 1:
            for i in range(bpp, stride):
                row[i] = (row[i] + row[i - bpp]) & 0xFF
        elif ftype == 2:
            for i in range(stride):
                row[i] = (row[i] + prev[i]) & 0xFF
        elif ftype == 3:
            for i in range(stride):
                a = row[i - bpp] if i >= bpp else 0
                row[i] = (row[i] + ((a + prev[i]) >> 1)) & 0xFF
        elif ftype == 4:
            for i in range(stride):
                a = row[i - bpp] if i >= bpp else 0
                b = prev[i]
                c = prev[i - bpp] if i >= bpp else 0
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                pr = a if (pa <= pb and pa <= pc) else (b if pb <= pc else c)
                row[i] = (row[i] + pr) & 0xFF
        prev = row

        dst = y * w * 4
        if ct == 6:
            out[dst : dst + w * 4] = row
        elif ct == 2:
            for x in range(w):
                out[dst + x * 4 : dst + x * 4 + 3] = row[x * 3 : x * 3 + 3]
                out[dst + x * 4 + 3] = 255
        elif ct == 4:
            for x in range(w):
                g, a = row[x * 2], row[x * 2 + 1]
                out[dst + x * 4 : dst + x * 4 + 4] = bytes((g, g, g, a))
        elif ct == 0:
            for x in range(w):
                g = row[x]
                out[dst + x * 4 : dst + x * 4 + 4] = bytes((g, g, g, 255))
    return w, h, bytes(out)


def pack_xcursor(images: list[tuple[int, int, int, int, int, int, bytes]]) -> bytes:
    """Pack cursor frames into an X11 Xcursor ('Xcur') binary blob.

    Each tuple in `images` is:
        (nominal_size, width, height, xhot, yhot, delay_ms, straight_rgba_bytes)
    """
    XCUR_IMAGE_TYPE = 0xFFFD0002
    ntoc = len(images)
    offset = 16 + ntoc * 12

    toc = bytearray()
    chunks = bytearray()
    for nominal, w, h, xhot, yhot, delay_ms, rgba in images:
        toc.extend(struct.pack("<III", XCUR_IMAGE_TYPE, nominal, offset))
        pix = bytearray(w * h * 4)
        # Convert straight RGBA -> premultiplied BGRA (little-endian ARGB uint32)
        for i in range(0, len(rgba), 4):
            r, g, b, a = rgba[i], rgba[i + 1], rgba[i + 2], rgba[i + 3]
            if a == 255:
                pix[i] = b
                pix[i + 1] = g
                pix[i + 2] = r
                pix[i + 3] = 255
            elif a > 0:
                pix[i] = (b * a + 127) // 255
                pix[i + 1] = (g * a + 127) // 255
                pix[i + 2] = (r * a + 127) // 255
                pix[i + 3] = a
        chunk_hdr = struct.pack(
            "<IIIIIIIII",
            36,               # chunk header size
            XCUR_IMAGE_TYPE,  # chunk type
            nominal,          # nominal size (subtype)
            1,                # image chunk version
            w,
            h,
            xhot,
            yhot,
            delay_ms,
        )
        chunks.extend(chunk_hdr)
        chunks.extend(pix)
        offset += len(chunk_hdr) + len(pix)

    file_hdr = struct.pack("<4sIII", b"Xcur", 16, 0x00010000, ntoc)
    return bytes(file_hdr + toc + chunks)
