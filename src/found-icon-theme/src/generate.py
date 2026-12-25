#!/usr/bin/env python3
"""Master generator for reconstructed VOS found-icon-theme (Found, FoundDark, FoundSnow).

Usage:
    python3 generate.py <stage_dir> [--svg-only] [--workers N]
"""

import argparse
from concurrent.futures import ThreadPoolExecutor, as_completed
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

SCRIPT_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(SCRIPT_DIR))

from cursors import (
    CURSOR_SIZES,
    DARK_CURSOR,
    FOUND_CURSOR_SYMLINKS,
    LIGHT_CURSOR,
    SPINNER_DELAY_MS,
    build_canonical_cursors,
    decode_png_rgba,
    pack_xcursor,
)
from icons_actions import build_action_icons
from icons_apps_mime_cat import (
    build_app_icons,
    build_category_icons,
    build_mimetype_icons,
)
from icons_places_devices import build_devices_icons, build_places_icons
from icons_status import build_status_icons
from palette import FOUND_DARK, FOUND_LIGHT, ThemePalette


# Extra 16px SVG-only icon names expected directly in <cat>/16/
SVG_AT_16 = {
    ("actions", "window-close-symbolic"),
    ("actions", "search-history-symbolic"),
    ("places", "pan-down-symbolic"),
    ("places", "pan-end-symbolic"),
    ("places", "performance-symbolic"),
    ("places", "software-installed-symbolic"),
    ("places", "sidebar-desktop-symbolic"),
    ("places", "sidebar-documents-symbolic"),
    ("places", "sidebar-download-symbolic"),
    ("places", "sidebar-harddisk-symbolic"),
    ("places", "sidebar-music-symbolic"),
    ("places", "sidebar-network-symbolic"),
    ("places", "sidebar-pictures-symbolic"),
    ("places", "sidebar-recent-symbolic"),
    ("places", "sidebar-trash-symbolic"),
    ("places", "sidebar-videos-symbolic"),
}

START_HERE_SVG_SIZES = (16, 22, 24, 32, 48, 64, 128)


def _index_theme_content(theme_name: str, display_name: str, inherits: str, comment: str, dirs: list[str]) -> str:
    ctx_map = {
        "actions": "Actions",
        "apps": "Applications",
        "categories": "Categories",
        "devices": "Devices",
        "mimetypes": "MimeTypes",
        "places": "Places",
        "status": "Status",
    }
    lines = [
        "[Icon Theme]",
        "Type=X-Found-Icontheme",
        f"Name={display_name}",
        f"Inherits={inherits}",
        f"Comment={comment}",
        f"Directories={','.join(dirs)}",
        "",
        "Example=directory-x-normal",
        "",
    ]
    for d in dirs:
        cat, sz = d.split("/", 1)
        ctx = ctx_map.get(cat, "Misc")
        lines.append(f"[{d}]")
        if sz == "scalable":
            lines.extend(["Size=96", f"Context={ctx}", "Type=Scalable", "MinSize=16", "MaxSize=256", ""])
        else:
            lines.extend([f"Size={sz}", f"Context={ctx}", "Type=Fixed", ""])
    return "\n".join(lines)


