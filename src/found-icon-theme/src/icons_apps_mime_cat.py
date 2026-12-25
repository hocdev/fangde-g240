"""Original vector categories, mimetypes, and core apps icons for Found & FoundDark."""

from palette import ThemePalette, grad_d, grad_v, svg_wrap

MIME_SIZES = [16, 22, 24, 32, 48]
APP_SIZES = [16, 22, 24, 32, 48, 64, 128]


def _stroke(color: str, width: float = 1.8) -> str:
    return (
        f'fill="none" stroke="{color}" stroke-width="{width}" '
        f'stroke-linecap="round" stroke-linejoin="round"'
    )


# Pure-vector 6x8 uppercase pixel-stroke glyphs (font-free for slim containers)
_LETTER_PATHS: dict[str, str] = {
    "A": "M0 8L2.8 0L5.6 8M1 5.6H4.6",
    "B": "M0.5 0H3.5A1.8 1.8 0 0 1 3.5 3.8H0.5ZM0.5 3.8H3.8A2 2 0 0 1 3.8 8H0.5Z",
    "D": "M0.5 0H2.8C4.8 0 5.5 1.6 5.5 4S4.8 8 2.8 8H0.5Z",
    "E": "M5 0H0.6V8H5M0.6 4H4.2",
    "F": "M5 0H0.6V8M0.6 4H4.2",
    "G": "M5.2 1.6A2.6 3.5 0 1 0 5.2 6.4V4.4H3",
    "I": "M1 0H4.6M2.8 0V8M1 8H4.6",
    "M": "M0.4 8V0L2.8 4.4L5.2 0V8",
    "O": "M2.8 0A2.5 4 0 1 0 2.8 8A2.5 4 0 1 0 2.8 0Z",
    "P": "M0.6 8V0H3.4A2.1 2.1 0 0 1 3.4 4.2H0.6",
    "S": "M4.8 1.4C4.4 0.3 3.4 0 2.5 0C1.2 0 0.6 0.8 0.6 1.8C0.6 3.2 2 3.5 3.1 4C4.3 4.5 5 5 5 6.2C5 7.3 4.1 8 2.7 8C1.6 8 0.8 7.5 0.5 6.5",
    "U": "M0.6 0V5.2A2.2 2.6 0 0 0 5 5.2V0",
    "V": "M0.4 0L2.8 8L5.2 0",
    "Z": "M0.5 0H5.1L0.5 8H5.1",
}


def _badge_vector_text(text: str, cx: float, cy: float) -> str:
    step = 7.4
    start_x = cx - ((len(text) - 1) * step + 5.6) / 2.0
    y0 = cy - 4.0
    parts = []
    for i, ch in enumerate(text):
        d = _LETTER_PATHS[ch]
        parts.append(
            f'<path d="{d}" transform="translate({start_x + i * step:.1f} {y0:.1f})" '
            f'fill="none" stroke="#ffffff" stroke-width="1.45" '
            f'stroke-linecap="round" stroke-linejoin="round"/>'
        )
    return "".join(parts)


def _doc_svg(p: ThemePalette, badge_bg: str, badge_text: str, extra: str = "") -> str:
    defs = grad_v("pg", p.paper_top, p.paper_bot)
    badge = ""
    if badge_text:
        badge = (
            f'<rect x="11" y="34" width="32" height="14" rx="3" fill="{badge_bg}"/>'
            + _badge_vector_text(badge_text, 27.0, 41.0)
        )
    body = (
        f'<path d="M14 8H39L50 19V54A3 3 0 0 1 47 57H14A3 3 0 0 1 11 54V11'
        f'A3 3 0 0 1 14 8Z" fill="url(#pg)" stroke="{p.paper_stroke}" stroke-width="1.3"/>'
        f'<path d="M39 8V19H50Z" fill="{p.paper_fold}" stroke="{p.paper_stroke}" stroke-width="1"/>'
        + extra
        + badge
    )
    return svg_wrap(body, 64, "0 0 64 64", defs)


