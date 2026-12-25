"""Original vector action icons for Found and FoundDark icon themes."""

from palette import ThemePalette, svg_wrap


def _stroke(color: str, width: float = 1.8) -> str:
    return (
        f'fill="none" stroke="{color}" stroke-width="{width}" '
        f'stroke-linecap="round" stroke-linejoin="round"'
    )


def build_action_icons(p: ThemePalette) -> dict[str, tuple[str, list[int], bool]]:
    """Return mapping: icon_name -> (svg_text, png_sizes, write_scalable_svg)."""
    fg = p.ui_fg
    pf = p.panel_fg
    pa = p.panel_active
    icons: dict[str, tuple[str, list[int], bool]] = {}

    # --- Window decoration symbolic icons (16 + scalable) ---
    icons["window-close-symbolic"] = (
        svg_wrap(
            f'<path d="M4.5 4.5L11.5 11.5M11.5 4.5L4.5 11.5" {_stroke(fg, 1.6)}/>',
            16, "0 0 16 16",
        ),
        [], True,
    )
    icons["window-minimize-symbolic"] = (
        svg_wrap(
            f'<path d="M3.5 8.5H12.5" {_stroke(fg, 1.6)}/>',
            16, "0 0 16 16",
        ),
        [], True,
    )
    icons["window-maximize-symbolic"] = (
        svg_wrap(
            f'<rect x="3.5" y="3.5" width="9" height="9" rx="1.4" {_stroke(fg, 1.5)}/>',
            16, "0 0 16 16",
        ),
        [], True,
    )
    icons["window-restore-symbolic"] = (
        svg_wrap(
            f'<rect x="3" y="5" width="7.5" height="7.5" rx="1.2" {_stroke(fg, 1.4)}/>'
            f'<path d="M5.5 5V3.8A1.2 1.2 0 0 1 6.7 2.6H12A1.2 1.2 0 0 1 13.2 3.8V9.1'
            f'A1.2 1.2 0 0 1 12 10.3H10.5" {_stroke(fg, 1.4)}/>',
            16, "0 0 16 16",
        ),
        [], True,
    )

    # --- Light/Dark window toolbar & Nemo symbolic icons ---
    icons["edit-find-symbolic"] = (
        svg_wrap(
            f'<circle cx="10.5" cy="10.5" r="6" {_stroke(fg, 2.0)}/>'
            f'<path d="M15 15L20 20" {_stroke(fg, 2.2)}/>',
            24,
        ),
        [16, 22, 24, 32, 48], True,
    )
    icons["go-next-symbolic"] = (
        svg_wrap(f'<path d="M9 5.5L15.5 12L9 18.5" {_stroke(fg, 2.1)}/>', 24),
        [16, 22, 24, 32, 48], True,
    )
    icons["go-previous-symbolic"] = (
        svg_wrap(f'<path d="M15 5.5L8.5 12L15 18.5" {_stroke(fg, 2.1)}/>', 24),
        [16, 22, 24, 32, 48], True,
    )
    icons["open-menu-symbolic"] = (
        svg_wrap(
            f'<path d="M4.5 6.5H19.5M4.5 12H19.5M4.5 17.5H19.5" {_stroke(fg, 2.0)}/>',
            24,
        ),
        [16, 22, 24, 32, 48], True,
    )
    icons["pathbar-arrow-symbolic"] = (
        svg_wrap(f'<path d="M9.5 6.5L15 12L9.5 17.5" {_stroke(fg, 2.0)}/>', 24),
        [16, 22, 24, 32, 48], True,
    )
    icons["search-history-symbolic"] = (
        svg_wrap(
            f'<circle cx="8" cy="8" r="5.5" {_stroke(fg, 1.5)}/>'
            f'<path d="M8 5V8.2L10.3 9.7" {_stroke(fg, 1.5)}/>',
            16, "0 0 16 16",
        ),
        [16], True,
    )
    icons["action-unavailable-symbolic"] = (
        svg_wrap(
            f'<circle cx="12" cy="12" r="8.5" {_stroke(p.ui_muted, 2.0)}/>'
            f'<path d="M6.2 6.2L17.8 17.8" {_stroke(p.ui_muted, 2.0)}/>',
            24,
        ),
        [48], True,
    )
    icons["button-left-retract"] = (
        svg_wrap(
            f'<path d="M11 4L6 8L11 12M14 4L9 8L14 12" {_stroke(fg, 1.6)}/>',
            16, "0 0 16 16",
        ),
        [16], False,
    )
    icons["button-right-expand"] = (
        svg_wrap(
            f'<path d="M5 4L10 8L5 12M2 4L7 8L2 12" {_stroke(fg, 1.6)}/>',
            16, "0 0 16 16",
        ),
        [16], False,
    )
    icons["editclear"] = (
        svg_wrap(
            f'<circle cx="8" cy="8" r="6.2" fill="{p.ui_muted}" opacity="0.28"/>'
            f'<path d="M5.5 5.5L10.5 10.5M10.5 5.5L5.5 10.5" {_stroke(fg, 1.6)}/>',
            16, "0 0 16 16",
        ),
        [16], False,
    )

    # --- Navigation / touch-bar style icons (32) ---
    icons["nav-back"] = (
        svg_wrap(
            f'<path d="M15.5 6.5L8.5 12L15.5 17.5" {_stroke(p.ui_muted, 2.2)}/>',
            32,
        ),
        [32], False,
    )
    icons["nav-home"] = (
        svg_wrap(
            f'<circle cx="12" cy="12" r="6.5" {_stroke(p.ui_muted, 2.0)}/>',
            32,
        ),
        [32], False,
    )
    icons["nav-tasks"] = (
        svg_wrap(
            f'<rect x="6" y="6" width="12" height="12" rx="2.5" {_stroke(p.ui_muted, 2.0)}/>',
            32,
        ),
        [32], False,
    )

    # --- Panel / Start Menu / Dark-surface Found actions (white/light glyphs) ---
    icons["found-close"] = (
        svg_wrap(
            f'<path d="M4.5 4.5L11.5 11.5M11.5 4.5L4.5 11.5" {_stroke(pa, 1.8)}/>',
            16, "0 0 16 16",
        ),
        [16], False,
    )
    icons["found-entry-find"] = (
        svg_wrap(
            f'<circle cx="7" cy="7" r="4.2" {_stroke(pf, 1.6)}/>'
            f'<path d="M10.2 10.2L13.5 13.5" {_stroke(pf, 1.8)}/>',
            16, "0 0 16 16",
        ),
        [16], False,
    )
    icons["found-go-up"] = (
        svg_wrap(f'<path d="M6.5 14.5L12 9L17.5 14.5" {_stroke(pf, 2.1)}/>', 24),
        [16, 22, 24], False,
    )
    icons["found-go-down"] = (
        svg_wrap(f'<path d="M6.5 9.5L12 15L17.5 9.5" {_stroke(pf, 2.1)}/>', 24),
        [16], False,
    )
    icons["found-go-right"] = (
        svg_wrap(f'<path d="M9.5 6.5L15 12L9.5 17.5" {_stroke(pf, 2.1)}/>', 24),
        [16], False,
    )
    icons["go-enter"] = (
        svg_wrap(
            f'<path d="M12.5 4V8.5A1.5 1.5 0 0 1 11 10H4.5M7.2 7.2L4.2 10L7.2 12.8" '
            f'{_stroke(pf, 1.6)}/>',
            16, "0 0 16 16",
        ),
        [16], False,
    )
    icons["found-media-eject"] = (
        svg_wrap(
            f'<path d="M8 4L13 9.5H3Z" fill="{pf}"/>'
            f'<rect x="3" y="11.2" width="10" height="1.8" rx="0.7" fill="{pf}"/>',
            16, "0 0 16 16",
        ),
        [16], False,
    )
    icons["found-media-open"] = (
        svg_wrap(
            f'<path d="M2.5 5.2A1.2 1.2 0 0 1 3.7 4H6.5L8 5.6H12.3A1.2 1.2 0 0 1 13.5 6.8'
            f'V11.8A1.2 1.2 0 0 1 12.3 13H3.7A1.2 1.2 0 0 1 2.5 11.8Z" {_stroke(pf, 1.4)}/>',
            16, "0 0 16 16",
        ),
        [16], False,
    )
    icons["found-pin"] = (
        svg_wrap(
            f'<path d="M9.8 2.8L13.2 6.2L11.7 7.7L9.3 10.1L9.7 11.7L8.4 13L5.6 10.2'
            f'L2.8 13L5.6 10.2L3 7.6L4.3 6.3L5.9 6.7L8.3 4.3Z" {_stroke(pf, 1.35)}/>',
            16, "0 0 16 16",
        ),
        [16], False,
    )
    icons["found-unpin"] = (
        svg_wrap(
            f'<path d="M9.8 2.8L13.2 6.2L11.7 7.7L9.3 10.1L5.6 6.4L8.3 4.3Z" '
            f'{_stroke(pf, 1.35)}/>'
            f'<path d="M3 3L13 13" {_stroke(pa, 1.6)}/>',
            16, "0 0 16 16",
        ),
        [16], False,
    )
    icons["found-screen-keyboard"] = (
        svg_wrap(
            f'<rect x="2.5" y="5.5" width="19" height="13" rx="2.2" {_stroke(pf, 1.7)}/>'
            f'<path d="M6 9.5H7.5M10 9.5H11.5M14 9.5H15.5M17.5 9.5H18.5'
            f'M6 12.5H7.5M10 12.5H11.5M14 12.5H15.5M8 15.5H16" {_stroke(pf, 1.7)}/>',
            24,
        ),
        [16, 32], True,
    )

    # --- Start Menu sidebar icons ---
    icons["found-menu-applications"] = (
        svg_wrap(
            f'<rect x="2.5" y="2.5" width="4.4" height="4.4" rx="1" fill="{pf}"/>'
            f'<rect x="9.1" y="2.5" width="4.4" height="4.4" rx="1" fill="{pf}"/>'
            f'<rect x="2.5" y="9.1" width="4.4" height="4.4" rx="1" fill="{pf}"/>'
            f'<rect x="9.1" y="9.1" width="4.4" height="4.4" rx="1" fill="{pf}"/>',
            16, "0 0 16 16",
        ),
        [16], False,
    )
    icons["found-menu-categories"] = (
        svg_wrap(
            f'<circle cx="4" cy="4.2" r="1.2" fill="{pf}"/>'
            f'<circle cx="4" cy="8" r="1.2" fill="{pf}"/>'
            f'<circle cx="4" cy="11.8" r="1.2" fill="{pf}"/>'
            f'<path d="M7.2 4.2H13.5M7.2 8H13.5M7.2 11.8H13.5" {_stroke(pf, 1.6)}/>',
            16, "0 0 16 16",
        ),
        [16], False,
    )
    icons["found-menu-computer"] = (
        svg_wrap(
            f'<rect x="2.2" y="2.8" width="11.6" height="8" rx="1.3" {_stroke(pf, 1.4)}/>'
            f'<path d="M5.5 13.4H10.5M8 10.8V13.4" {_stroke(pf, 1.4)}/>',
            16, "0 0 16 16",
        ),
        [16], False,
    )
    icons["found-menu-power"] = (
        svg_wrap(
            f'<path d="M8 2.4V7.6" {_stroke(pf, 1.7)}/>'
            f'<path d="M4.8 4.4A5.2 5.2 0 1 0 11.2 4.4" {_stroke(pf, 1.6)}/>',
            16, "0 0 16 16",
        ),
        [16], False,
    )
    icons["found-menu-settings"] = (
        svg_wrap(
            f'<circle cx="8" cy="8" r="2.3" {_stroke(pf, 1.4)}/>'
            f'<path d="M8 2.2V3.8M8 12.2V13.8M2.2 8H3.8M12.2 8H13.8'
            f'M3.9 3.9L5.1 5.1M10.9 10.9L12.1 12.1M12.1 3.9L10.9 5.1'
            f'M5.1 10.9L3.9 12.1" {_stroke(pf, 1.5)}/>'
            f'<circle cx="8" cy="8" r="4.6" {_stroke(pf, 1.3)} stroke-dasharray="2.4 1.6"/>',
            16, "0 0 16 16",
        ),
        [16], False,
    )
    icons["found-menu-user"] = (
        svg_wrap(
            f'<circle cx="12" cy="8.2" r="3.6" {_stroke(pf, 1.8)}/>'
            f'<path d="M5.2 19.2C5.8 15.5 8.5 13.8 12 13.8S18.2 15.5 18.8 19.2" '
            f'{_stroke(pf, 1.8)}/>',
            24,
        ),
        [24], False,
    )

    # --- Power / Session Dialog 48px icons ---
    icons["found-system-power"] = (
        svg_wrap(
            f'<circle cx="24" cy="24" r="20" fill="{pa}" fill-opacity="0.10" '
            f'stroke="{pa}" stroke-opacity="0.35" stroke-width="1.5"/>'
            f'<path d="M24 12V22" {_stroke(pa, 2.8)}/>'
            f'<path d="M17.2 16.5A10.2 10.2 0 1 0 30.8 16.5" {_stroke(pa, 2.8)}/>',
            48, "0 0 48 48",
        ),
        [48], False,
    )
    icons["found-system-reboot"] = (
        svg_wrap(
            f'<circle cx="24" cy="24" r="20" fill="{pa}" fill-opacity="0.10" '
            f'stroke="{pa}" stroke-opacity="0.35" stroke-width="1.5"/>'
            f'<path d="M33.5 24A9.5 9.5 0 1 1 30.7 17.3" {_stroke(pa, 2.7)}/>'
            f'<path d="M31.5 12.2V18H25.7" {_stroke(pa, 2.7)}/>',
            48, "0 0 48 48",
        ),
        [48], False,
    )
    icons["found-system-logout"] = (
        svg_wrap(
            f'<circle cx="24" cy="24" r="20" fill="{pa}" fill-opacity="0.10" '
            f'stroke="{pa}" stroke-opacity="0.35" stroke-width="1.5"/>'
            f'<path d="M22 14.5H16.5A2.5 2.5 0 0 0 14 17V31A2.5 2.5 0 0 0 16.5 33.5H22" '
            f'{_stroke(pa, 2.6)}/>'
            f'<path d="M20.5 24H34M29.2 19.2L34 24L29.2 28.8" {_stroke(pa, 2.6)}/>',
            48, "0 0 48 48",
        ),
        [48], False,
    )
    icons["found-system-screenlock"] = (
        svg_wrap(
            f'<circle cx="24" cy="24" r="20" fill="{pa}" fill-opacity="0.10" '
            f'stroke="{pa}" stroke-opacity="0.35" stroke-width="1.5"/>'
            f'<rect x="15.5" y="22.5" width="17" height="12" rx="2.4" {_stroke(pa, 2.5)}/>'
            f'<path d="M18.8 22.5V18.2A5.2 5.2 0 0 1 29.2 18.2V22.5" {_stroke(pa, 2.5)}/>'
            f'<circle cx="24" cy="28.3" r="1.6" fill="{pa}"/>',
            48, "0 0 48 48",
        ),
        [48], False,
    )
    icons["found-system-suspend"] = (
        svg_wrap(
            f'<circle cx="24" cy="24" r="20" fill="{pa}" fill-opacity="0.10" '
            f'stroke="{pa}" stroke-opacity="0.35" stroke-width="1.5"/>'
            f'<path d="M29.5 28.2A9.2 9.2 0 0 1 19.8 18.5A9.2 9.2 0 0 1 22.2 12.5'
            f'A10 10 0 1 0 35.5 25.8A9.2 9.2 0 0 1 29.5 28.2Z" {_stroke(pa, 2.5)}/>',
            48, "0 0 48 48",
        ),
        [48], False,
    )
    icons["found-system-hibernate"] = (
        svg_wrap(
            f'<circle cx="24" cy="24" r="20" fill="{pa}" fill-opacity="0.10" '
            f'stroke="{pa}" stroke-opacity="0.35" stroke-width="1.5"/>'
            f'<path d="M24 13V35M14.5 18.5L33.5 29.5M33.5 18.5L14.5 29.5" {_stroke(pa, 2.4)}/>'
            f'<circle cx="24" cy="24" r="3" fill="{pa}"/>',
            48, "0 0 48 48",
        ),
        [48], False,
    )
    icons["found-system-switch-user"] = (
        svg_wrap(
            f'<circle cx="24" cy="24" r="20" fill="{pa}" fill-opacity="0.10" '
            f'stroke="{pa}" stroke-opacity="0.35" stroke-width="1.5"/>'
            f'<circle cx="20.5" cy="18.5" r="4" {_stroke(pa, 2.3)}/>'
            f'<path d="M13.8 31.5C14.5 27.6 17.2 25.8 20.5 25.8S26.5 27.6 27.2 31.5" '
            f'{_stroke(pa, 2.3)}/>'
            f'<path d="M28.5 18H35.5M32.8 15.2L35.5 18L32.8 20.8" {_stroke(pa, 2.2)}/>'
            f'<path d="M35.5 24H28.5M31.2 21.2L28.5 24L31.2 26.8" {_stroke(pa, 2.2)}/>',
            48, "0 0 48 48",
        ),
        [48], False,
    )
    icons["system-switch-user"] = (
        svg_wrap(
            f'<circle cx="13" cy="10.5" r="3.6" {_stroke(pa, 2.0)}/>'
            f'<path d="M6.8 23.5C7.4 19.6 9.8 17.8 13 17.8S18.6 19.6 19.2 23.5" {_stroke(pa, 2.0)}/>'
            f'<path d="M20 12H26.5M24 9.5L26.5 12L24 14.5M26.5 18.5H20M22.5 16L20 18.5L22.5 21" '
            f'{_stroke(pa, 1.9)}/>',
            32, "0 0 32 32",
        ),
        [32], False,
    )

    # --- Password visibility icons ---
    icons["password-show"] = (
        svg_wrap(
            f'<path d="M1.8 8C3.2 5.3 5.4 4 8 4S12.8 5.3 14.2 8C12.8 10.7 10.6 12 8 12'
            f'S3.2 10.7 1.8 8Z" {_stroke(pf, 1.4)}/>'
            f'<circle cx="8" cy="8" r="2" fill="{pf}"/>',
            16, "0 0 16 16",
        ),
        [16], False,
    )
    icons["password-hide"] = (
        svg_wrap(
            f'<path d="M1.8 8C3.2 5.3 5.4 4 8 4S12.8 5.3 14.2 8C12.8 10.7 10.6 12 8 12'
            f'S3.2 10.7 1.8 8Z" {_stroke(pf, 1.4)} opacity="0.7"/>'
            f'<path d="M2.5 2.5L13.5 13.5" {_stroke(pa, 1.6)}/>',
            16, "0 0 16 16",
        ),
        [16], False,
    )

    # --- Media OSD player controls ---
    icons["player-play-pause-symbolic"] = (
        svg_wrap(
            f'<path d="M11 14L24 24L11 34Z" fill="{pa}"/>'
            f'<rect x="27.5" y="14.5" width="3.8" height="19" rx="1.2" fill="{pa}"/>'
            f'<rect x="34.2" y="14.5" width="3.8" height="19" rx="1.2" fill="{pa}"/>',
            48, "0 0 48 48",
        ),
        [48], True,
    )
    icons["player-next-symbolic"] = (
        svg_wrap(
            f'<path d="M11 14L23.5 24L11 34Z" fill="{pa}"/>'
            f'<path d="M23 14L35.5 24L23 34Z" fill="{pa}"/>'
            f'<rect x="35.5" y="14.5" width="3.5" height="19" rx="1" fill="{pa}"/>',
            48, "0 0 48 48",
        ),
        [48], True,
    )
    icons["player-previous-symbolic"] = (
        svg_wrap(
            f'<rect x="9" y="14.5" width="3.5" height="19" rx="1" fill="{pa}"/>'
            f'<path d="M25 14L12.5 24L25 34Z" fill="{pa}"/>'
            f'<path d="M37 14L24.5 24L37 34Z" fill="{pa}"/>',
            48, "0 0 48 48",
        ),
        [48], True,
    )

    # --- Standard GTK toolbar icons for cohesive Light & Dark UX ---
    icons["go-up"] = (
        svg_wrap(f'<path d="M12 18.5V5.5M6.5 11L12 5.5L17.5 11" {_stroke(fg, 2.0)}/>', 24),
        [16, 22, 24], True,
    )
    icons["go-down"] = (
        svg_wrap(f'<path d="M12 5.5V18.5M6.5 13L12 18.5L17.5 13" {_stroke(fg, 2.0)}/>', 24),
        [16, 22, 24], True,
    )
    icons["go-home"] = (
        svg_wrap(
            f'<path d="M4.5 11.2L12 4.8L19.5 11.2M6.5 9.8V18.8H17.5V9.8" {_stroke(fg, 1.9)}/>'
            f'<path d="M10 18.8V14H14V18.8" {_stroke(fg, 1.7)}/>',
            24,
        ),
        [16, 22, 24], True,
    )
    icons["view-refresh"] = (
        svg_wrap(
            f'<path d="M18.8 12A6.8 6.8 0 1 1 16.8 7.2" {_stroke(fg, 2.0)}/>'
            f'<path d="M17.5 4.2V8.2H13.5" {_stroke(fg, 2.0)}/>',
            24,
        ),
        [16, 22, 24], True,
    )
    icons["list-add"] = (
        svg_wrap(f'<path d="M12 5.5V18.5M5.5 12H18.5" {_stroke(fg, 2.2)}/>', 24),
        [16, 22, 24], True,
    )
    icons["list-remove"] = (
        svg_wrap(f'<path d="M5.5 12H18.5" {_stroke(fg, 2.2)}/>', 24),
        [16, 22, 24], True,
    )
    icons["folder-new"] = (
        svg_wrap(
            f'<path d="M3.5 7.2A1.7 1.7 0 0 1 5.2 5.5H9.4L11.2 7.5H18.8'
            f'A1.7 1.7 0 0 1 20.5 9.2V17.3A1.7 1.7 0 0 1 18.8 19H5.2'
            f'A1.7 1.7 0 0 1 3.5 17.3Z" {_stroke(fg, 1.8)}/>'
            f'<path d="M12 10.5V16M9.2 13.2H14.8" {_stroke(p.accent, 2.0)}/>',
            24,
        ),
        [16, 22, 24], True,
    )
    icons["edit-delete"] = (
        svg_wrap(
            f'<path d="M5.5 7H18.5M9 7V5.2A1.2 1.2 0 0 1 10.2 4H13.8A1.2 1.2 0 0 1 15 5.2V7'
            f'M7 7L7.8 18.5A1.5 1.5 0 0 0 9.3 20H14.7A1.5 1.5 0 0 0 16.2 18.5L17 7" '
            f'{_stroke(fg, 1.8)}/>'
            f'<path d="M10.2 10.5V16.2M13.8 10.5V16.2" {_stroke(fg, 1.6)}/>',
            24,
        ),
        [16, 22, 24], True,
    )
    icons["edit-copy"] = (
        svg_wrap(
            f'<rect x="8.5" y="8" width="10.5" height="12" rx="1.6" {_stroke(fg, 1.8)}/>'
            f'<path d="M15.5 8V5.6A1.6 1.6 0 0 0 13.9 4H6.6A1.6 1.6 0 0 0 5 5.6V14.4'
            f'A1.6 1.6 0 0 0 6.6 16H8.5" {_stroke(fg, 1.8)}/>',
            24,
        ),
        [16, 22, 24], True,
    )
    icons["edit-cut"] = (
        svg_wrap(
            f'<circle cx="7" cy="17" r="2.5" {_stroke(fg, 1.8)}/>'
            f'<circle cx="17" cy="17" r="2.5" {_stroke(fg, 1.8)}/>'
            f'<path d="M8.6 14.8L16.5 5M15.4 14.8L7.5 5" {_stroke(fg, 1.8)}/>',
            24,
        ),
        [16, 22, 24], True,
    )
    icons["edit-paste"] = (
        svg_wrap(
            f'<rect x="5.5" y="5.5" width="13" height="15" rx="1.8" {_stroke(fg, 1.8)}/>'
            f'<rect x="9" y="3.5" width="6" height="3.2" rx="1" fill="{fg}"/>'
            f'<path d="M8.8 11.5H15.2M8.8 15H13.5" {_stroke(fg, 1.6)}/>',
            24,
        ),
        [16, 22, 24], True,
    )
    icons["document-save"] = (
        svg_wrap(
            f'<path d="M5 4.5H16.5L19.5 7.5V19A1.5 1.5 0 0 1 18 20.5H6'
            f'A1.5 1.5 0 0 1 4.5 19V6A1.5 1.5 0 0 1 6 4.5Z" {_stroke(fg, 1.8)}/>'
            f'<rect x="8" y="4.5" width="7" height="4.5" {_stroke(fg, 1.5)}/>'
            f'<rect x="7.5" y="13.5" width="9" height="7" {_stroke(fg, 1.5)}/>',
            24,
        ),
        [16, 22, 24], True,
    )

    return icons
