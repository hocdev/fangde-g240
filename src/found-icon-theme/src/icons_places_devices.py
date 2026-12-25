"""Original vector places and devices icons for Found and FoundDark icon themes."""

from palette import ThemePalette, grad_d, grad_v, svg_wrap

FOLDER_SIZES = [16, 22, 24, 32, 48, 64, 128]


def _stroke(color: str, width: float = 1.8) -> str:
    return (
        f'fill="none" stroke="{color}" stroke-width="{width}" '
        f'stroke-linecap="round" stroke-linejoin="round"'
    )


def _folder_svg(p: ThemePalette, emblem: str = "") -> str:
    defs = grad_v("fg_body", p.folder_front_top, p.folder_front_bot)
    body = (
        f'<path d="M6 16A4 4 0 0 1 10 12H23.5L28 17H54A4 4 0 0 1 58 21V48'
        f'A4 4 0 0 1 54 52H10A4 4 0 0 1 6 48Z" fill="{p.folder_back}"/>'
        f'<rect x="6" y="20" width="52" height="32" rx="4.5" fill="url(#fg_body)" '
        f'stroke="{p.folder_stroke}" stroke-width="1"/>'
        f'<path d="M9 22.5H55" stroke="#ffffff" stroke-opacity="0.35" '
        f'stroke-width="1.2" stroke-linecap="round"/>'
        f"{emblem}"
    )
    return svg_wrap(body, 64, "0 0 64 64", defs)


def _start_here_svg(p: ThemePalette) -> str:
    defs = (
        grad_d("vos_bg", "#134e63", "#071b2e")
        + grad_d("vos_l", "#99f6e4", "#14b8a6")
        + grad_d("vos_r", "#fef3c7", "#5eead4")
    )
    body = (
        '<rect x="3" y="3" width="58" height="58" rx="15" fill="url(#vos_bg)" '
        'stroke="#2dd4bf" stroke-opacity="0.55" stroke-width="1.4"/>'
        '<path d="M14 20.5L21 16.5L32 41.5L26.2 48.5Z" fill="url(#vos_l)"/>'
        '<path d="M29.8 48.5L32.8 39.2L44.2 16.5L51 19.2L37.8 46.8Z" fill="url(#vos_r)"/>'
        '<path d="M13 51.5C21 48 27 49.5 34 52S46 53 52 50" fill="none" '
        'stroke="#5eead4" stroke-width="1.4" stroke-linecap="round" opacity="0.65"/>'
    )
    return svg_wrap(body, 64, "0 0 64 64", defs)


def _computer_svg(p: ThemePalette) -> str:
    defs = (
        grad_d("scr", p.screen_top, p.screen_bot)
        + grad_v("stand", p.metal_top, p.metal_bot)
    )
    body = (
        f'<rect x="6" y="10" width="52" height="35" rx="4.5" fill="#1e293b" '
        f'stroke="{p.metal_edge}" stroke-width="1.4"/>'
        '<rect x="9.5" y="13.5" width="45" height="28" rx="2.2" fill="url(#scr)"/>'
        '<path d="M11 35L23 25L33 32L43 22L53 31V40H11Z" fill="#ffffff" fill-opacity="0.18"/>'
        '<circle cx="44" cy="20" r="3" fill="#fde68a" fill-opacity="0.75"/>'
        '<path d="M26 45H38L40 53H24Z" fill="url(#stand)"/>'
        f'<rect x="19" y="51.5" width="26" height="3.2" rx="1.6" fill="url(#stand)" '
        f'stroke="{p.metal_edge}" stroke-width="0.9"/>'
    )
    return svg_wrap(body, 64, "0 0 64 64", defs)


