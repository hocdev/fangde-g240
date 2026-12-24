#!/usr/bin/env bash
set -u

PASS=0
FAIL=0
WARN=0

ok()   { echo -e "\e[32m[PASS]\e[0m $1"; PASS=$((PASS + 1)); }
fail() { echo -e "\e[31m[FAIL]\e[0m $1"; FAIL=$((FAIL + 1)); }
warn() { echo -e "\e[33m[WARN]\e[0m $1"; WARN=$((WARN + 1)); }

echo "============================================================"
echo "  VOS / Fangde G240 - Full Debian 13 Verification Suite     "
echo "============================================================"
echo

# 1. OS & Kernel
echo "--- 1. OS & Kernel ---"
if grep -qi 'trixie\|13' /etc/os-release 2>/dev/null; then
  ok "OS release: $(grep '^PRETTY_NAME=' /etc/os-release | cut -d= -f2- | tr -d '"')"
else
  fail "Not Debian 13: $(grep '^PRETTY_NAME=' /etc/os-release 2>/dev/null || echo unknown)"
fi
echo "       Kernel: $(uname -r)"

# 2. Branding & Hostname
echo "--- 2. Branding & Hostname ---"
hn="$(hostname 2>/dev/null || true)"
if [[ "$hn" == "VOS" ]]; then
  ok "Hostname / Device Name = $hn"
else
  fail "Hostname expected 'VOS', got '$hn'"
fi

if grep -q 'NAME_EN="VOS Desktop OS V5.0"' /etc/nfs/info 2>/dev/null; then
  ok "/etc/nfs/info OS Name = VOS Desktop OS V5.0"
else
  fail "/etc/nfs/info missing VOS Desktop OS V5.0"
fi

# 3. Package Integrity & All Fangde .debs Installed
echo "--- 3. All Fangde Packages Installed (dpkg) ---"
audit="$(dpkg --audit 2>&1)"
if [[ -z "$audit" ]]; then
  ok "dpkg --audit clean (0 broken packages)"
else
  fail "dpkg --audit reported issues:"
  echo "$audit"
fi

CORE_PKGS=(
  # Built from src/ (16)
  found-desktop
  found-desktop-common
  found-control-center
  found-session
  found-settings-daemon
  found-tools
  libmutter-6-0
  mutter
  mutter-common
  libfound-desktop-4
  libfound-gtk3
  nemo
  nemo-data
  libnemo-extension1
  # Original custom-debs/ (17 installed)
  found-desktop-environment
  found-control-center-data
  found-backgrounds
  found-gsettings-schemas
  found-icon-theme
  found-session-common
  found-themes
  libfound-desktop-data
  libfound-gtk-data
  nemo-share
  cdos-plymouth-theme-nfslogo
  cdos-picturebrowser
  cdos-stacer
  mintstick
  nfs-drawing
  nfs-fontmanager
  nfs-installer-settings
  # Debian 13 native replacements (5)
  calamares
  file-roller
  nemo-fileroller
  mpv
  xfce4-screenshooter
)

missing_pkgs=()
for pkg in "${CORE_PKGS[@]}"; do
  if ! dpkg -s "$pkg" >/dev/null 2>&1; then
    missing_pkgs+=("$pkg")
  fi
