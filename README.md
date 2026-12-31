<div align="center">

<img src="docs/mark.svg" width="80" alt="">

# Nothing Audio for Linux

**A native Linux app and CLI for Nothing and CMF headphones, earbuds and neckbands.**

[Get started](#get-started) · [Device list](docs/device-research.md) · [Watch the demo](docs/controls.mp4) · [Advanced EQ](#advanced-eq) · [CLI](docs/cli.md) · [Contribute](CONTRIBUTING.md)

</div>

![Nothing Audio for Linux showing the volume dial, noise control, EQ presets, spatial audio and playback bar](docs/desktop.png)

Change noise cancellation without reaching for your phone. Check left, right and case batteries. Turn down your headphones without turning down your speakers. Controls and illustrations adapt to the connected product.

The desktop and CLI share one `nothing-audio` executable, built with [Blood](https://github.com/anomalyco/blood). No account or always-on service. This is an unofficial companion, not affiliated with Nothing.

> [!IMPORTANT]
> **Experimental support for [21 models across 27 product IDs](docs/device-research.md).** All profiles have simulator tests. Only Headphone (1) Pro (B192, firmware `1.0.1.43`) has hardware-tested settings reads. Device writes have been tested only in simulation. The screenshots and [16-second demo](docs/controls.mp4) use simulated devices. [What’s verified →](docs/compatibility.md)

![Nothing Ear (2), Ear (open), CMF Buds 2a and CMF Neckband Pro in the simulated desktop](docs/device-gallery.png)

## Get started

Build from source on **Linux x86-64**. Tested on Fedora 44 with GNOME Wayland and X11. You need [Blood 0.0.22 and the Linux build dependencies](docs/build.md). There are no prebuilt app releases yet.

```sh
git clone https://github.com/zzwong/nothing-audio.git
cd nothing-audio
./build.sh
.build/nothing-audio --help
```

Pair and connect one Nothing or CMF audio device in Bluetooth settings. Try these read-only commands before changing anything:

```sh
.build/nothing-audio battery    # BlueZ only
.build/nothing-audio status     # Also reads settings from the headphones
.build/nothing-audio desktop    # Open the app
```

Run `./install.sh` to add **Nothing Audio for Linux** to your app launcher and `nothing-audio` to `~/.local/bin`. No `sudo` needed. [Install, update and uninstall →](docs/build.md)

## Listening

- **Volume** — Drag the dial up or down, use −/+ or press the arrow keys. Volume and mute target only the matching Bluetooth output. The bar beside the song is for seeking.
- **Noise control** — Choose cancellation strength, Transparency or Off where available. Open-ear profiles without ANC omit the section.
- **Sound** — Choose the EQ and spatial modes your product offers. For example, Nothing Ear has Balanced, Bass, Treble and Voice, while CMF Headphone Pro has five listening presets.
- **Device** — Toggle wear detection, low latency and dual connection. Check battery, firmware and the active Bluetooth codec. The app does not switch codecs.
- **Source** — Choose a playing or paused app, or let **Automatic** follow playback. When the song title has an arrow, click the title or artwork to bring the player forward.
- **Output** — Choose the system default audio device. Apps with their own routing may stay on another output. This does not change which player the playback buttons control. [Privacy and routing →](docs/compatibility.md#privacy-and-audio-routing)

## Advanced EQ

![Advanced EQ with eight control points, a response curve and fine controls for frequency, gain and Q](docs/advanced-eq.png)

On **Headphone (1) and Headphone (1) Pro**, open **Advanced EQ** beside Equalizer. Drag a point sideways to change frequency or vertically to change gain. Select a frequency below the graph to reach overlapping points. For precise adjustments, drag a number or use its −/+ buttons.

The line previews the combined response, **not a live audio effect**. Ctrl+Z undoes one edit. Esc discards the draft. **Apply to headphones** replaces the saved advanced curve. [Limits, readback and returning to presets →](docs/compatibility.md#advanced-eq)

## From the terminal

```sh
nothing-audio status --json
nothing-audio battery --json | jq '.battery'
```

For example, `nothing-audio anc adaptive` **changes** the noise setting and checks the reply. [Commands, JSON fields and exit codes →](docs/cli.md)

## Other models

Have a different pair? [Check the model and firmware notes](docs/device-research.md) and [report your model](CONTRIBUTING.md#report-a-device). A shared Bluetooth protocol does not guarantee that the same controls work on every device.

## More

[Build from source](docs/build.md) · [Troubleshooting](docs/compatibility.md#troubleshooting) · [Omarchy widget](omarchy/README.md) · [Architecture](docs/architecture.md) · [MIT license](LICENSE) · [Third-party notices](THIRD_PARTY.md)