def _trash_svg(p: ThemePalette, full: bool = False) -> str:
    defs = grad_v("bin", p.metal_top, p.metal_bot)
    papers = ""
    if full:
        papers = (
            '<path d="M21 18L26 11L33 17L39 10L44 18Z" fill="#f8fafc" '
            'stroke="#94a3b8" stroke-width="1"/>'
            '<path d="M26 18L31 12.5L37 18Z" fill="#e2e8f0"/>'
        )
    body = (
        papers
        + f'<path d="M15 19H49L45.5 53A3.5 3.5 0 0 1 42 56H22A3.5 3.5 0 0 1 18.5 53Z" '
        f'fill="url(#bin)" stroke="{p.metal_edge}" stroke-width="1.3"/>'
        f'<rect x="12" y="14.5" width="40" height="5" rx="2.2" fill="{p.metal_top}" '
        f'stroke="{p.metal_edge}" stroke-width="1.2"/>'
        f'<path d="M26 14.5V11.5A2 2 0 0 1 28 9.5H36A2 2 0 0 1 38 11.5V14.5" '
        f'{_stroke(p.metal_edge, 2.2)}/>'
        f'<path d="M24 25V49M32 25V49M40 25V49" stroke="{p.metal_edge}" '
        f'stroke-opacity="0.55" stroke-width="2.2" stroke-linecap="round"/>'
    )
    return svg_wrap(body, 64, "0 0 64 64", defs)


def _drive_svg(p: ThemePalette, usb: bool = False, removable: bool = False) -> str:
    defs = grad_v("drv", p.metal_top, p.metal_bot)
    badge = ""
    if usb:
        badge = (
            f'<path d="M32 19V34M32 24L26.5 27.5V30M32 26L37.5 29V31" '
            f'{_stroke(p.accent_dark, 2.0)}/>'
            f'<path d="M29.8 20L32 16.5L34.2 20Z" fill="{p.accent_dark}"/>'
            f'<circle cx="26.5" cy="30.5" r="1.6" fill="{p.accent_dark}"/>'
            f'<rect x="36" y="29.8" width="3" height="3" fill="{p.accent_dark}"/>'
        )
    elif removable:
        badge = (
            f'<path d="M32 20L40 29H24Z" fill="{p.accent_dark}"/>'
            f'<rect x="24" y="31.5" width="16" height="3" rx="1" fill="{p.accent_dark}"/>'
        )
    else:
        badge = (
            f'<circle cx="32" cy="27" r="8.5" fill="none" stroke="{p.metal_edge}" '
            f'stroke-width="2.2" stroke-opacity="0.6"/>'
            f'<circle cx="32" cy="27" r="2.8" fill="{p.metal_edge}"/>'
        )
    led = p.accent_bright if (usb or removable) else p.ok
    body = (
        f'<rect x="11" y="10" width="42" height="38" rx="4.5" fill="url(#drv)" '
        f'stroke="{p.metal_edge}" stroke-width="1.3"/>'
        f'<rect x="11" y="42" width="42" height="12" rx="3.5" fill="#1e293b" '
        f'stroke="{p.metal_edge}" stroke-width="1.2"/>'
        f'<rect x="17" y="46.5" width="18" height="3" rx="1.5" fill="#475569"/>'
        f'<circle cx="45" cy="48" r="2.3" fill="{led}"/>'
        + badge
    )
    return svg_wrap(body, 64, "0 0 64 64", defs)


