# Compatibility and troubleshooting

[README](../README.md) · [CLI](cli.md) · [Report a device](../CONTRIBUTING.md#report-a-device)

## Which headphones work?

See the [27 product IDs and their available controls](device-research.md) for Nothing Headphone, Nothing Ear, CMF Headphone, Buds, Clip and Neckband models. All profiles are experimental. Only one matching device may be connected at a time.

| Area | Evidence | Limit |
| --- | --- | --- |
| Headset reads | A physical B192 on firmware `1.0.1.43` returned battery, firmware, noise control, wear detection, EQ preset, advanced EQ mode, spatial mode, latency and dual connection. | One unit and firmware version. The advanced EQ slot was empty. |
| Profile coverage | All 27 IDs exercised through a simulated BlueZ peer. | No physical pairing or control tests on the other 26 IDs. |
| Headset writes | Simulated BlueZ device with acknowledgments, readback, refused changes and timeouts. | Not yet confirmed on a physical headset. No claims about audible results or persistence after power cycling. |
| Desktop | Fedora 44 x86-64; window and input exercised under X11 and GNOME’s Mutter Wayland compositor. | No other distribution or CPU architecture verified. |
| Playback | Read real Spotify metadata and artwork. Tested transport and seeking with virtual players. | MPRIS features vary by player. |
| Volume and mute | Read the real Bluetooth output and codec. Tested changes with two isolated PipeWire sinks. | Requires a unique matching Bluetooth sink and `pactl`. |
| [Omarchy](../omarchy/README.md) | Plugin manifest validated against the upstream schema. | Not tested in a live Omarchy shell. |

The app does not pair devices, update firmware, switch audio codecs, or replace every feature in Nothing X. A separate bass-boost query did not respond on the test unit. **Bass** is an EQ preset, not a bass-boost slider.

## Advanced EQ

The editor targets B170 and B192 only. **Only Apply to headphones sends the draft.** The preview graph models eight peaking filters at 44.1 kHz. The points show individual gains; the line shows the combined response. Overlapping filters can move the line away from a point. The desktop graph is not a measurement or live audio processing.

In the [browser demo](https://zzwong.github.io/nothing-audio/#try), the dial and mute affect the music alongside the player’s own volume. Advanced EQ edits are audible before you apply them. **Cancel** restores the previous sound. **Bypass** compares the original with the current EQ and spatial effects, keeping the volume and mute settings. Presets are illustrative, not measured device responses. Spatial modes use stereo widening and delayed crossfeed, not head tracking. ANC, transparency, routing and device switches are simulated. The demo never accesses a microphone or changes your headphones.

| Parameter | Range | How to adjust |
| --- | --- | --- |
| Frequency | 20 Hz–20 kHz | Drag a point sideways. Centers cannot cross neighboring bands. Use −/+ for 1 Hz steps. |
| Gain | −6 to +6 dB | Drag vertically. Each step is 0.5 dB. |
| Q | 0.1–10.0 | Drag the number or use −/+ for 0.1 steps. Higher Q narrows the affected range. |

The editor accepts an empty slot or a compatible eight-band curve. It will not convert an unrecognized curve or a custom preset. Take note of your original settings before experimenting. On Apply, the app rereads the saved bands and refuses a stale draft if those bands differ. It then requests the write and checks the returned bands and advanced mode.

**Return to presets** requests that the headset disable advanced mode. It does not restore a curve overwritten by an earlier Apply. Undo is for unsaved edits only. Drafts are not persisted across closing the window or disconnecting the headphones.

## Privacy and audio routing

- Headset control uses local BlueZ services. The desktop does not install a daemon or require a Nothing account.
- The desktop reads local MPRIS metadata, including track title, artist, duration, position and artwork URL. **Source** selects the app the playback buttons control. **Automatic** prefers playing sessions over paused ones, with Spotify winning a tie. Selecting an app does not start playback. Selection returns to Automatic when the player disappears or the desktop restarts.
- If the player advertises MPRIS `CanRaise`, click its title or artwork to request that it show its window. Some browsers and window managers do not support bringing a player forward.
- **Output** changes the system default using `pactl set-default-sink`. Your session manager decides whether existing streams follow. The desktop never moves individual streams or changes the default on startup.
- Cover art is the desktop’s network feature. For a matching `https://i.scdn.co/image/` URL, the desktop can request the JPEG from Spotify’s CDN. This discloses the image request and network address to the CDN. The app keeps the decoded image in memory. It does not follow redirects, read local artwork paths or download audio. The CLI does not start the artwork loader.
- The volume dial and mute button address the Bluetooth sink, not the displayed player or system default. The codec label reports what PipeWire negotiated. The app does not alter your codec preference.

## Omarchy

The optional [battery widget](https://github.com/zzwong/nothing-audio/tree/main/omarchy) needs Omarchy’s Quickshell bar and `nothing-audio` on the shell’s `PATH`. It’s experimental. The manifest passes validation, but we haven’t tested the widget in a live shell.

[Install the app](build.md#quick-install) first. If you don’t already have the source, run `git clone https://github.com/zzwong/nothing-audio.git` and `cd nothing-audio`. From the repository root, check the CLI and validate the plugin:

```sh
nothing-audio battery --json
omarchy plugin validate ./omarchy
```

Review [BarWidget.qml](../omarchy/BarWidget.qml) and [manifest.json](../omarchy/manifest.json) before enabling the widget. Plugins run inside your shell. These commands copy just the widget into a new directory and place it on the right side of the bar:

```sh
id=io.github.zzwong.nothing-audio
plugins="$HOME/.config/omarchy/plugins"
mkdir -p "$plugins" &&
  mkdir "$plugins/$id" &&
  cp omarchy/BarWidget.qml omarchy/manifest.json "$plugins/$id/" &&
  omarchy-shell shell rescanPlugins &&
  omarchy plugin enable "$id" --section right
```

Click the battery level to open the app or right-click to refresh. If the directory already exists, the commands stop without overwriting it. To remove the widget, run `omarchy plugin remove io.github.zzwong.nothing-audio`. Removing the desktop app does not remove the widget.

## Troubleshooting

### The window says the headphones are disconnected

Connect one of the [listed devices](device-research.md) in system Bluetooth settings. If shown, **Bluetooth settings** opens GNOME’s Bluetooth panel. Select **Check again**, or wait for the next connection check. The window checks BlueZ about every 15 seconds. If two matching units are connected, disconnect one.

### A bud or case is missing

A dash means the device did not report that component. A `+` after a percentage means charging. Open the case or wake the buds and use **Refresh**. The periodic BlueZ check updates the overall percentage, not the individual parts.

### Battery works but settings do not

`nothing-audio battery` and `nothing-audio status` use different paths. The first needs BlueZ only. The second requires a session bus and a separate control connection. Run it as the logged-in desktop user. Close other headphone companion apps, wait a moment and try `nothing-audio status` again. If the model is unrecognized, [report the device](../CONTRIBUTING.md#report-a-device) rather than trying a write.

### A change was not confirmed

Select **Refresh** or run `nothing-audio status`. Check the actual value before repeating a command. The app never automatically replays a pending write after reconnecting. Use Refresh after physical button changes as well: the desktop does not keep an open settings stream.

### The volume dial, elapsed time or artwork is missing

- Check `pactl list short sinks` for the Bluetooth output. The dial is hidden if no unique match is available. Avoid posting the raw list; sink names can contain Bluetooth addresses.
- A seekable timeline requires a player with a usable track ID, duration, position and `CanSeek`. The timeline can be read-only. A paused browser can appear if no player is playing.
- Artwork is optional. A record icon is expected for unsupported URLs or if curl, ImageMagick or the network is unavailable.

### The executable builds but the desktop will not open

Run `.build/nothing-audio --help` and then `.build/nothing-audio desktop` from a terminal inside your graphical session. Check that a working Vulkan driver and the [desktop development headers](build.md) were present when building.
