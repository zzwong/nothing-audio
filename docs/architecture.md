# How a setting reaches the headphones

[README](../README.md) · [CLI](cli.md) · [Contributing](../CONTRIBUTING.md)

A button in the desktop and a command in your terminal take the same path. For example, **Adaptive** and `nothing-audio anc adaptive` both end up in `transaction` in [transaction.blood](../src/device/transaction.blood). The only difference is who reads the result.

```text
Blood desktop ── short-lived child ──┐
                                    ├─ nothing-audio ── BlueZ ── Nothing or CMF audio device
Terminal or Omarchy bar ─────────────┘

Desktop only ─┬─ MPRIS               song metadata, transport, seeking
              ├─ pactl               Bluetooth sink, volume, mute, codec
              └─ Spotify image CDN   optional artwork, not audio
```

## Workspace

- [headset](../libs/headset/package.blood) has no host capabilities. It defines product profiles, optional readings, settings, frame and EQ codecs, and the [setting commands](../libs/headset/commands.blood) a device can accept.
- [presentation](../libs/presentation/package.blood) defines the controls, theme, illustrations, dial and EQ gestures shared by the desktop and browser preview. It depends only on `headset`. Native Blood UI draws on a canvas; Blood Web renders HTML and SVG and sends edits only to the simulator.
- [linux-host](../libs/linux-host/host.blood) declares the radio, worker, window and media services. Its package owns the C sources.
- [The application](../src/package.blood) runs transactions, draws the desktop and formats CLI output. The desktop and its worker exchange typed state. Only the [public report](../src/format.blood) converts missing readings to strings such as `unknown` or battery values of `-1`.

## One control transaction

1. [main.blood](../src/main.blood) parses a fixed set of actions. The desktop uses [native/worker.c](../libs/linux-host/native/worker.c) to start the same executable directly and collect one bounded JSON reply. Bluetooth I/O does not block the window loop.
2. [native/bluez.c](../libs/linux-host/native/bluez.c) asks the system bus for paired, connected devices. Discovery requires the Nothing service UUID `aeac4a03-dff5-498f-843a-34487cf133eb`. Zero or multiple matches stop the request. A battery query ends here.
3. A control request claims `io.github.zzwong.NothingAudio.Control` on the session bus. A competing client fails busy rather than taking over. The owner registers a BlueZ `Profile1` client and calls `ConnectProfile` asynchronously. It checks the BlueZ sender and device path before accepting the RFCOMM file descriptor from `NewConnection`.
4. [protocol.blood](../libs/headset/protocol.blood) frames requests and checks the reply’s command, sequence number, length and CRC-16/MODBUS. The receiver handles split frames and ignores unsolicited events. The original Ear (1) uses a distinct unchecksummed frame type selected by its Bluetooth name and restricted to B181. CRC-bearing replies still require a valid checksum. `transaction.blood` looks up the product ID in [models.blood](../libs/headset/models.blood) before reading preferences or attempting a write. The window binds edits to the previously discovered BlueZ object and reloads settings if the device changes.
5. A settings change starts with fresh reads. [audio.blood](../src/device/audio.blood) reads supported values; [curve.blood](../libs/headset/curve.blood) separately validates and encodes the EQ slot. Ordinary writes check the acknowledgment and read the settings again. Failure to confirm is an error, not a reason to replay a write.
6. The CLI closes the control socket and its private bus connections. BlueZ releases the profile. The app does not disconnect the entire device or negotiate a different audio profile.

## Window and media

[desktop.blood](../src/desktop.blood) owns window state and timers. The [dispatcher](../src/dispatch.blood) runs one job at a time. A click during a battery check keeps its place in line and its original device target. Apply captures the submitted curve and locks edits until completion. A failed transaction or device swap clears queued writes. [controls.blood](../src/desktop/controls.blood) lays out the console. [device_panel.blood](../src/desktop/device_panel.blood) owns the dial; [player.blood](../src/desktop/player.blood) owns the playback bar. The two controls deliberately target different resources.

- [routes.blood](../src/desktop/routes.blood) presents separate playback and system output lists. Each choice has a token bound to a unique MPRIS owner or sink index and name. Reordering rows cannot redirect a pending selection.
- [native/media.c](../libs/linux-host/native/media.c) reads MPRIS on a worker thread. A command targets the displayed player’s unique bus owner. Seeking also supplies the track ID. A changing playback position does not, by itself, invalidate a gesture.
- [native/output.c](../libs/linux-host/native/output.c) matches the BlueZ object path to a Bluetooth sink and checks the output again before changing volume or mute. The dial never falls back to the default sink. Only a user choice in **Output** changes the default, after another check of the sink index and name.
- [native/cover.c](../libs/linux-host/native/cover.c) limits remote artwork to Spotify image URLs with a 40-character hexadecimal ID. It decodes a bounded JPEG into an in-memory thumbnail. The UI discards superseded revisions.
- [window.blood](../src/desktop/window.blood) provides a title bar when the compositor does not draw one. [native/wayland.patch](../libs/linux-host/native/wayland.patch) connects the staged Blood backend to [native/window.h](../libs/linux-host/native/window.h) so move and resize requests use the actual pointer serial.

## Equalizer

The desktop and demo share an [EQ editor](../libs/presentation/editor.blood). It keeps the selected band, draft and up to 64 undo points. The [graph](../libs/presentation/equalizer.blood) maps 20 Hz–20 kHz to a logarithmic x-axis and gain to half-decibel steps. Both interfaces preview pointer motion and record at most one undo point per drag. The demo plays the preview through the browser. The desktop sends nothing to the headphones until you choose Apply.

The saved profile uses integer Hz, half-decibel steps and tenths of Q internally. The wire representation uses little-endian floating-point values. Before writing, the app compares the saved bands with the original draft source. The combined response is a model, not measured output. See [what was verified](compatibility.md).

## Testing

Run `tests/check.sh` in the checkout to build the app and test the protocol with a simulated BlueZ device. `tests/check.sh --ui` also exercises the desktop on an isolated X server with virtual audio outputs. `tests/wayland.sh` checks window controls in a private Mutter session. None requires a physical headset.

## Protocol references

- [Model profiles and evidence](device-research.md) explain family differences, firmware restrictions and which features use a different command set.
- [Nothing Toolbox protocol notes](https://github.com/marc-alexis-com/nothing-toolbox/blob/HEAD/docs/PROTOCOL.md) document framing and commands observed on the **B170**. The simulator does not establish that all writes work on the Pro.
- [Nothing Ear PC’s Linux transport design](https://github.com/MR-1124/Nothing-Ear-PC/blob/HEAD/docs/linux/phases/phase-2/BLUETOOTH_BRIDGE.md) describes the BlueZ profile and UUID. This implementation uses sd-bus and Blood rather than its .NET bridge.
- [BlueZ Profile API](https://bluez.readthedocs.io/en/latest/profile-api/) and [MPRIS Player interface](https://specifications.freedesktop.org/mpris-spec/latest/Player_Interface.html) describe the two D-Bus interfaces.
- [Switchblade](https://github.com/anomalyco/switchblade) and [Blood’s UI package](https://github.com/anomalyco/blood/tree/v0.0.29/pkg/ui) are the desktop references. [Stage](https://github.com/zzwong/omarchy-stage) inspired the distinction between media players and audio outputs.