def build_places_icons(p: ThemePalette) -> dict[str, tuple[str, list[int], bool]]:
    """Return mapping: icon_name -> (svg_text, png_sizes, write_scalable_svg)."""
    g = p.folder_glyph
    sa = p.sidebar_accent
    fg = p.ui_fg
    icons: dict[str, tuple[str, list[int], bool]] = {}

    icons["start-here"] = (_start_here_svg(p), [], True)
    icons["computer"] = (_computer_svg(p), FOLDER_SIZES, True)
    icons["user-trash"] = (_trash_svg(p, full=False), FOLDER_SIZES, True)
    icons["user-trash-full"] = (_trash_svg(p, full=True), FOLDER_SIZES, True)

    # Folder family
    icons["folder"] = (_folder_svg(p), FOLDER_SIZES, True)
    icons["folder-symbolic"] = (_folder_svg(p), FOLDER_SIZES, True)
    icons["user-home"] = (
        _folder_svg(
            p,
            f'<path d="M23 36L32 28.5L41 36M25.5 34.5V44H38.5V34.5" {_stroke(g, 2.3)}/>'
            f'<path d="M29.8 44V38.8H34.2V44" {_stroke(g, 2.0)}/>',
        ),
        FOLDER_SIZES, True,
    )
    icons["folder-documents-symbolic"] = (
        _folder_svg(
            p,
            f'<path d="M25 27H34.5L39 31.5V44.5H25Z" {_stroke(g, 2.1)}/>'
            f'<path d="M28.5 35H35.5M28.5 39.2H35.5" {_stroke(g, 1.9)}/>',
        ),
        FOLDER_SIZES, True,
    )
    icons["folder-download-symbolic"] = (
        _folder_svg(
            p,
            f'<path d="M32 27.5V41M26.5 35.8L32 41.3L37.5 35.8M25 44.2H39" {_stroke(g, 2.3)}/>',
        ),
        FOLDER_SIZES, True,
    )
    icons["folder-music-symbolic"] = (
        _folder_svg(
            p,
            f'<path d="M29 41V29.5L39 27.5V39" {_stroke(g, 2.2)}/>'
            f'<circle cx="26.8" cy="41.5" r="2.6" fill="{g}"/>'
            f'<circle cx="36.8" cy="39.5" r="2.6" fill="{g}"/>',
        ),
        FOLDER_SIZES, True,
    )
    icons["folder-pictures-symbolic"] = (
        _folder_svg(
            p,
            f'<rect x="23" y="28" width="18" height="15" rx="2" {_stroke(g, 2.1)}/>'
            f'<path d="M24.5 40.5L29.5 35L33.2 38.5L36.5 35.5L40 40.5" {_stroke(g, 1.9)}/>'
            f'<circle cx="28" cy="32.2" r="1.5" fill="{g}"/>',
        ),
        FOLDER_SIZES, True,
    )
    icons["folder-publicshare-symbolic"] = (
        _folder_svg(
            p,
            f'<circle cx="29" cy="32.5" r="2.8" {_stroke(g, 2.0)}/>'
            f'<path d="M23.5 43C24 39.5 26.2 38 29 38S34 39.5 34.5 43" {_stroke(g, 2.0)}/>'
            f'<circle cx="37.2" cy="33.5" r="2.2" {_stroke(g, 1.8)}/>'
            f'<path d="M35.5 38.2C37.8 38.2 39.8 39.5 40.3 42.5" {_stroke(g, 1.8)}/>',
        ),
        FOLDER_SIZES, True,
    )
    icons["folder-templates-symbolic"] = (
        _folder_svg(
            p,
            f'<rect x="24.5" y="28" width="15" height="15.5" rx="1.6" '
            f'fill="none" stroke="{g}" stroke-width="2.1" stroke-dasharray="3.2 2.2"/>'
            f'<path d="M28.5 34H35.5M28.5 38.2H33.5" {_stroke(g, 1.9)}/>',
        ),
        FOLDER_SIZES, True,
    )
    icons["folder-videos-symbolic"] = (
        _folder_svg(
            p,
            f'<rect x="23" y="28.5" width="18" height="14.5" rx="2" {_stroke(g, 2.1)}/>'
            f'<path d="M29.8 32.3L36.2 35.8L29.8 39.3Z" fill="{g}"/>',
        ),
        FOLDER_SIZES, True,
    )
    icons["user-desktop-symbolic"] = (
        _folder_svg(
            p,
            f'<rect x="22.5" y="28.5" width="19" height="14.5" rx="2" {_stroke(g, 2.1)}/>'
            f'<path d="M22.5 39H41.5" {_stroke(g, 1.9)}/>',
        ),
        FOLDER_SIZES, True,
    )
    icons["document-open-recent-symbolic"] = (
        _folder_svg(
            p,
            f'<circle cx="32" cy="36" r="7.5" {_stroke(g, 2.1)}/>'
            f'<path d="M32 31.5V36.2L35.5 38.2" {_stroke(g, 2.1)}/>',
        ),
        FOLDER_SIZES, True,
    )
    icons["folder-remote"] = (
        _folder_svg(
            p,
            f'<circle cx="32" cy="36" r="7.2" {_stroke(g, 2.0)}/>'
            f'<ellipse cx="32" cy="36" rx="3.4" ry="7.2" {_stroke(g, 1.7)}/>'
            f'<path d="M25 36H39" {_stroke(g, 1.7)}/>',
        ),
        FOLDER_SIZES, True,
    )
    icons["network-server"] = (
        svg_wrap(
            f'<rect x="12" y="10" width="40" height="13" rx="3" fill="url(#ns)" stroke="{p.metal_edge}" stroke-width="1.3"/>'
            f'<rect x="12" y="26" width="40" height="13" rx="3" fill="url(#ns)" stroke="{p.metal_edge}" stroke-width="1.3"/>'
            f'<rect x="12" y="42" width="40" height="13" rx="3" fill="url(#ns)" stroke="{p.metal_edge}" stroke-width="1.3"/>'
            f'<circle cx="44" cy="16.5" r="2.2" fill="{p.ok}"/>'
            f'<circle cx="44" cy="32.5" r="2.2" fill="{p.accent_bright}"/>'
            f'<circle cx="44" cy="48.5" r="2.2" fill="{p.ok}"/>'
            f'<path d="M18 16.5H34M18 32.5H34M18 48.5H34" {_stroke(p.metal_edge, 2.2)}/>',
            64, "0 0 64 64", grad_v("ns", p.metal_top, p.metal_bot),
        ),
        FOLDER_SIZES, True,
    )
    icons["cc-network-symbolic.symbolic"] = (
        svg_wrap(
            f'<circle cx="32" cy="32" r="20" {_stroke(p.accent, 3.2)}/>'
            f'<ellipse cx="32" cy="32" rx="9.5" ry="20" {_stroke(p.accent, 2.6)}/>'
            f'<path d="M13 25H51M13 39H51" {_stroke(p.accent, 2.6)}/>',
            64, "0 0 64 64",
        ),
        FOLDER_SIZES, True,
    )

    # Small UI / control-center / Nemo places symbolic icons (16px SVG)
    icons["pan-down-symbolic"] = (
        svg_wrap(f'<path d="M4 6L8 10.5L12 6Z" fill="{fg}"/>', 16, "0 0 16 16"),
        [], True,
    )
    icons["pan-end-symbolic"] = (
        svg_wrap(f'<path d="M6 4L10.5 8L6 12Z" fill="{fg}"/>', 16, "0 0 16 16"),
        [], True,
    )
    icons["performance-symbolic"] = (
        svg_wrap(
            f'<path d="M2.5 11.5A5.8 5.8 0 1 1 13.5 11.5" {_stroke(fg, 1.5)}/>'
            f'<path d="M8 10.5L11.2 6.8" {_stroke(p.accent, 1.6)}/>'
            f'<circle cx="8" cy="10.8" r="1.2" fill="{fg}"/>',
            16, "0 0 16 16",
        ),
        [], True,
    )
    icons["software-installed-symbolic"] = (
        svg_wrap(
            f'<rect x="2.5" y="2.5" width="11" height="11" rx="2.4" {_stroke(fg, 1.4)}/>'
            f'<path d="M5.2 8.2L7.2 10.2L11 6" {_stroke(p.accent, 1.7)}/>',
            16, "0 0 16 16",
        ),
        [], True,
    )

    # Nemo sidebar accent symbolic icons (16px SVG)
    sidebar_defs = {
        "sidebar-desktop-symbolic": (
            f'<rect x="2" y="2.8" width="12" height="9" rx="1.4" {_stroke(sa, 1.4)}/>'
            f'<path d="M5.5 13.5H10.5M8 11.8V13.5" {_stroke(sa, 1.4)}/>'
        ),
        "sidebar-documents-symbolic": (
            f'<path d="M4 2.2H9.5L12.5 5.2V13.8H4Z" {_stroke(sa, 1.4)}/>'
            f'<path d="M6 7.5H10.5M6 10.2H10.5" {_stroke(sa, 1.3)}/>'
        ),
        "sidebar-download-symbolic": (
            f'<path d="M8 2.5V10.5M4.8 7.5L8 10.8L11.2 7.5M3.2 13.2H12.8" {_stroke(sa, 1.5)}/>'
        ),
        "sidebar-harddisk-symbolic": (
            f'<rect x="2.5" y="3" width="11" height="10" rx="1.5" {_stroke(sa, 1.4)}/>'
            f'<path d="M2.5 10H13.5" {_stroke(sa, 1.3)}/>'
            f'<circle cx="11" cy="11.5" r="0.9" fill="{sa}"/>'
        ),
        "sidebar-music-symbolic": (
            f'<path d="M6.2 11.8V4.2L12.8 3V10.5" {_stroke(sa, 1.4)}/>'
            f'<circle cx="4.8" cy="12" r="1.6" fill="{sa}"/>'
            f'<circle cx="11.4" cy="10.8" r="1.6" fill="{sa}"/>'
        ),
        "sidebar-network-symbolic": (
            f'<circle cx="8" cy="8" r="5.6" {_stroke(sa, 1.35)}/>'
            f'<ellipse cx="8" cy="8" rx="2.6" ry="5.6" {_stroke(sa, 1.2)}/>'
            f'<path d="M2.6 8H13.4" {_stroke(sa, 1.2)}/>'
        ),
        "sidebar-pictures-symbolic": (
            f'<rect x="2.2" y="3" width="11.6" height="10" rx="1.4" {_stroke(sa, 1.4)}/>'
            f'<path d="M3.2 11.2L6.2 8L8.5 10.2L10.5 8.4L12.8 11.2" {_stroke(sa, 1.3)}/>'
            f'<circle cx="5.5" cy="5.8" r="1" fill="{sa}"/>'
        ),
        "sidebar-recent-symbolic": (
            f'<circle cx="8" cy="8" r="5.6" {_stroke(sa, 1.4)}/>'
            f'<path d="M8 4.8V8.2L10.5 9.8" {_stroke(sa, 1.4)}/>'
        ),
        "sidebar-trash-symbolic": (
            f'<path d="M3.2 4.5H12.8M5.8 4.5V3.2A0.8 0.8 0 0 1 6.6 2.4H9.4'
            f'A0.8 0.8 0 0 1 10.2 3.2V4.5M4.5 4.5L5.1 13A1 1 0 0 0 6.1 13.8H9.9'
            f'A1 1 0 0 0 10.9 13L11.5 4.5" {_stroke(sa, 1.35)}/>'
        ),
        "sidebar-videos-symbolic": (
            f'<rect x="2.2" y="3.2" width="11.6" height="9.6" rx="1.4" {_stroke(sa, 1.4)}/>'
            f'<path d="M6.8 5.8L10.8 8L6.8 10.2Z" fill="{sa}"/>'
        ),
    }
    for name, body in sidebar_defs.items():
        icons[name] = (svg_wrap(body, 16, "0 0 16 16"), [], True)

    return icons


