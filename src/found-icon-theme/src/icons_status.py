"""Original vector status & tray icons for Found and FoundDark icon themes."""

from palette import ThemePalette, grad_v, svg_wrap


def _stroke(color: str, width: float = 1.8) -> str:
    return (
        f'fill="none" stroke="{color}" stroke-width="{width}" '
        f'stroke-linecap="round" stroke-linejoin="round"'
    )


def _speaker_svg(color: str, level: str, active_glow: str = "") -> str:
    glow = (
        f'<circle cx="12" cy="12" r="10.5" fill="{active_glow}" fill-opacity="0.16"/>'
        if active_glow
        else ""
    )
    base = f'<path d="M3.5 9.2H7.2L11.5 5.4V18.6L7.2 14.8H3.5A0.8 0.8 0 0 1 2.7 14V10A0.8 0.8 0 0 1 3.5 9.2Z" fill="{color}"/>'
    waves = ""
    if level == "muted":
        waves = f'<path d="M14.5 9L20 14.5M20 9L14.5 14.5" {_stroke(color, 1.9)}/>'
    elif level == "low":
        waves = f'<path d="M14.5 9.2A4 4 0 0 1 14.5 14.8" {_stroke(color, 1.8)}/>'
    elif level == "medium":
        waves = (
            f'<path d="M14.3 9.2A4 4 0 0 1 14.3 14.8" {_stroke(color, 1.7)}/>'
            f'<path d="M16.8 7A7.2 7.2 0 0 1 16.8 17" {_stroke(color, 1.7)}/>'
        )
    elif level == "high":
        waves = (
            f'<path d="M14 9.2A4 4 0 0 1 14 14.8" {_stroke(color, 1.6)}/>'
            f'<path d="M16.5 7A7 7 0 0 1 16.5 17" {_stroke(color, 1.6)}/>'
            f'<path d="M19 4.8A10 10 0 0 1 19 19.2" {_stroke(color, 1.6)}/>'
        )
    return svg_wrap(glow + base + waves, 24)


def _mic_svg(color: str, level: str, active_glow: str = "") -> str:
    glow = (
        f'<circle cx="12" cy="12" r="10.5" fill="{active_glow}" fill-opacity="0.16"/>'
        if active_glow
        else ""
    )
    fill_h = {"muted": 0, "low": 3, "medium": 6, "high": 9.5}[level]
    inner = ""
    if fill_h > 0:
        y = 13.5 - fill_h
        inner = f'<rect x="9.3" y="{y:.1f}" width="5.4" height="{fill_h:.1f}" rx="2.4" fill="{color}"/>'
    body = (
        f'<rect x="8.8" y="3.5" width="6.4" height="10.5" rx="3.2" {_stroke(color, 1.7)}/>'
        + inner
        + f'<path d="M5.8 11.2A6.2 6.2 0 0 0 18.2 11.2M12 17.4V20.5M8.5 20.5H15.5" '
        f'{_stroke(color, 1.7)}/>'
    )
    if level == "muted":
        body += f'<path d="M4.5 4.5L19.5 19.5" {_stroke(color, 2.0)}/>'
    return svg_wrap(glow + body, 24)


def _battery_svg(
    color: str,
    pct: int,
    charging: bool = False,
    missing: bool = False,
    danger: str = "#ef4444",
    ok: str = "#22c55e",
) -> str:
    body_col = danger if (pct <= 15 and not charging and not missing) else color
    shell = (
        f'<rect x="2.5" y="6.5" width="16.5" height="11" rx="2" {_stroke(body_col, 1.7)}/>'
        f'<rect x="19.5" y="9.5" width="2.2" height="5" rx="0.8" fill="{body_col}"/>'
    )
    inner = ""
    if missing:
        inner = f'<path d="M8 9.2L13.5 14.8M13.5 9.2L8 14.8" {_stroke(color, 1.8)}/>'
    elif pct > 0:
        w = max(1.6, round(12.2 * min(pct, 100) / 100.0, 1))
        fill_col = ok if charging else body_col
        inner = f'<rect x="4.6" y="8.6" width="{w}" height="6.8" rx="0.9" fill="{fill_col}"/>'
    bolt = ""
    if charging:
        bolt = (
            '<path d="M12.2 6.2L8.4 12.4H11.4L10.3 17.8L14.5 11.4H11.5Z" '
            'fill="#ffffff" stroke="#0f172a" stroke-width="0.7"/>'
        )
    return svg_wrap(shell + inner + bolt, 24)


