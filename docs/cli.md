# `nothing-audio` reference

[README](../README.md) · [Build](build.md) · [Troubleshooting](compatibility.md#troubleshooting)

Use `.build/nothing-audio` before installation. Run commands as your desktop user, not with `sudo`.

## Read without changing settings

| Command | Result |
| --- | --- |
| `nothing-audio` or `nothing-audio desktop` | Open the desktop window. |
| `nothing-audio --help` | Show the command summary without contacting Bluetooth. |
| `nothing-audio battery` | Read connection and battery state through BlueZ. Does not request a serial connection. |
| `nothing-audio status` | Open a short control session, verify the model and read the current settings. |

Use `battery` for periodic status bars; it reads only the aggregate percentage from BlueZ. Use `status` for a product ID, a model name and individual earbud and case levels. Reserve `status` for explicit refreshes: the headphones can refuse a second control connection while another client is active.

## Change settings

These commands can change settings stored on the headphones. Hardware readback of writes is **not yet verified**. Check `status` first and note the original value.

| Command | Accepted values | Desktop label |
| --- | --- | --- |
| `nothing-audio anc VALUE` | `low`, `mid`, `high`, `adaptive`, `transparency`, `off` | Noise control |
| `nothing-audio eq VALUE` | `balanced`, `bass`, `treble`, `voice` **or** `rock`, `electronic`, `pop`, `vocals`, `classical`, depending on the [model](device-research.md) | Equalizer |
| `nothing-audio spatial VALUE` | `off`, `fixed`, `tracking`, `concert`, `theatre` (model dependent) | Spatial audio |
| `nothing-audio wear VALUE` | `on`, `off` | Wear detection |
| `nothing-audio latency VALUE` | `on`, `off` | Low latency |
| `nothing-audio dual VALUE` | `on`, `off` | Dual connection |

The app reads the settings first, skips an already selected value, and checks the state again. If a write cannot be confirmed, run `nothing-audio status` instead of blindly retrying. A missing acknowledgment does not mean the change failed.

Use the [Advanced EQ editor](compatibility.md#advanced-eq) for saved curves. The `apply-curve` and `bypass-curve` arguments are internal desktop operations, not a stable scripting interface. Volume, mute, playback and seeking belong to the desktop, not the Bluetooth CLI.

## JSON

Append `--json` **last** to a read or settings command. The following example is from the simulated B192 in [the test suite](../tests/bluez.py):

```sh
nothing-audio status --json
```

```json
{
  "connected": true,
  "battery": 74,
  "model": "B192",
  "name": "Nothing Headphone (1) Pro",
  "left": -1,
  "right": -1,
  "case_battery": -1,
  "charging": 0,
  "wear": "on",
  "anc": "high",
  "eq": "balanced",
  "spatial": "off",
  "latency": "off",
  "dual": "off",
  "firmware": "1.0.1.43",
  "bands": [],
  "editable": true,
  "error": ""
}
```

- `connected` reports the Bluetooth connection. It can be `true` while controls are unavailable. Check the exit code and `error` as well.
- `battery` is a percentage or `-1` if unavailable. `battery --json` intentionally leaves `model` and `firmware` empty, feature values `unknown` and `editable` false.
- `name` comes from the product ID, not a personal Bluetooth nickname. `left`, `right` and `case_battery` are separate percentages, or `-1` when absent. In `charging`, bit masks 4, 8, 16 and 64 indicate left, right, case and single-device charging. A `+` after a percentage means charging.
- `wear` is the auto-pause preference, not a live sensor reading. `eq` may also be `custom` or `advanced`.
- `editable` says whether the saved EQ slot is recognized. An empty `bands` array alone does not establish support. Band fields are `hz`, `half_db` (half-decibel steps) and `q10` (tenths of Q).
- `error` is human-readable. Do not depend on its exact wording or on JSON field order.

Example for a bar that should disappear when disconnected or when battery data is missing:

```sh
if state=$(nothing-audio battery --json); then
    printf '%s\n' "$state" | jq -r 'select(.connected and .battery >= 0) | "\(.battery)%"'
fi
```

## Exit codes

| Code | Meaning |
| --- | --- |
| `0` | Command completed, including a battery query with no percentage available. |
| `1` | Device, transport or readback error. With `--json`, inspect `error` on stdout. |
| `2` | Invalid arguments or window creation failure. Usage errors go to stderr, not JSON. |