def build_category_icons(p: ThemePalette) -> dict[str, tuple[str, list[int], bool]]:
    """Return all 9 Start Menu category icons (24px white/light glyphs)."""
    c = p.panel_fg
    icons: dict[str, tuple[str, list[int], bool]] = {}

    icons["applications-accessories"] = (
        svg_wrap(
            f'<path d="M16.5 4.5L19.5 7.5L9.2 17.8L5 19L6.2 14.8Z" {_stroke(c, 1.7)}/>'
            f'<path d="M14 7L17 10" {_stroke(c, 1.5)}/>',
            24,
        ),
        [24], True,
    )
    icons["applications-games"] = (
        svg_wrap(
            f'<rect x="3" y="7.5" width="18" height="10" rx="5" {_stroke(c, 1.7)}/>'
            f'<path d="M7.8 10.5V14.5M5.8 12.5H9.8" {_stroke(c, 1.6)}/>'
            f'<circle cx="15.5" cy="11.4" r="1" fill="{c}"/>'
            f'<circle cx="17.5" cy="13.4" r="1" fill="{c}"/>',
            24,
        ),
        [24], True,
    )
    icons["applications-graphics"] = (
        svg_wrap(
            f'<path d="M12 4A8 8 0 1 0 12 20C13.6 20 14.5 19 14.5 17.8C14.5 17.1 14.2 16.5 14.2 16'
            f'C14.2 15.2 14.8 14.8 15.6 14.8H17.2A3.8 3.8 0 0 0 21 11A7.5 7.5 0 0 0 12 4Z" '
            f'{_stroke(c, 1.65)}/>'
            f'<circle cx="8.2" cy="11" r="1.2" fill="{c}"/>'
            f'<circle cx="10.8" cy="7.8" r="1.2" fill="{c}"/>'
            f'<circle cx="15" cy="8.2" r="1.2" fill="{c}"/>',
            24,
        ),
        [24], True,
    )
    icons["applications-internet"] = (
        svg_wrap(
            f'<circle cx="12" cy="12" r="8.2" {_stroke(c, 1.7)}/>'
            f'<ellipse cx="12" cy="12" rx="3.8" ry="8.2" {_stroke(c, 1.5)}/>'
            f'<path d="M4.2 9.5H19.8M4.2 14.5H19.8" {_stroke(c, 1.5)}/>',
            24,
        ),
        [24], True,
    )
    icons["applications-multimedia"] = (
        svg_wrap(
            f'<circle cx="12" cy="12" r="8.2" {_stroke(c, 1.7)}/>'
            f'<path d="M10 8.5L16.2 12L10 15.5Z" fill="{c}"/>',
            24,
        ),
        [24], True,
    )
    icons["applications-office"] = (
        svg_wrap(
            f'<path d="M6.5 4H14L18 8V19.5A1 1 0 0 1 17 20.5H6.5A1 1 0 0 1 5.5 19.5V5'
            f'A1 1 0 0 1 6.5 4Z" {_stroke(c, 1.7)}/>'
            f'<path d="M9 11.5H15M9 15H13.5" {_stroke(c, 1.6)}/>',
            24,
        ),
        [24], True,
    )
    icons["applications-other"] = (
        svg_wrap(
            f'<rect x="4" y="4" width="6.5" height="6.5" rx="1.4" {_stroke(c, 1.7)}/>'
            f'<rect x="13.5" y="4" width="6.5" height="6.5" rx="1.4" {_stroke(c, 1.7)}/>'
            f'<rect x="4" y="13.5" width="6.5" height="6.5" rx="1.4" {_stroke(c, 1.7)}/>'
            f'<rect x="13.5" y="13.5" width="6.5" height="6.5" rx="1.4" {_stroke(c, 1.7)}/>',
            24,
        ),
        [24], True,
    )
    icons["applications-system"] = (
        svg_wrap(
            f'<circle cx="12" cy="12" r="3.2" {_stroke(c, 1.7)}/>'
            f'<path d="M12 3.8V6M12 18V20.2M3.8 12H6M18 12H20.2'
            f'M6.2 6.2L7.8 7.8M16.2 16.2L17.8 17.8M17.8 6.2L16.2 7.8'
            f'M7.8 16.2L6.2 17.8" {_stroke(c, 1.8)}/>'
            f'<circle cx="12" cy="12" r="6.4" {_stroke(c, 1.4)} stroke-dasharray="3.2 2.2"/>',
            24,
        ),
        [24], True,
    )
    icons["wine"] = (
        svg_wrap(
            f'<path d="M7.5 4.5H16.5L15.8 10A4 4 0 0 1 8.2 10Z" {_stroke(c, 1.7)}/>'
            f'<path d="M12 13.8V19.5M8.5 19.5H15.5" {_stroke(c, 1.7)}/>',
            24,
        ),
        [24], True,
    )
    return icons