def _wifi_svg(
    color: str,
    dim: str,
    bars: int,
    encrypted: bool = False,
    badge: str = "",
    accent: str = "#2dd4bf",
) -> str:
    c1 = color if bars >= 1 else dim
    c2 = color if bars >= 2 else dim
    c3 = color if bars >= 3 else dim
    c4 = color if bars >= 4 else dim
    arcs = (
        f'<path d="M3 9.2A13.5 13.5 0 0 1 21 9.2" {_stroke(c4, 1.9)}/>'
        f'<path d="M5.8 12.2A9.5 9.5 0 0 1 18.2 12.2" {_stroke(c3, 1.9)}/>'
        f'<path d="M8.6 15.2A5.5 5.5 0 0 1 15.4 15.2" {_stroke(c2, 1.9)}/>'
        f'<circle cx="12" cy="18.4" r="1.5" fill="{c1}"/>'
    )
    extra = ""
    if encrypted:
        extra = (
            f'<rect x="16.2" y="15.5" width="5.6" height="4.8" rx="1" fill="{color}"/>'
            f'<path d="M17.4 15.5V14A1.6 1.6 0 0 1 20.6 14V15.5" {_stroke(color, 1.3)}/>'
        )
    elif badge == "acquiring":
        extra = (
            f'<circle cx="8" cy="19.5" r="1.3" fill="{accent}"/>'
            f'<circle cx="12" cy="19.5" r="1.3" fill="{accent}"/>'
            f'<circle cx="16" cy="19.5" r="1.3" fill="{accent}"/>'
        )
    elif badge == "no-route":
        extra = (
            '<circle cx="18.5" cy="17.5" r="3.6" fill="#f59e0b"/>'
            '<path d="M18.5 15.5V17.7" stroke="#0f172a" stroke-width="1.4" stroke-linecap="round"/>'
            '<circle cx="18.5" cy="19.4" r="0.8" fill="#0f172a"/>'
        )
    return svg_wrap(arcs + extra, 24)


def _wired_svg(color: str, dim: str, mode: str = "connected", accent: str = "#2dd4bf") -> str:
    col = dim if mode == "offline" else color
    base = (
        f'<rect x="4" y="4.5" width="16" height="11" rx="2" {_stroke(col, 1.7)}/>'
        f'<path d="M8.5 15.5V19H15.5V15.5M5 19H19" {_stroke(col, 1.7)}/>'
    )
    extra = ""
    if mode == "offline":
        extra = f'<path d="M5 5L19 19" {_stroke("#ef4444", 2.0)}/>'
    elif mode == "acquiring":
        extra = (
            f'<circle cx="9" cy="10" r="1.2" fill="{accent}"/>'
            f'<circle cx="12" cy="10" r="1.2" fill="{accent}"/>'
            f'<circle cx="15" cy="10" r="1.2" fill="{accent}"/>'
        )
    elif mode == "no-route":
        extra = (
            '<circle cx="18.2" cy="17.5" r="3.5" fill="#f59e0b"/>'
            '<path d="M18.2 15.6V17.6" stroke="#0f172a" stroke-width="1.4" stroke-linecap="round"/>'
            '<circle cx="18.2" cy="19.3" r="0.75" fill="#0f172a"/>'
        )
    return svg_wrap(base + extra, 24)


