"""Shared SVG helpers and VOS color palettes for Found and FoundDark themes."""

from dataclasses import dataclass


@dataclass(frozen=True)
class ThemePalette:
    name: str
    # Light/Dark window symbolic UI foregrounds (e.g., titlebar, Nemo toolbar)
    ui_fg: str
    ui_muted: str
    # Taskbar / start menu / OSD foregrounds (always rendered on dark surfaces)
    panel_fg: str
    panel_hover: str
    panel_active: str
    panel_dim: str
    # Accent colors
    accent: str
    accent_bright: str
    accent_dark: str
    sidebar_accent: str
    # Folder / Places palette
    folder_back: str
    folder_front_top: str
    folder_front_bot: str
    folder_glyph: str
    folder_stroke: str
    # Device / Drive palette
    metal_top: str
    metal_bot: str
    metal_edge: str
    screen_top: str
    screen_bot: str
    # Document / Mimetype palette
    paper_top: str
    paper_bot: str
    paper_fold: str
    paper_stroke: str
    paper_line: str
    # Semantic status colors
    ok: str
    warn: str
    danger: str


FOUND_LIGHT = ThemePalette(
    name="Found",
    ui_fg="#4b5563",
    ui_muted="#8b95a5",
    panel_fg="#e5ebf1",
    panel_hover="#f4f8fc",
    panel_active="#ffffff",
    panel_dim="#7b8794",
    accent="#0d9488",
    accent_bright="#2dd4bf",
    accent_dark="#115e59",
    sidebar_accent="#1a8cff",
    folder_back="#d48e15",
    folder_front_top="#ffd452",
    folder_front_bot="#f0a81c",
    folder_glyph="#995d06",
    folder_stroke="#c47d0e",
    metal_top="#e2e8f0",
    metal_bot="#94a3b8",
    metal_edge="#64748b",
    screen_top="#0ea5e9",
    screen_bot="#1d4ed8",
    paper_top="#ffffff",
    paper_bot="#e9eef5",
    paper_fold="#cbd5e1",
    paper_stroke="#94a3b8",
    paper_line="#64748b",
    ok="#22c55e",
    warn="#f59e0b",
    danger="#ef4444",
)

FOUND_DARK = ThemePalette(
    name="FoundDark",
    ui_fg="#d5dce4",
    ui_muted="#94a3b8",
    panel_fg="#e8eef5",
    panel_hover="#f5f9fd",
    panel_active="#ffffff",
    panel_dim="#64748b",
    accent="#14b8a6",
    accent_bright="#5eead4",
    accent_dark="#0f766e",
    sidebar_accent="#38bdf8",
    folder_back="#0f5c73",
    folder_front_top="#2cb5c9",
    folder_front_bot="#137a94",
    folder_glyph="#083344",
    folder_stroke="#0c4a6e",
    metal_top="#64748b",
    metal_bot="#334155",
    metal_edge="#1e293b",
    screen_top="#06b6d4",
    screen_bot="#1e3a8a",
    paper_top="#334155",
    paper_bot="#1e293b",
    paper_fold="#475569",
    paper_stroke="#64748b",
    paper_line="#94a3b8",
    ok="#4ade80",
    warn="#fbbf24",
    danger="#f87171",
)


def svg_wrap(body: str, size: int = 24, viewbox: str = "0 0 24 24", defs: str = "") -> str:
    """Wrap SVG elements in a clean, minimal, valid SVG document."""
    defs_block = f"<defs>{defs}</defs>" if defs else ""
    return (
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{size}" height="{size}" '
        f'viewBox="{viewbox}">{defs_block}{body}</svg>\n'
    )


def grad_v(gid: str, c1: str, c2: str) -> str:
    return (
        f'<linearGradient id="{gid}" x1="0" y1="0" x2="0" y2="1">'
        f'<stop offset="0%" stop-color="{c1}"/>'
        f'<stop offset="100%" stop-color="{c2}"/>'
        f"</linearGradient>"
    )


def grad_d(gid: str, c1: str, c2: str) -> str:
    return (
        f'<linearGradient id="{gid}" x1="0" y1="0" x2="1" y2="1">'
        f'<stop offset="0%" stop-color="{c1}"/>'
        f'<stop offset="100%" stop-color="{c2}"/>'
        f"</linearGradient>"
    )
