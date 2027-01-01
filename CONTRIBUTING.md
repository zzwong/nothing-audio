# Contributing

[Build from source](docs/build.md) · [Architecture](docs/architecture.md) · [Device research](docs/device-research.md)

The most useful contributions are reproducible device reports, protocol fixtures and improvements to how the desktop handles unavailable features. You do not need headphones to run the simulated tests.

## Report a device

Use the [device report form](https://github.com/zzwong/nothing-audio/issues/new?template=device.yml). Include the marketed model name, firmware version if known, Linux distribution, desktop session and whether the device works in the system Bluetooth settings. Say what you expected and what happened. For any listed model, the following commands only read state:

```sh
.build/nothing-audio battery --json
.build/nothing-audio status --json
```

Inspect the output before sharing it. Remove Bluetooth addresses, serial numbers, names of paired devices, personal paths and unrelated music or account data. Do not attach raw Bluetooth traffic. If the app refuses an unknown model, include the reported product ID. You do not need to disable the model check to request support.

If a setting changed unexpectedly, report the original value, the action and the observed result. Do not repeat a failed write just to collect evidence. Use a private channel for sensitive material rather than posting it in a public issue.

## Run the checks

Start with the [build dependencies](docs/build.md). The core checks also require `jq`, `dbus-run-session`, `busctl`, a C compiler and `/usr/bin/python3` with `dbus` and `gi`.

```sh
tests/check.sh
```

This runs Blood release tests, builds the app, checks and lints the Blood sources, checks the C host, and runs the CLI against a simulated BlueZ peer on a private D-Bus. The fixture passes a real file descriptor over D-Bus. It covers invalid models, ambiguous discovery, timeouts, concurrent clients, stale drafts and ignored writes.

For desktop changes, run:

```sh
tests/check.sh --ui
tests/wayland.sh
```

The UI run needs Xvfb, XTest, ImageMagick, FFmpeg with `libx264`, Mesa lavapipe, PipeWire, `pipewire-pulse` and WirePlumber with the `policy` profile. It uses two virtual outputs and simulated MPRIS players. Review `.build/routes.mp4`, `.build/before.png`, `.build/eq-edited.png`, `.build/after.png`, `.build/narrow-*.png` and `.build/controls.mp4`. The Wayland run needs Mutter with headless support and exercises drag, maximize and close in a private compositor.

## Preview the website

GitHub Pages serves `docs/` directly. Run `./site/build.sh` with Blood 0.0.29 and `wasm-ld` after changing the guides, site or headset logic. Commit the generated HTML and hashed assets with the source. To preview, serve `docs/` at `/nothing-audio/` on a local HTTP server, not a `file:` URL.

The [site generator](site/generator) uses Blood Web and `md` to turn the repository guides into HTML. The [browser preview and device filter](site/preview) compile to a single import-free WebAssembly module. The preview uses the desktop’s `headset` library, not the Linux host. The build stages that library inside the separate site workspace and uses the pinned Blood Web runtime. [sound.js](site/sound.js) connects the native media element to Web Audio because Blood Web’s sequencer has no media input. The [Blood mix](site/preview/sound.blood) supplies the filter parameters, spatial settings, bypass and gain. No npm packages or JavaScript build tools are required.

## Send a change

Open an [issue](https://github.com/zzwong/nothing-audio/issues) for a bug or device report, or send a pull request against `main`. Contributions use the [MIT license](LICENSE).

The [demo entry point](src/demo.blood) runs the same Blood views with local display state, without starting the radio or media workers. Build it with `blood build demo.main --release -o .build/demo`. For example, run `.build/demo B192 'Demo track' 'Demo artist' 200000000 50000000 movie </dev/null`. The last argument can also be `still` or `eq`. Supply a 96 × 96 RGBA thumbnail on stdin instead of `/dev/null` to show artwork. Record only the demo window, without audio.

Describe what changes for the user, list the checks you ran, and distinguish physical hardware results from simulated ones. Include a failing example or regression test when practical. For a new model, start with [read-only evidence](docs/device-research.md). Keep changes in the source files, not generated `pkg/`, `.build/` or `.blood/` directories.