done
if ((${#missing_pkgs[@]} == 0)); then
  ok "All ${#CORE_PKGS[@]} required Fangde + Debian 13 packages are installed"
else
  for p in "${missing_pkgs[@]}"; do
    fail "Package NOT installed: $p"
  done
fi

# Verify Fangde original Nemo 4.8.6 (not Debian 6.4)
nemo_ver="$(dpkg-query -W -f='${Version}' nemo 2>/dev/null || echo none)"
if [[ "$nemo_ver" == 1:4.8.6* ]]; then
  ok "Fangde original Nemo 4.8.6 active (version: $nemo_ver)"
else
  fail "Expected Fangde Nemo 1:4.8.6*, got '$nemo_ver'"
fi

# 4. Live Running Desktop Services
echo "--- 4. Running Desktop Daemons ---"
for proc in cdos-session-binary cdos-desktop cdos-settings-daemon nemo-desktop; do
  if pgrep -x "$proc" >/dev/null 2>&1 || pgrep -f "$proc" >/dev/null 2>&1; then
    ok "Running: $proc"
  else
    fail "NOT running: $proc"
  fi
done

# 5. Deep ldd Check on ALL Fangde Binaries & Shared Libraries
echo "--- 5. Shared Library Check (ldd) Across All Core ELF Files ---"
ELF_TARGETS=(
  /usr/bin/cdos-desktop
  /usr/bin/found-desktop-settings
  /usr/bin/found-screensaver
  /usr/bin/found-nm-dialogs
  /usr/libexec/cdos-user-verify
  /usr/lib/x86_64-linux-gnu/found-desktop/libcdos-desktop.so
  /usr/lib/x86_64-linux-gnu/found-desktop/libst-1.0.so
  /usr/lib/x86_64-linux-gnu/found-desktop/libgvc.so
  /usr/lib/x86_64-linux-gnu/found-desktop/libcroco-0.6.so.3
  /usr/bin/found-control-center
  /usr/libexec/gnome-control-center-search-provider
  /usr/libexec/cc-remote-login-helper
  /usr/libexec/gnome-control-center-print-renderer
  /usr/lib/cdos-session/cdos-session-binary
  /usr/lib/found-settings-daemon/cdos-settings-daemon
  /usr/lib/cdos-settings-daemon-3.0/libcsd.so
  /usr/lib/x86_64-linux-gnu/libmutter-6.so.0.0.0
  /usr/lib/x86_64-linux-gnu/libfound-desktop-4.so.0.0.0
  /usr/lib/x86_64-linux-gnu/libfound-gtk3.so.0.0.0
  /usr/bin/nemo
  /usr/bin/nemo-desktop
  /usr/lib/x86_64-linux-gnu/libnemo-extension.so.1.4.0
  /usr/lib/x86_64-linux-gnu/nemo/extensions-3.0/libnemo-share.so
  /usr/bin/calamares
  /usr/bin/stacer
  /usr/bin/cdos-picturebrowser
)

ldd_ok=0
ldd_fail=0
for b in "${ELF_TARGETS[@]}"; do
  if [[ ! -e "$b" ]]; then
    fail "Missing ELF: $b"
    ldd_fail=$((ldd_fail + 1))
    continue
  fi
  missing="$(ldd "$b" 2>&1 | grep 'not found' || true)"
  if [[ -z "$missing" ]]; then
    ldd_ok=$((ldd_ok + 1))
  else
    fail "ldd missing libs in $b:"
    echo "$missing"
    ldd_fail=$((ldd_fail + 1))
  fi
done
if ((ldd_fail == 0)); then
  ok "All $ldd_ok core ELF binaries/libraries passed ldd (0 missing .so)"
fi

# Check all found-settings-daemon plugins (*.so)
plugin_bad=0
plugin_cnt=0
for so in /usr/lib/cdos-settings-daemon-3.0/lib*.so; do
  [[ -e "$so" ]] || continue
  plugin_cnt=$((plugin_cnt + 1))
  missing="$(ldd "$so" 2>&1 | grep 'not found' || true)"
  if [[ -n "$missing" ]]; then
    fail "Settings plugin missing lib: $so"
    echo "$missing"
    plugin_bad=$((plugin_bad + 1))
  fi
done
if ((plugin_cnt > 0 && plugin_bad == 0)); then
  ok "All $plugin_cnt found-settings-daemon plugins passed ldd"
elif ((plugin_cnt == 0)); then
  fail "No found-settings-daemon plugins found in /usr/lib/cdos-settings-daemon-3.0/"
fi

# 6. Original Fangde Behavior & Theme Checks
echo "--- 6. Fangde Desktop Behavior & Assets ---"
if [[ -f /etc/xdg/autostart/nemo-autostart.desktop ]] && ! grep -q 'OnlyShowIn=X-Cinnamon' /etc/xdg/autostart/nemo-autostart.desktop; then
  ok "Original Fangde nemo-autostart.desktop active"
else
  fail "nemo-autostart.desktop missing or restricted to X-Cinnamon"
fi

if command -v gsettings >/dev/null 2>&1; then
  icon_theme="$(gsettings get org.cdos.desktop.interface icon-theme 2>/dev/null || echo '')"
  gtk_theme="$(gsettings get org.cdos.desktop.interface gtk-theme 2>/dev/null || echo '')"
  if [[ "$icon_theme" == "'Found'" && "$gtk_theme" == "'Found'" ]]; then
    ok "Themes match original: icon=$icon_theme, gtk=$gtk_theme"
  else
    warn "Themes differ from default Found: icon=$icon_theme, gtk=$gtk_theme"
  fi
fi

if grep -q 'id="os_logo"' /usr/share/icons/Found/places/scalable/start-here.svg 2>/dev/null; then
  ok "Start menu icon updated (OS SVG)"
else
  fail "Start menu icon NOT updated"
fi
for img in /usr/share/pixmaps/install-nfs.png /usr/share/found-control-center/pixmaps/found-logo.png; do
  if [[ -f "$img" ]]; then
    ok "Asset present: $img"
  else
    fail "Missing asset: $img"
  fi
done

# 7. Display / XRandR
echo "--- 7. Display / XRandR ---"
if command -v xrandr >/dev/null 2>&1 && [[ -n "${DISPLAY:-}" ]]; then
  connected="$(xrandr --query 2>/dev/null | grep ' connected' || true)"
  if [[ -n "$connected" ]]; then
    ok "Connected display: $connected"
  else
    fail "xrandr found no connected display"
  fi
else
  warn "Skipped xrandr (no DISPLAY or xrandr missing)"
fi

# 8. CLI Smoke Tests for Installed Apps
echo "--- 8. Application Smoke Tests ---"
check_cmd() {
  local label="$1"; shift
  if timeout 5 "$@" >/dev/null 2>&1; then
    ok "App OK: $label"
  else
    fail "App failed ($label): $*"
  fi
}

check_cmd "nemo --version" nemo --version
check_cmd "found-control-center --version" found-control-center --version
check_cmd "mpv --version" mpv --version
check_cmd "file-roller --version" file-roller --version
check_cmd "xfce4-screenshooter --version" xfce4-screenshooter --version
for app in calamares stacer cdos-picturebrowser mintstick; do
  if command -v "$app" >/dev/null 2>&1; then
    ok "App binary present: $app ($(command -v "$app"))"
  else
    fail "App binary missing: $app"
  fi
done
if python3 -c "import gi; gi.require_version('Gtk', '3.0'); import pandas; import PyQt5" >/dev/null 2>&1; then
  ok "Python runtime deps OK (GTK3/gi, pandas, PyQt5 for drawing/mintstick/fontmanager)"
else
  fail "Python runtime deps missing for drawing/mintstick/fontmanager"
fi

echo
echo "============================================================"
echo "  SUMMARY: $PASS passed, $FAIL failed, $WARN warnings"
echo "============================================================"
read -rp "Press Enter to close..."