def build_status_icons(p: ThemePalette) -> dict[str, tuple[str, list[int], bool]]:
    """Return mapping: icon_name -> (svg_text, png_sizes, write_scalable_svg)."""
    pf = p.panel_fg
    ph = p.panel_hover
    pa = p.panel_active
    pd = p.panel_dim
    icons: dict[str, tuple[str, list[int], bool]] = {}

    # Audio & Microphone tray icons (normal, hover, active)
    for level in ("muted", "low", "medium", "high"):
        icons[f"found-audio-volume-{level}"] = (_speaker_svg(pf, level), [16, 22, 24], False)
        icons[f"found-audio-volume-{level}-hover"] = (_speaker_svg(ph, level), [16, 24], False)
        icons[f"found-audio-volume-{level}-active"] = (
            _speaker_svg(pa, level, p.accent_bright), [16, 24], False
        )
        icons[f"found-audio-micro-volume-{level}"] = (_mic_svg(pf, level), [16, 24], False)
        icons[f"found-audio-micro-volume-{level}-hover"] = (_mic_svg(ph, level), [16, 24], False)
        icons[f"found-audio-micro-volume-{level}-active"] = (
            _mic_svg(pa, level, p.accent_bright), [16, 24], False
        )

    # Standard audio-volume icons (useful for FoundDark / standard GTK apps)
    for level in ("muted", "low", "medium", "high"):
        icons[f"audio-volume-{level}"] = (_speaker_svg(p.ui_fg, level), [16, 22, 24], True)

    # Battery tray icons
    bat_specs: list[tuple[str, int, bool, bool, list[int]]] = [
        ("found-battery-missing", 0, False, True, [16, 24]),
        ("found-battery-empty", 0, False, False, [24]),
        ("found-battery-caution", 10, False, False, [24]),
        ("found-battery-caution-charging", 10, True, False, [24]),
        ("found-battery-ten", 10, False, False, [16]),
        ("found-battery-ten-charging", 10, True, False, [16]),
        ("found-battery-twenty", 20, False, False, [16]),
        ("found-battery-twenty-charging", 20, True, False, [16]),
        ("found-battery-low", 25, False, False, [24]),
        ("found-battery-low-charging", 25, True, False, [24]),
        ("found-battery-forty", 40, False, False, [16]),
        ("found-battery-forty-charging", 40, True, False, [16]),
        ("found-battery-sixty", 60, False, False, [16]),
        ("found-battery-sixty-charging", 60, True, False, [16]),
        ("found-battery-good", 70, False, False, [24]),
        ("found-battery-good-charging", 70, True, False, [24]),
        ("found-battery-eighty", 80, False, False, [16]),
        ("found-battery-eighty-charging", 80, True, False, [16]),
        ("found-battery-ninety", 90, False, False, [16]),
        ("found-battery-ninety-charging", 90, True, False, [16]),
        ("found-battery-ninety-five", 95, False, False, [16]),
        ("found-battery-ninety-five-charging", 95, True, False, [16]),
        ("found-battery-almost-full", 92, False, False, [24]),
        ("found-battery-full", 100, False, False, [16, 24]),
        ("found-battery-full-charged", 100, True, False, [24]),
        ("found-battery-full-charging", 100, True, False, [16, 24]),
    ]
    for name, pct, chg, miss, sizes in bat_specs:
        icons[name] = (_battery_svg(pf, pct, chg, miss, p.danger, p.ok), sizes, False)

    # Network tray icons
    icons["found-network-offline"] = (_wired_svg(pf, pd, "offline"), [16, 24], False)
    icons["found-network-wired"] = (_wired_svg(pf, pd, "connected"), [16, 24], False)
    icons["found-network-wired-acquiring"] = (
        _wired_svg(pf, pd, "acquiring", p.accent_bright), [16, 24], False
    )
    icons["found-network-wired-no-route"] = (_wired_svg(pf, pd, "no-route"), [16, 24], False)
    icons["found-network-wireless-acquiring"] = (
        _wifi_svg(pf, pd, 2, badge="acquiring", accent=p.accent_bright), [16, 24], False
    )
    icons["found-network-wireless-no-route"] = (
        _wifi_svg(pf, pd, 2, badge="no-route"), [16, 24], False
    )
    icons["found-network-wireless-hotspot"] = (
        svg_wrap(
            f'<circle cx="12" cy="12" r="2.2" fill="{p.accent_bright}"/>'
            f'<path d="M8.5 8.5A5 5 0 0 0 8.5 15.5M15.5 8.5A5 5 0 0 1 15.5 15.5" {_stroke(pf, 1.7)}/>'
            f'<path d="M5.5 5.5A9.2 9.2 0 0 0 5.5 18.5M18.5 5.5A9.2 9.2 0 0 1 18.5 18.5" {_stroke(pf, 1.7)}/>',
            24,
        ),
        [16, 24], True,
    )
    for label, bars in (("none", 0), ("weak", 1), ("ok", 3), ("excellent", 4)):
        icons[f"found-network-wireless-signal-{label}"] = (
            _wifi_svg(pf, pd, bars, encrypted=False), [16, 24], False
        )
        icons[f"found-network-wireless-signal-{label}-encrypted"] = (
            _wifi_svg(pf, pd, bars, encrypted=True), [16, 24], False
        )

    # Panel applets
    icons["found-notifications"] = (
        svg_wrap(
            f'<path d="M12 4.2A5.2 5.2 0 0 0 6.8 9.4V14.2L4.8 16.8H19.2L17.2 14.2V9.4'
            f'A5.2 5.2 0 0 0 12 4.2Z" {_stroke(pf, 1.7)}/>'
            f'<path d="M9.8 19.2A2.4 2.4 0 0 0 14.2 19.2" {_stroke(pf, 1.7)}/>'
            f'<circle cx="17.8" cy="6.4" r="2.5" fill="{p.accent_bright}"/>',
            24,
        ),
        [16, 24], False,
    )
    icons["found-notifications-empty"] = (
        svg_wrap(
            f'<path d="M12 4.2A5.2 5.2 0 0 0 6.8 9.4V14.2L4.8 16.8H19.2L17.2 14.2V9.4'
            f'A5.2 5.2 0 0 0 12 4.2Z" {_stroke(pf, 1.7)}/>'
            f'<path d="M9.8 19.2A2.4 2.4 0 0 0 14.2 19.2" {_stroke(pf, 1.7)}/>',
            24,
        ),
        [16, 24], False,
    )
    icons["found-removable-drives"] = (
        svg_wrap(
            f'<rect x="7" y="9" width="10" height="10.5" rx="2" {_stroke(pf, 1.7)}/>'
            f'<rect x="9" y="4.5" width="6" height="4.5" rx="0.8" {_stroke(pf, 1.6)}/>'
            f'<path d="M10.5 14.5H13.5" {_stroke(pf, 1.7)}/>',
            24,
        ),
        [16, 24], False,
    )
    icons["found-virtual-keyboard"] = (
        svg_wrap(
            f'<rect x="2.5" y="6" width="19" height="12" rx="2" {_stroke(pf, 1.7)}/>'
            f'<path d="M5.8 9.8H7.3M9.8 9.8H11.3M13.8 9.8H15.3M17.5 9.8H18.5'
            f'M7.5 14.2H16.5" {_stroke(pf, 1.7)}/>',
            24,
        ),
        [16, 24], False,
    )
    icons["found-workspaces"] = (
        svg_wrap(
            f'<rect x="3.5" y="4.5" width="7.2" height="6.2" rx="1.2" {_stroke(pf, 1.6)}/>'
            f'<rect x="13.3" y="4.5" width="7.2" height="6.2" rx="1.2" {_stroke(pf, 1.6)}/>'
            f'<rect x="3.5" y="13.3" width="7.2" height="6.2" rx="1.2" {_stroke(pf, 1.6)}/>'
            f'<rect x="13.3" y="13.3" width="7.2" height="6.2" rx="1.2" {_stroke(pf, 1.6)}/>',
            24,
        ),
        [24], False,
    )
    icons["found-workspaces-hover"] = (
        svg_wrap(
            f'<rect x="3.5" y="4.5" width="7.2" height="6.2" rx="1.2" fill="{p.accent_bright}" fill-opacity="0.35" stroke="{pa}" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round"/>'
            f'<rect x="13.3" y="4.5" width="7.2" height="6.2" rx="1.2" {_stroke(pa, 1.6)}/>'
            f'<rect x="3.5" y="13.3" width="7.2" height="6.2" rx="1.2" {_stroke(pa, 1.6)}/>'
            f'<rect x="13.3" y="13.3" width="7.2" height="6.2" rx="1.2" {_stroke(pa, 1.6)}/>',
            24,
        ),
        [24], False,
    )

    # OSD 48px status icons (airplane, brightness, mic, power modes)
    plane = (
        f'<path d="M24 9L27 20.5L38 24.5V28L27 25.8V33.5L31 36.5V39L24 37L17 39V36.5'
        f'L21 33.5V25.8L10 28V24.5L21 20.5Z" fill="{pa}"/>'
    )
    icons["airplane-mode-symbolic"] = (svg_wrap(plane, 48, "0 0 48 48"), [48], True)
    icons["airplane-mode-disable-symbolic"] = (
        svg_wrap(
            f'<g opacity="0.52">{plane}</g><path d="M10 10L38 38" {_stroke(pa, 3.0)}/>',
            48, "0 0 48 48",
        ),
        [48], True,
    )
    icons["display-brightness-symbolic"] = (
        svg_wrap(
            f'<circle cx="24" cy="24" r="7.2" {_stroke(pa, 2.6)}/>'
            f'<path d="M24 8.5V12.5M24 35.5V39.5M8.5 24H12.5M35.5 24H39.5'
            f'M13 13L15.8 15.8M32.2 32.2L35 35M35 13L32.2 15.8M15.8 32.2L13 35" '
            f'{_stroke(pa, 2.6)}/>',
            48, "0 0 48 48",
        ),
        [48], True,
    )
    mic48 = (
        f'<rect x="18.5" y="9" width="11" height="18" rx="5.5" {_stroke(pa, 2.6)}/>'
        f'<path d="M13 22.5A11 11 0 0 0 35 22.5M24 33.5V39M18 39H30" {_stroke(pa, 2.6)}/>'
    )
    icons["mic-enable-symbolic"] = (svg_wrap(mic48, 48, "0 0 48 48"), [48], True)
    icons["mic-disable-symbolic"] = (
        svg_wrap(
            f'<g opacity="0.52">{mic48}</g><path d="M10 10L38 38" {_stroke(pa, 3.0)}/>',
            48, "0 0 48 48",
        ),
        [48], True,
    )

    def _gauge(needle_x: float, needle_y: float, accent_col: str) -> str:
        return svg_wrap(
            f'<path d="M11 33A14.5 14.5 0 1 1 37 33" {_stroke(pa, 2.8)}/>'
            f'<path d="M24 27L{needle_x} {needle_y}" {_stroke(accent_col, 2.8)}/>'
            f'<circle cx="24" cy="27" r="2.8" fill="{pa}"/>',
            48, "0 0 48 48",
        )

    icons["power-mode-saving"] = (_gauge(16, 20, p.ok), [48], True)
    icons["power-mode-balance"] = (_gauge(24, 15, p.accent_bright), [48], True)
    icons["power-mode-performance"] = (_gauge(32, 20, p.warn), [48], True)

    # Default user avatar
    icons["avatar-default"] = (
        svg_wrap(
            '<circle cx="32" cy="32" r="29" fill="url(#av_bg)"/>'
            '<circle cx="32" cy="24" r="10" fill="#e2e8f0"/>'
            '<path d="M14 52C16 41 23 37 32 37S48 41 50 52" fill="#e2e8f0"/>',
            64, "0 0 64 64", grad_v("av_bg", "#1e3a5f", "#0f172a"),
        ),
        [], True,
    )

    # NetworkManager connecting spinner frame
    icons["nm-stage01-connecting01"] = (
        svg_wrap(
            f'<circle cx="8" cy="8" r="5.5" fill="none" stroke="{p.ui_fg}" '
            f'stroke-opacity="0.28" stroke-width="1.8"/>'
            f'<path d="M8 2.5A5.5 5.5 0 0 1 13.5 8" {_stroke(p.accent, 1.9)}/>',
            16, "0 0 16 16",
        ),
        [16], False,
    )

    return icons
