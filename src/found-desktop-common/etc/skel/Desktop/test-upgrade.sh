#!/usr/bin/env bash
set -u

PASS=0
FAIL=0

ok()   { echo -e "\e[32m[PASS]\e[0m $1"; PASS=$((PASS + 1)); }
fail() { echo -e "\e[31m[FAIL]\e[0m $1"; FAIL=$((FAIL + 1)); }

echo "=============================================="
echo "  VOS Desktop - Debian 13 Upgrade Test Suite  "
echo "=============================================="
echo

# 1. Debian 13 (Trixie) & Kernel
echo "--- 1. OS & Kernel ---"
if grep -qi 'trixie\|13' /etc/os-release 2>/dev/null; then
  ok "OS release: $(grep '^PRETTY_NAME=' /etc/os-release | cut -d= -f2- | tr -d '"')"
else
  fail "Not Debian 13: $(grep '^PRETTY_NAME=' /etc/os-release 2>/dev/null || echo unknown)"
fi
echo "       Kernel: $(uname -r)"

# 2. Hostname & /etc/nfs/info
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

# 3. dpkg integrity
echo "--- 3. Package Integrity ---"
audit="$(dpkg --audit 2>&1)"
if [[ -z "$audit" ]]; then
  ok "dpkg --audit clean (0 broken packages)"
else
  fail "dpkg --audit reported issues:"
  echo "$audit"
fi

if dpkg -s vos-compat-libs >/dev/null 2>&1; then
  ok "vos-compat-libs installed"
else
  fail "vos-compat-libs NOT installed"
fi

# 4. ldd runtime check on all core binaries
echo "--- 4. Core Binary Shared Libraries (ldd) ---"
BINS=(
  /usr/bin/cdos-desktop
  /usr/lib/x86_64-linux-gnu/found-desktop/libcdos-desktop.so
  /usr/bin/found-control-center
  /usr/bin/nemo
  /usr/bin/calamares
  /usr/lib/cdos-settings-daemon/cdos-settings-daemon
)
for b in "${BINS[@]}"; do
  if [[ ! -e "$b" ]]; then
    fail "Missing binary: $b"
    continue
  fi
  missing="$(ldd "$b" 2>&1 | grep 'not found' || true)"
  if [[ -z "$missing" ]]; then
    ok "ldd OK: $b"
  else
    fail "ldd missing libs in $b:"
    echo "$missing"
  fi
done

# 5. Updated Icons & Logos
echo "--- 5. Custom Icons & Logos ---"
if grep -q 'id="os_logo"' /usr/share/icons/Found/places/scalable/start-here.svg 2>/dev/null; then
  ok "Start menu icon updated (OS SVG)"
else
  fail "Start menu icon NOT updated"
fi
for img in /usr/share/pixmaps/install-nfs.png /usr/share/found-control-center/pixmaps/found-logo.png; do
  if [[ -f "$img" ]]; then
    ok "Found asset: $img"
  else
    fail "Missing asset: $img"
  fi
done

# 6. Display / Monitor detection
echo "--- 6. Display / XRandR ---"
if command -v xrandr >/dev/null 2>&1 && [[ -n "${DISPLAY:-}" ]]; then
  connected="$(xrandr --query 2>/dev/null | grep ' connected' || true)"
  if [[ -n "$connected" ]]; then
    ok "Connected display: $connected"
  else
    fail "xrandr found no connected display"
  fi
else
  echo "       (Skipped xrandr: no DISPLAY or xrandr not installed)"
fi

# 7. Key apps present
echo "--- 7. Installed Applications ---"
for app in nemo found-control-center calamares cdos-stacer cdos-picturebrowser mpv file-roller xfce4-screenshooter; do
  if command -v "$app" >/dev/null 2>&1; then
    ok "App available: $app"
  else
    fail "App missing: $app"
  fi
done

echo
echo "=============================================="
echo "  RESULT: $PASS passed, $FAIL failed"
echo "=============================================="
read -rp "Press Enter to close..."
