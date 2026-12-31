<div align="center">

<img src="docs/mark.svg" width="80" alt="">

# Nothing Audio for Linux

**A native desktop app and CLI for Nothing Headphone (1) Pro.**

[Get started](#get-started) · [Watch the demo](docs/controls.mp4) · [Advanced EQ](#advanced-eq) · [CLI](docs/cli.md) · [Contribute](CONTRIBUTING.md)

</div>

![Nothing Audio for Linux showing the volume dial, noise control, EQ presets, spatial audio and playback bar](docs/desktop.png)

Change noise cancellation without reaching for your phone. Tune eight EQ bands by dragging points on a graph. Turn down the headphones without turning down your speakers.

The desktop and CLI share one `nothing-audio` executable, built with [Blood](https://github.com/anomalyco/blood). No account or always-on service. This is an unofficial companion, not affiliated with Nothing.

> [!IMPORTANT]
> **Hardware preview · Headphone (1) Pro (B192) only.** We verified settings reads on firmware `1.0.1.43`. Headphone writes, including EQ, have passed simulator tests only. The screenshots and [16-second demo](docs/controls.mp4) use simulated devices. [What’s verified →](docs/compatibility.md)

## Get started

Build from source on **Linux x86-64**. Tested on Fedora 44 with GNOME Wayland and X11. You need [Blood 0.0.22 and the Linux build dependencies](docs/build.md). There are no prebuilt app releases yet.

```sh
git clone https://github.com/zzwong/nothing-audio.git
cd nothing-audio
./build.sh
.build/nothing-audio --help
```

Pair and connect your headphones in Bluetooth settings. Try these read-only commands before changing anything:

```sh
.build/nothing-audio battery    # BlueZ only
.build/nothing-audio status     # Also reads settings from the headphones
.build/nothing-audio desktop    # Open the app
```

Run `./install.sh` to add **Nothing Audio for Linux** to your app launcher and `nothing-audio` to `~/.local/bin`. No `sudo` needed. [Install, update and uninstall →](docs/build.md)

## Listening

- **Volume** — Drag the dial up or down, use −/+ or press the arrow keys. Volume and mute target only the matching Bluetooth output. The bar beside the song is for seeking.
- **Noise control** — Choose Cancellation, Transparency or Off. Cancellation has Low, Mid, High and Adaptive settings.
- **Sound** — Pick Balanced, Bass, Treble or Voice. Set spatial audio to Off, Fixed or Head tracking.
- **Device** — Toggle wear detection, low latency and dual connection. Check battery, firmware and the active Bluetooth codec. The app does not switch codecs.
- **Now Playing** — Control the displayed MPRIS player. That may not be the app playing through the headphones. Spotify cover art can load from `i.scdn.co`. [Privacy and routing →](docs/compatibility.md#privacy-and-audio-routing)

## Advanced EQ

![Advanced EQ with eight control points, a response curve and fine controls for frequency, gain and Q](docs/advanced-eq.png)

Open **Advanced EQ** beside Equalizer. Drag a point sideways to change frequency or vertically to change gain. Select a frequency below the graph to reach overlapping points. For precise adjustments, drag a number or use its −/+ buttons.

The line previews the combined response, **not a live audio effect**. Ctrl+Z undoes one edit. Esc discards the draft. **Apply to headphones** replaces the saved advanced curve. [Limits, readback and returning to presets →](docs/compatibility.md#advanced-eq)

## From the terminal

```sh
nothing-audio status --json
nothing-audio battery --json | jq '.battery'
```

For example, `nothing-audio anc adaptive` **changes** the noise setting and checks the reply. [Commands, JSON fields and exit codes →](docs/cli.md)

## Other models

Have a different pair? [See the device research](docs/device-research.md) and [report your model](CONTRIBUTING.md#report-a-device). A shared Bluetooth protocol does not guarantee that the same controls work on every device.

## More

[Build from source](docs/build.md) · [Troubleshooting](docs/compatibility.md#troubleshooting) · [Omarchy widget](omarchy/README.md) · [Architecture](docs/architecture.md) · [MIT license](LICENSE) · [Third-party notices](THIRD_PARTY.md)
