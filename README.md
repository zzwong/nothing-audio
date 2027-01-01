# Nothing Audio for Linux

Control Nothing and CMF headphones, earbuds and neckbands from the Linux desktop or the terminal. Check battery levels, change noise cancellation and adjust the equalizer without opening a phone app.

[Try the app in your browser](https://zzwong.github.io/nothing-audio/#try) or [find your device](https://zzwong.github.io/nothing-audio/device-research.html).

![Nothing Audio showing headphone volume, noise cancellation, EQ presets and playback controls](docs/desktop.png)

This is an unofficial app written in [Blood](https://github.com/anomalyco/blood). The desktop and CLI use the same executable. Neither requires an account or a background service of its own.

## Get started

[Download the Linux x86-64 release](https://github.com/zzwong/nothing-audio/releases/latest) or run the [installer](https://zzwong.github.io/nothing-audio/install.sh):

```sh
curl -fsSL https://zzwong.github.io/nothing-audio/install.sh | bash
```

The installer checks the archive’s SHA-256, adds **Nothing Audio for Linux** to your launcher and installs `nothing-audio` in `~/.local/bin`. It runs without `sudo`. You’ll need glibc 2.38 or later and the [desktop runtime libraries](docs/build.md#prebuilt-release).

Pair and connect one device in Bluetooth settings, then open **Nothing Audio for Linux**. To update, close the app and run the installer again. To uninstall, run `~/.local/lib/nothing-audio/install.sh --remove`.

See the [build instructions](docs/build.md) to compile from source. On Omarchy, you can also [add a battery widget to the bar](docs/compatibility.md#omarchy).

## Device support

Support for [21 models](docs/device-research.md) is experimental. We’ve read settings on a Headphone (1) Pro running firmware `1.0.1.43`. All other models and all settings changes have been tested only in simulation. The screenshots and [video](https://zzwong.github.io/nothing-audio/#demo) use simulated devices.

[Check what’s been tested](docs/compatibility.md) or [report how your device works](CONTRIBUTING.md#report-a-device).

## Listening

Drag the volume dial up or down to adjust the connected headphones. The speaker button changes the system’s default output, but the dial still controls the headphones. The music note lets you choose which player the playback buttons control. [How audio routing works](docs/compatibility.md#privacy-and-audio-routing)

Available controls depend on your model. Alongside noise control and EQ, you may see spatial audio, wear detection, low latency and dual connection. On supported earbuds, the app shows separate battery levels for each bud and the case.

## Advanced EQ

![Eight EQ bands with a response curve and controls for frequency, gain and Q](docs/advanced-eq.png)

On Headphone (1) and Headphone (1) Pro, open **Advanced EQ** beside Equalizer. Drag a point sideways to change frequency or vertically to change gain. Select a frequency below the graph to reach overlapping points.

The curve previews the combined response. You won’t hear changes until you choose **Apply to headphones**, which replaces the saved advanced curve. Use Ctrl+Z to undo an edit or Esc to discard the draft. [EQ limits and returning to presets](docs/compatibility.md#advanced-eq)

## From the terminal

```sh
nothing-audio battery        # Read the battery level from BlueZ
nothing-audio status --json  # Read device settings as JSON
nothing-audio desktop        # Open the desktop app
```

The [CLI reference](docs/cli.md) covers settings changes, JSON fields and exit codes. Current source builds also include an optional [agent skill](docs/cli.md#agent-skill) for Pi, Claude Code and Codex. The v0.1.0 download predates these commands.

## Development

[Architecture](docs/architecture.md) · [Contributing](CONTRIBUTING.md) · [MIT license](LICENSE) · [Third-party notices](THIRD_PARTY.md)