def build_mimetype_icons(p: ThemePalette) -> dict[str, tuple[str, list[int], bool]]:
    """Return core mimetype icons for Found and FoundDark."""
    ln = p.paper_line
    icons: dict[str, tuple[str, list[int], bool]] = {}

    icons["application-pdf"] = (
        _doc_svg(
            p, "#dc2626", "PDF",
            f'<path d="M18 22H34M18 27.5H42" {_stroke(ln, 2.2)} opacity="0.55"/>',
        ),
        MIME_SIZES, True,
    )
    icons["application-x-cd-image"] = (
        _doc_svg(
            p, "#0284c7", "ISO",
            f'<circle cx="32" cy="24" r="9.5" fill="none" stroke="{p.accent}" stroke-width="2.4"/>'
            f'<circle cx="32" cy="24" r="3" fill="{p.accent}"/>',
        ),
        MIME_SIZES, True,
    )
    icons["package-debian"] = (
        _doc_svg(
            p, "#be123c", "DEB",
            '<path d="M31 28C26 28 24 23 27 20C30 17 36 18 36 22C36 25 33 26 31 25" '
            'fill="none" stroke="#be123c" stroke-width="2.2" stroke-linecap="round"/>',
        ),
        MIME_SIZES, True,
    )
    icons["package-x-generic"] = (
        svg_wrap(
            '<path d="M10 21L32 10L54 21V45L32 56L10 45Z" fill="url(#bx)" stroke="#92400e" stroke-width="1.3"/>'
            '<path d="M10 21L32 32L54 21M32 32V56" fill="none" stroke="#92400e" stroke-width="1.4"/>'
            '<path d="M21 15.5L43 26.5" stroke="#fef3c7" stroke-width="3.2" stroke-linecap="round"/>',
            64, "0 0 64 64", grad_d("bx", "#fbbf24", "#d97706"),
        ),
        MIME_SIZES, True,
    )
    text_lines = (
        f'<path d="M18 22H36M18 28.5H43M18 35H43M18 41.5H43M18 48H33" '
        f'{_stroke(ln, 2.3)} opacity="0.7"/>'
    )
    icons["text-plain"] = (_doc_svg(p, "", "", text_lines), MIME_SIZES, True)
    icons["text-x-generic"] = (_doc_svg(p, "", "", text_lines), MIME_SIZES, True)
    icons["application-zip"] = (
        _doc_svg(
            p, "#d97706", "ZIP",
            f'<path d="M29 12V30" stroke="{ln}" stroke-width="4" stroke-dasharray="3 3"/>',
        ),
        MIME_SIZES, True,
    )
    icons["image-x-generic"] = (
        _doc_svg(
            p, "#0d9488", "IMG",
            f'<path d="M18 30L25 22L31 28L36 23L43 30Z" fill="{p.accent}" fill-opacity="0.75"/>'
            f'<circle cx="24" cy="18" r="2.5" fill="{p.warn}"/>',
        ),
        MIME_SIZES, True,
    )
    icons["audio-x-generic"] = (
        _doc_svg(
            p, "#7c3aed", "AUD",
            '<path d="M27 29V18L39 16V27" fill="none" stroke="#7c3aed" stroke-width="2.4" stroke-linecap="round"/>'
            '<circle cx="24.5" cy="29.5" r="2.8" fill="#7c3aed"/>'
            '<circle cx="36.5" cy="27.5" r="2.8" fill="#7c3aed"/>',
        ),
        MIME_SIZES, True,
    )
    icons["video-x-generic"] = (
        _doc_svg(
            p, "#2563eb", "VID",
            '<path d="M26 17L39 24.5L26 32Z" fill="#2563eb"/>',
        ),
        MIME_SIZES, True,
    )
    return icons


def build_app_icons(p: ThemePalette) -> dict[str, tuple[str, list[int], bool]]:
    """Return cohesive VOS app icons (system-file-manager + core system apps)."""
    icons: dict[str, tuple[str, list[int], bool]] = {}

    # system-file-manager (Nemo)
    defs = grad_v("fm_b", p.folder_front_top, p.folder_front_bot)
    icons["system-file-manager"] = (
        svg_wrap(
            f'<path d="M7 15A4.5 4.5 0 0 1 11.5 10.5H25L30 16H52.5A4.5 4.5 0 0 1 57 20.5V49'
            f'A4.5 4.5 0 0 1 52.5 53.5H11.5A4.5 4.5 0 0 1 7 49Z" fill="{p.folder_back}"/>'
            f'<rect x="7" y="19" width="50" height="34.5" rx="5" fill="url(#fm_b)" '
            f'stroke="{p.folder_stroke}" stroke-width="1.2"/>'
            f'<rect x="19" y="30" width="26" height="5.5" rx="2.7" fill="{p.folder_glyph}" fill-opacity="0.72"/>'
            '<path d="M11 22H53" stroke="#ffffff" stroke-opacity="0.38" stroke-width="1.4" stroke-linecap="round"/>',
            64, "0 0 64 64", defs,
        ),
        APP_SIZES, True,
    )

    # utilities-terminal
    icons["utilities-terminal"] = (
        svg_wrap(
            '<rect x="6" y="10" width="52" height="44" rx="7" fill="url(#tm)" stroke="#334155" stroke-width="1.5"/>'
            '<path d="M16 25L25 32L16 39" fill="none" stroke="#2dd4bf" stroke-width="3.6" stroke-linecap="round" stroke-linejoin="round"/>'
            '<path d="M29 39H44" stroke="#e2e8f0" stroke-width="3.6" stroke-linecap="round"/>',
            64, "0 0 64 64", grad_d("tm", "#1e293b", "#0f172a"),
        ),
        APP_SIZES, True,
    )

    # preferences-system
    icons["preferences-system"] = (
        svg_wrap(
            '<rect x="6" y="6" width="52" height="52" rx="13" fill="url(#ps)"/>'
            '<circle cx="32" cy="32" r="9.5" fill="none" stroke="#ffffff" stroke-width="3.6"/>'
            '<path d="M32 14V19M32 45V50M14 32H19M45 32H50M19.3 19.3L22.8 22.8'
            'M41.2 41.2L44.7 44.7M44.7 19.3L41.2 22.8M22.8 41.2L19.3 44.7" '
            'stroke="#ffffff" stroke-width="3.8" stroke-linecap="round"/>',
            64, "0 0 64 64", grad_d("ps", "#0ea5e9", "#0f766e"),
        ),
        APP_SIZES, True,
    )

    return icons
