# shellcheck shell=sh
# SeverianOS live medium: start the desktop on tty1
if [ "$USER" = "live" ] && [ "$(tty)" = "/dev/tty1" ] && [ -z "$WAYLAND_DISPLAY" ]; then
    # Not exec: if the desktop fails, this shell must stay, or agetty
    # logs in again and the whole thing loops for ever.
    severian-session || true
fi