def _write_text(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8", newline="\n")


def _make_symlink(link_path: Path, target: str) -> None:
    link_path.parent.mkdir(parents=True, exist_ok=True)
    if link_path.is_symlink() or link_path.exists():
        link_path.unlink()
    os.symlink(target, link_path)


def _render_svg_to_png(rsvg_bin: str, svg_path: Path, png_path: Path, size: int) -> None:
    png_path.parent.mkdir(parents=True, exist_ok=True)
    res = subprocess.run(
        [rsvg_bin, "-w", str(size), "-h", str(size), str(svg_path), "-o", str(png_path)],
        stdout=subprocess.DEVNULL,
        stderr=subprocess.PIPE,
        text=True,
    )
    if res.returncode != 0:
        raise RuntimeError(f"rsvg-convert failed for {svg_path}: {res.stderr.strip()}")


def _collect_theme_icons(palette: ThemePalette) -> dict[str, dict[str, tuple[str, list[int], bool]]]:
    return {
        "actions": build_action_icons(palette),
        "apps": build_app_icons(palette),
        "categories": build_category_icons(palette),
        "devices": build_devices_icons(palette),
        "mimetypes": build_mimetype_icons(palette),
        "places": build_places_icons(palette),
        "status": build_status_icons(palette),
    }


def _apply_icon_symlinks(theme_dir: Path, svg_only: bool) -> None:
    """Create all expected Found / FoundDark icon compatibility symlinks."""
    def link_sizes(cat: str, sizes: list[int], link_stem: str, target_stem: str, include_scalable: bool = False) -> None:
        if not svg_only:
            for sz in sizes:
                tgt = theme_dir / cat / str(sz) / f"{target_stem}.png"
                if tgt.exists():
                    _make_symlink(theme_dir / cat / str(sz) / f"{link_stem}.png", f"{target_stem}.png")
        if include_scalable:
            tgt = theme_dir / cat / "scalable" / f"{target_stem}.svg"
            if tgt.exists():
                _make_symlink(theme_dir / cat / "scalable" / f"{link_stem}.svg", f"{target_stem}.svg")

    # Actions
    link_sizes("actions", [16, 22, 24], "found-systray-group", "found-go-up")

    # Devices
    for alias in (
        "drive-harddisk-solidstate-symbolic",
        "drive-harddisk-symbolic",
        "drive-removable-media-symbolic",
    ):
        link_sizes("devices", [16, 22, 24, 32, 48, 64, 128], alias, "drive-removable-media", include_scalable=True)

    # Mimetypes
    link_sizes("mimetypes", [16, 22, 24, 32, 48], "application-x-webarchive", "package-x-generic", include_scalable=True)

    # Places
    place_sizes = [16, 22, 24, 32, 48, 64, 128]
    link_sizes("places", place_sizes, "folder-remote-symbolic", "computer", include_scalable=True)
    link_sizes("places", place_sizes, "network-workgroup-symbolic", "folder-remote", include_scalable=True)
    link_sizes("places", place_sizes, "user-home-symbolic", "user-home", include_scalable=True)
    link_sizes("places", place_sizes, "user-trash-symbolic", "user-trash", include_scalable=True)
    link_sizes("places", place_sizes, "user-trash-full-symbolic", "user-trash-full", include_scalable=True)
    # Standard folder aliases for GTK / Nemo
    for alias, tgt in (
        ("folder-documents", "folder-documents-symbolic"),
        ("folder-download", "folder-download-symbolic"),
        ("folder-music", "folder-music-symbolic"),
        ("folder-pictures", "folder-pictures-symbolic"),
        ("folder-publicshare", "folder-publicshare-symbolic"),
        ("folder-templates", "folder-templates-symbolic"),
        ("folder-videos", "folder-videos-symbolic"),
        ("user-desktop", "user-desktop-symbolic"),
    ):
        link_sizes("places", place_sizes, alias, tgt, include_scalable=True)

    # Status
    link_sizes("status", [16], "found-battery-empty", "found-battery-ten")
    link_sizes("status", [16, 24], "found-network-wireless-signal-good", "found-network-wireless-signal-ok")
    link_sizes(
        "status",
        [16, 24],
        "found-network-wireless-signal-good-encrypted",
        "found-network-wireless-signal-ok-encrypted",
    )
    for stage in (1, 2, 3):
        for frame in range(1, 12):
            if stage == 1 and frame == 1:
                continue
            link_sizes("status", [16], f"nm-stage0{stage}-connecting{frame:02d}", "nm-stage01-connecting01")


def _generate_cursor_theme(
    theme_dir: Path,
    palette,
    rsvg_bin: str | None,
    tmp_dir: Path,
    workers: int,
    svg_only: bool,
) -> int:
    cursors_dir = theme_dir / "cursors"
    cursors_dir.mkdir(parents=True, exist_ok=True)
    canonical = build_canonical_cursors(palette)

    if svg_only:
        for name, (_hot, frames) in canonical.items():
            _write_text(cursors_dir / f"{name}.svg", frames[0])
        return len(canonical)

    assert rsvg_bin is not None
    work_dir = tmp_dir / f"cur_{theme_dir.name}"
    work_dir.mkdir(parents=True, exist_ok=True)

    # 1. Write all unique SVG frames and collect raster jobs
    render_jobs: list[tuple[Path, Path, int]] = []
    frame_pngs: dict[tuple[str, int, int], Path] = {}

    for name, (_hot, frames) in canonical.items():
        for fidx, svg_text in enumerate(frames):
            svg_path = work_dir / f"{name}_f{fidx}.svg"
            _write_text(svg_path, svg_text)
            for sz in CURSOR_SIZES:
                png_path = work_dir / f"{name}_f{fidx}_{sz}.png"
                frame_pngs[(name, fidx, sz)] = png_path
                render_jobs.append((svg_path, png_path, sz))

    with ThreadPoolExecutor(max_workers=workers) as pool:
        futs = [pool.submit(_render_svg_to_png, rsvg_bin, s, p, sz) for s, p, sz in render_jobs]
        for fut in as_completed(futs):
            fut.result()

    # 2. Pack each canonical cursor into an Xcursor binary
    for name, ((hx32, hy32), frames) in canonical.items():
        images = []
        delay = SPINNER_DELAY_MS if len(frames) > 1 else 0
        for sz in CURSOR_SIZES:
            hx = max(0, min(sz - 1, round(hx32 * sz / 32.0)))
            hy = max(0, min(sz - 1, round(hy32 * sz / 32.0)))
            for fidx in range(len(frames)):
                w, h, rgba = decode_png_rgba(frame_pngs[(name, fidx, sz)].read_bytes())
                images.append((sz, w, h, hx, hy, delay, rgba))
        (cursors_dir / name).write_bytes(pack_xcursor(images))

    # 3. Create full X11/GTK/Qt/CSS cursor symlinks
    for link_name, target_name in sorted(FOUND_CURSOR_SYMLINKS.items()):
        if link_name not in canonical:
            _make_symlink(cursors_dir / link_name, target_name)

    return len(canonical)


def _verify_no_broken_symlinks(root: Path) -> None:
    broken = []
    for dirpath, _dirnames, filenames in os.walk(root):
        for fn in filenames:
            p = Path(dirpath) / fn
            if p.is_symlink() and not p.exists():
                broken.append((str(p.relative_to(root)), os.readlink(p)))
    if broken:
        details = "\n".join(f"  {a} -> {b}" for a, b in broken[:20])
        raise RuntimeError(f"Found {len(broken)} broken symlinks:\n{details}")


def generate_all(stage_dir: Path, svg_only: bool = False, workers: int = 4) -> None:
    icons_root = stage_dir / "usr" / "share" / "icons"
    rsvg_bin = None if svg_only else shutil.which("rsvg-convert")
    if not svg_only and not rsvg_bin:
        raise RuntimeError(
            "rsvg-convert not found. Install librsvg2-bin (or pass --svg-only for SVG validation)."
        )

    with tempfile.TemporaryDirectory(prefix="found-icon-gen-") as tmp_str:
        tmp_dir = Path(tmp_str)
        render_jobs: list[tuple[Path, Path, int]] = []

        themes = [
            (
                FOUND_LIGHT,
                "Found",
                "Classic",
                "Adwaita,gnome,hicolor",
                "VOS Found Light icon theme reconstructed from clean vector sources.",
            ),
            (
                FOUND_DARK,
                "FoundDark",
                "Dark",
                "Found,Adwaita,gnome,hicolor",
                "VOS Found Dark icon theme reconstructed from clean vector sources.",
            ),
        ]

        for palette, dir_name, display_name, inherits, comment in themes:
            theme_dir = icons_root / dir_name
            theme_dir.mkdir(parents=True, exist_ok=True)
            by_cat = _collect_theme_icons(palette)
            used_dirs: set[str] = set()

            for cat, cat_icons in by_cat.items():
                for icon_name, (svg_text, png_sizes, write_scalable) in cat_icons.items():
                    # Always stage a source SVG for rasterization
                    src_svg = tmp_dir / dir_name / cat / f"{icon_name}.svg"
                    _write_text(src_svg, svg_text)

                    if write_scalable:
                        out_svg = theme_dir / cat / "scalable" / f"{icon_name}.svg"
                        _write_text(out_svg, svg_text)
                        used_dirs.add(f"{cat}/scalable")

                    if (cat, icon_name) in SVG_AT_16:
                        _write_text(theme_dir / cat / "16" / f"{icon_name}.svg", svg_text)
                        used_dirs.add(f"{cat}/16")

                    if cat == "places" and icon_name == "start-here":
                        for sz in START_HERE_SVG_SIZES:
                            sized_svg = svg_text.replace('width="64" height="64"', f'width="{sz}" height="{sz}"', 1)
                            _write_text(theme_dir / "places" / str(sz) / "start-here.svg", sized_svg)
                            used_dirs.add(f"places/{sz}")

                    for sz in png_sizes:
                        used_dirs.add(f"{cat}/{sz}")
                        if not svg_only:
                            out_png = theme_dir / cat / str(sz) / f"{icon_name}.png"
                            render_jobs.append((src_svg, out_png, sz))

            sorted_dirs = sorted(
                used_dirs,
                key=lambda s: (s.split("/")[0], 9999 if s.endswith("/scalable") else int(s.split("/")[1])),
            )
            _write_text(
                theme_dir / "index.theme",
                _index_theme_content(dir_name, display_name, inherits, comment, sorted_dirs),
            )

        # Render all icon PNGs in parallel
        if not svg_only and render_jobs:
            assert rsvg_bin is not None
            with ThreadPoolExecutor(max_workers=workers) as pool:
                futs = [pool.submit(_render_svg_to_png, rsvg_bin, s, p, sz) for s, p, sz in render_jobs]
                for fut in as_completed(futs):
                    fut.result()

        # Apply compatibility symlinks for Found and FoundDark
        for _, dir_name, _, _, _ in themes:
            _apply_icon_symlinks(icons_root / dir_name, svg_only=svg_only)

        # Cursor themes: Found (Dark pointer) & FoundSnow (Light pointer)
        found_dir = icons_root / "Found"
        snow_dir = icons_root / "FoundSnow"
        snow_dir.mkdir(parents=True, exist_ok=True)

        _write_text(
            found_dir / "cursor.theme",
            "[Icon Theme]\nType=X-Found-Cursortheme\nName=Black\nInherits=Adwaita\n",
        )
        _write_text(
            snow_dir / "cursor.theme",
            "[Icon Theme]\nType=X-Found-Cursortheme\nName=Snow\nInherits=Adwaita\n",
        )
        _write_text(
            snow_dir / "index.theme",
            "[Icon Theme]\nName=FoundSnow\nComment=VOS Light Pointer Cursor Theme\nInherits=Adwaita\n",
        )

        n_dark = _generate_cursor_theme(found_dir, DARK_CURSOR, rsvg_bin, tmp_dir, workers, svg_only)
        n_light = _generate_cursor_theme(snow_dir, LIGHT_CURSOR, rsvg_bin, tmp_dir, workers, svg_only)

    if not svg_only:
        _verify_no_broken_symlinks(icons_root)

    print(
        f"Generated found-icon-theme: {len(render_jobs)} icon PNGs, "
        f"{n_dark} Found cursors, {n_light} FoundSnow cursors (svg_only={svg_only})"
    )


def main() -> None:
    parser = argparse.ArgumentParser(description="Generate VOS found-icon-theme assets.")
    parser.add_argument("stage_dir", type=Path, help="Package staging root directory")
    parser.add_argument("--svg-only", action="store_true", help="Only write SVGs (skip PNG/Xcur rasterization)")
    parser.add_argument("--workers", type=int, default=os.cpu_count() or 4, help="Parallel render workers")
    args = parser.parse_args()
    generate_all(args.stage_dir, svg_only=args.svg_only, workers=max(1, args.workers))


if __name__ == "__main__":
    main()
