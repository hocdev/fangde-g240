#!/bin/sh
set -e
unset QT_QPA_PLATFORMTHEME
export QT_XCB_GL_INTEGRATION=none
cd /usr/share/vos-appstore
if [ "${1:-}" = "--all-apps" ]; then
    shift
fi
exec ./vos-all-apps "$@"
