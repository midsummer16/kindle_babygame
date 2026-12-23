#!/bin/sh
DIR="/mnt/us/extensions/babygame"
TMP_BIN="/var/tmp/babygame_pw4"

# Prevent double launch
if pidof babygame_pw4 >/dev/null 2>&1; then
    exit 0
fi

# Always restore system UI, screensaver policy, and clean up temp binary on exit
cleanup() {
    rm -f "$TMP_BIN"
    killall -CONT awesome 2>/dev/null || true
    lipc-set-prop com.lab126.pillow disableEnablePillow enable 2>/dev/null || true
    lipc-set-prop com.lab126.powerd preventScreenSaver 0 2>/dev/null || true
    eips -c 2>/dev/null || true
    lipc-set-prop com.lab126.appmgrd start app://com.lab126.booklet.home 2>/dev/null || true
}
trap cleanup EXIT INT TERM

# 1. Prevent sleep, turn off frontlight for eye comfort, pause Kindle UI/status bar
lipc-set-prop com.lab126.powerd preventScreenSaver 1 2>/dev/null || true
lipc-set-prop com.lab126.powerd flIntensity 0 2>/dev/null || true
lipc-set-prop com.lab126.pillow disableEnablePillow disable 2>/dev/null || true
killall -STOP awesome 2>/dev/null || true
usleep 300000 2>/dev/null || sleep 1

# 2. Copy binary from vfat/fuse (/mnt/us may be noexec) into /var/tmp and run
cp -f "$DIR/babygame_pw4" "$TMP_BIN" || exit 1
chmod 755 "$TMP_BIN" || exit 1
"$TMP_BIN" 2>"$DIR/babygame.log"