def build_devices_icons(p: ThemePalette) -> dict[str, tuple[str, list[int], bool]]:
    """Return mapping: icon_name -> (svg_text, png_sizes, write_scalable_svg)."""
    pa = p.panel_active
    pf = p.panel_fg
    fg = p.ui_fg
    icons: dict[str, tuple[str, list[int], bool]] = {}

    # Full-color drives & folder device
    icons["drive-harddisk"] = (_drive_svg(p), FOLDER_SIZES, True)
    icons["drive-removable-media"] = (_drive_svg(p, removable=True), FOLDER_SIZES, True)
    icons["drive-removable-media-usb"] = (_drive_svg(p, usb=True), FOLDER_SIZES, False)
    icons["drive-removable-media-usb-symbolic"] = (
        svg_wrap(
            f'<path d="M12 4V19M12 9L7.5 12V14.5M12 11L16.5 14V16" {_stroke(fg, 1.8)}/>'
            f'<path d="M9.8 5.2L12 2.2L14.2 5.2Z" fill="{fg}"/>'
            f'<circle cx="7.5" cy="15" r="1.4" fill="{fg}"/>'
            f'<rect x="15.2" y="15" width="2.6" height="2.6" fill="{fg}"/>',
            24,
        ),
        [], True,
    )
    icons["found-folder"] = (_folder_svg(p), [24], False)

    # Audio device selector icons (rendered on dark Found panel menus -> white/light)
    icons["found-audio-speakers-symbolic"] = (
        svg_wrap(
            f'<path d="M3 6.2H5.8L9.2 3.2V12.8L5.8 9.8H3Z" fill="{pf}"/>'
            f'<path d="M11.2 5.6A3.2 3.2 0 0 1 11.2 10.4M12.8 3.8A5.6 5.6 0 0 1 12.8 12.2" '
            f'{_stroke(pf, 1.4)}/>',
            16, "0 0 16 16",
        ),
        [16], True,
    )
    icons["found-audio-headphones-symbolic"] = (
        svg_wrap(
            f'<path d="M3 9V8A5 5 0 0 1 13 8V9" {_stroke(pf, 1.5)}/>'
            f'<rect x="2" y="8.5" width="2.6" height="4.5" rx="1.1" fill="{pf}"/>'
            f'<rect x="11.4" y="8.5" width="2.6" height="4.5" rx="1.1" fill="{pf}"/>',
            16, "0 0 16 16",
        ),
        [16], True,
    )
    icons["found-audio-headset-usb-symbolic"] = (
        svg_wrap(
            f'<path d="M3 8.5V7.5A5 5 0 0 1 13 7.5V8.5" {_stroke(pf, 1.5)}/>'
            f'<rect x="2" y="8" width="2.4" height="4" rx="1" fill="{pf}"/>'
            f'<rect x="11.6" y="8" width="2.4" height="4" rx="1" fill="{pf}"/>'
            f'<path d="M12.5 11.8V13.2A1.2 1.2 0 0 1 11.3 14.4H8.8" {_stroke(pf, 1.3)}/>',
            16, "0 0 16 16",
        ),
        [16], True,
    )
    icons["found-audio-input-microphone-symbolic"] = (
        svg_wrap(
            f'<rect x="5.8" y="2.2" width="4.4" height="7" rx="2.2" fill="{pf}"/>'
            f'<path d="M3.8 7.8A4.2 4.2 0 0 0 12.2 7.8M8 12V14.2M5.5 14.2H10.5" {_stroke(pf, 1.4)}/>',
            16, "0 0 16 16",
        ),
        [16], True,
    )
    icons["found-audio-card-pci-symbolic"] = (
        svg_wrap(
            f'<rect x="2.5" y="4" width="11" height="8" rx="1.2" {_stroke(pf, 1.4)}/>'
            f'<rect x="5.2" y="6.2" width="3.6" height="3.6" rx="0.6" fill="{pf}"/>'
            f'<path d="M10.8 6.5V9.5M4.5 12V13.8M7.5 12V13.8M10.5 12V13.8" {_stroke(pf, 1.3)}/>',
            16, "0 0 16 16",
        ),
        [16], True,
    )
    icons["audio-card-usb-symbolic.symbolic"] = (
        svg_wrap(
            f'<rect x="4" y="5.5" width="8" height="8" rx="1.4" {_stroke(pf, 1.4)}/>'
            f'<rect x="5.8" y="2.2" width="4.4" height="3.3" rx="0.5" {_stroke(pf, 1.3)}/>'
            f'<circle cx="8" cy="9.5" r="1.5" fill="{pf}"/>',
            16, "0 0 16 16",
        ),
        [16], True,
    )

    # OSD hardware feedback icons (48px white glyphs on dark translucent OSD)
    icons["camera-photo-symbolic"] = (
        svg_wrap(
            f'<path d="M9 17A3 3 0 0 1 12 14H16.5L19 11H29L31.5 14H36A3 3 0 0 1 39 17'
            f'V34A3 3 0 0 1 36 37H12A3 3 0 0 1 9 34Z" {_stroke(pa, 2.5)}/>'
            f'<circle cx="24" cy="25.5" r="6.2" {_stroke(pa, 2.4)}/>',
            48, "0 0 48 48",
        ),
        [16, 24, 48], True,
    )
    icons["camera-photo-symbolic-disable"] = (
        svg_wrap(
            f'<path d="M9 17A3 3 0 0 1 12 14H16.5L19 11H29L31.5 14H36A3 3 0 0 1 39 17'
            f'V34A3 3 0 0 1 36 37H12A3 3 0 0 1 9 34Z" {_stroke(pa, 2.4)} opacity="0.55"/>'
            f'<circle cx="24" cy="25.5" r="6" {_stroke(pa, 2.2)} opacity="0.55"/>'
            f'<path d="M10 10L38 38" {_stroke(pa, 3.0)}/>',
            48, "0 0 48 48",
        ),
        [48], True,
    )

    def _keycap_osd(label: str, active: bool) -> str:
        op = "1.0" if active else "0.48"
        slash = "" if active else f'<path d="M11 11L37 37" {_stroke(pa, 3.0)}/>'
        glyphs = {
            "A": f'<path d="M18.5 31L24 17L29.5 31M20.5 26.8H27.5" {_stroke(pa, 2.5)} opacity="{op}"/>',
            "1": f'<path d="M21 20.5L24.5 17.5V31M20.5 31H28.5" {_stroke(pa, 2.5)} opacity="{op}"/>',
            "Fn": (
                f'<path d="M15.5 30.5V18H22M15.5 24H20.5" {_stroke(pa, 2.3)} opacity="{op}"/>'
                f'<path d="M25.5 30.5V22.5M25.5 24.8A2.8 2.8 0 0 1 31.5 25.5V30.5" '
                f'{_stroke(pa, 2.3)} opacity="{op}"/>'
            ),
        }
        return svg_wrap(
            f'<rect x="9" y="9" width="30" height="30" rx="6" fill="{pa}" '
            f'fill-opacity="{"0.16" if active else "0.06"}" stroke="{pa}" '
            f'stroke-opacity="{op}" stroke-width="2.4"/>'
            + glyphs[label]
            + slash,
            48, "0 0 48 48",
        )

    icons["caps-lock-on-symbolic"] = (_keycap_osd("A", True), [48], True)
    icons["caps-lock-off-symbolic"] = (_keycap_osd("A", False), [48], True)
    icons["num-lock-on-symbolic"] = (_keycap_osd("1", True), [48], True)
    icons["num-lock-off-symbolic"] = (_keycap_osd("1", False), [48], True)
    icons["fn-on-symbolic"] = (_keycap_osd("Fn", True), [48], True)
    icons["fn-off-symbolic"] = (_keycap_osd("Fn", False), [48], True)
    icons["caps-lock-state"] = (
        svg_wrap(
            f'<rect x="2" y="2" width="12" height="12" rx="2.5" {_stroke(fg, 1.4)}/>'
            f'<path d="M8 4.8L5 11.2M8 4.8L11 11.2M6.1 9.2H9.9" {_stroke(fg, 1.4)}/>',
            16, "0 0 16 16",
        ),
        [16], False,
    )

    # Touchpad OSD
    tp_base = (
        f'<rect x="8" y="10" width="32" height="28" rx="4" {_stroke(pa, 2.5)}/>'
        f'<path d="M8 29H40M24 29V38" {_stroke(pa, 2.3)}/>'
    )
    icons["input-touchpad-symbolic"] = (svg_wrap(tp_base, 48, "0 0 48 48"), [48], True)
    icons["touchpad-disabled-symbolic"] = (
        svg_wrap(
            f'<g opacity="0.52">{tp_base}</g><path d="M10 10L38 38" {_stroke(pa, 3.0)}/>',
            48, "0 0 48 48",
        ),
        [48], True,
    )
    icons["touchpad-mode-switch"] = (
        svg_wrap(
            tp_base + f'<path d="M19 19.5H29M25.5 16L29 19.5L25.5 23" {_stroke(pa, 2.2)}/>',
            48, "0 0 48 48",
        ),
        [48], True,
    )

    # Keyboard backlight OSD
    def _kbd_bl(level: str) -> str:
        rays = ""
        if level in ("50", "100", "auto"):
            op = "0.55" if level == "50" else "1.0"
            rays = (
                f'<path d="M24 9V14M13.5 13.5L17 17M34.5 13.5L31 17M9 22H14M34 22H39" '
                f'{_stroke(pa, 2.4)} opacity="{op}"/>'
            )
        badge = ""
        if level == "off":
            badge = f'<path d="M12 12L36 36" {_stroke(pa, 2.8)}/>'
        elif level == "auto":
            badge = f'<path d="M21.2 34.5L24 27.5L26.8 34.5M22.2 32.3H25.8" {_stroke(pa, 1.9)}/>'
        return svg_wrap(
            rays
            + f'<rect x="10" y="24" width="28" height="14" rx="2.5" {_stroke(pa, 2.4)}/>'
            + (
                f'<path d="M15 29H19M22 29H26M29 29H33M17 34H31" {_stroke(pa, 2.1)}/>'
                if level != "auto"
                else ""
            )
            + badge,
            48, "0 0 48 48",
        )

    icons["keyboard-backlight-off"] = (_kbd_bl("off"), [48], True)
    icons["keyboard-backlight-50-percent"] = (_kbd_bl("50"), [48], True)
    icons["keyboard-backlight-100-percent"] = (_kbd_bl("100"), [48], True)
    icons["keyboard-backlight-auto"] = (_kbd_bl("auto"), [48], True)

    icons["notifications-symbolic"] = (
        svg_wrap(
            f'<path d="M24 10A9 9 0 0 0 15 19V27L11.5 31.5H36.5L33 27V19A9 9 0 0 0 24 10Z" '
            f'{_stroke(pa, 2.5)}/>'
            f'<path d="M20.5 35.5A3.8 3.8 0 0 0 27.5 35.5" {_stroke(pa, 2.5)}/>',
            48, "0 0 48 48",
        ),
        [48], True,
    )

    return icons
