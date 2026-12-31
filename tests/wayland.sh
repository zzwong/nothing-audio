#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
runtime=$(mktemp -d /tmp/nb-mutter-XXXXXXXX)
trap 'rm -rf "$runtime"' EXIT
env -u DISPLAY -u WAYLAND_DISPLAY HOME="$runtime" XDG_RUNTIME_DIR="$runtime" \
    GIO_USE_VFS=local TEST_MPRIS=preview WRITES=0 /usr/bin/dbus-run-session -- \
    /usr/bin/python3 tests/bluez.py /usr/bin/python3 tests/wayland.py "${1:-.build/nothing-audio}"
