#!/bin/bash
# Invoked under a private session bus. Force an isolated Pulse socket before
# starting the app or running any audio command, even if PipeWire fails.
set -euo pipefail
runtime=$(mktemp -d /tmp/nb-pipewire-XXXXXXXX)
export HOME=$runtime XDG_RUNTIME_DIR=$runtime PIPEWIRE_RUNTIME_DIR=$runtime PULSE_SERVER=unix:$runtime/pulse/native
export NOTHING_TEST_DISPLAY=$DISPLAY XDG_CONFIG_HOME=$runtime/config XDG_STATE_HOME=$runtime/state GIO_USE_VFS=local
mkdir -p "$XDG_CONFIG_HOME/pipewire/pipewire.conf.d"
printf '%s\n' 'context.properties = { module.raop = false }' >"$XDG_CONFIG_HOME/pipewire/pipewire.conf.d/10-isolate.conf"
pipewire >"$runtime/pw.log" 2>&1 & pw=$!
pipewire-pulse >"$runtime/pulse.log" 2>&1 & pulse=$!
# Policy only: no hardware monitors, just default routing for the virtual outputs.
wireplumber -p policy >"$runtime/wp.log" 2>&1 & wp=$!
trap 'kill "$wp" "$pw" "$pulse" 2>/dev/null || true; wait || true; rm -rf "$runtime"' EXIT
for _ in {1..50}; do [[ -S $runtime/pulse/native ]] && break; sleep .05; done
sink=bluez_output.01_02_03_04_05_06.1
/usr/bin/pactl load-module module-null-sink "sink_name=$sink" 'sink_properties=api.bluez5.path=/org/bluez/hci0/dev_01_02_03_04_05_06 api.bluez5.codec=sbc_xq device.description=Headphones' >/dev/null
/usr/bin/pactl load-module module-null-sink sink_name=other sink_properties=device.description=Speakers >/dev/null
for _ in {1..50}; do
    if /usr/bin/pactl set-default-sink "$sink" 2>/dev/null && [[ $(/usr/bin/pactl get-default-sink) == "$sink" ]]; then break; fi
    sleep .1
done
[[ $(/usr/bin/pactl get-default-sink) == "$sink" ]]
# Policy initializes the virtual sinks at 100%. Set fixture levels only after it owns them.
/usr/bin/pactl set-sink-volume "$sink" 64%
/usr/bin/pactl set-sink-volume other 22%
/usr/bin/python3 tests/bluez.py /usr/bin/python3 tests/ui.py
[[ $(/usr/bin/pactl get-default-sink) == other ]]
/usr/bin/pactl get-sink-volume other | grep -q '22%'
/usr/bin/pactl get-sink-mute other | grep -q no
/usr/bin/pactl get-sink-volume "$sink" | grep -q '50%'
/usr/bin/pactl get-sink-mute "$sink" | grep -q yes
/usr/bin/pactl set-sink-mute "$sink" 0
for model in B155 B174 B175 B185 B189 B164 B157 B198; do
    PRODUCT=$model TEST_MPRIS=preview WRITES=0 /usr/bin/python3 tests/bluez.py /usr/bin/python3 tests/ui.py --preview
done
