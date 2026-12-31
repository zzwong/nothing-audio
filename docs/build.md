# Build Nothing Audio for Linux

[README](../README.md) · [Compatibility](compatibility.md) · [Testing](../CONTRIBUTING.md)

The build targets **Linux x86-64**. The app uses Blood’s Linux window host, Vulkan and the system Bluetooth service. Build it as your normal user. The installer is optional.

## Prebuilt release

The [Linux x86-64 download](https://github.com/zzwong/nothing-audio/releases/latest) requires glibc 2.38 or newer, libsystemd, Wayland client, xkbcommon, XCB and XCB RandR, HarfBuzz, FreeType and Fontconfig. The desktop needs Vulkan and a Wayland or X11 session. Use BlueZ for Bluetooth, `pactl` for outputs and volume, and curl and ImageMagick 7 for Spotify thumbnails.

To inspect the installer before running it:

```sh
installer=$(mktemp)
curl -fsSL https://zzwong.github.io/nothing-audio/install.sh -o "$installer"
less "$installer"
bash "$installer"
rm -f "$installer"
```

Alternatively, download both the archive and its `.sha256` file from the same release. Run `sha256sum -c nothing-audio-v0.1.0-linux-x86_64.tar.gz.sha256` before extracting it. Run `./bin/nothing-audio --help` or `./install.sh` inside the extracted directory. Remove an installation with `~/.local/lib/nothing-audio/install.sh --remove`.

## 1. Install the dependencies

On Fedora 44, the development packages and desktop tools are:

```sh
sudo dnf install git gcc clang lld systemd-devel dbus-devel wayland-devel \
  libxcb-devel libxkbcommon-devel freetype-devel harfbuzz-devel fontconfig-devel \
  curl unzip patch tar util-linux coreutils bluez pulseaudio-utils ImageMagick
```

For the desktop you also need a working Vulkan driver, a Wayland or X11 session and a running audio server. Fedora’s standard PipeWire setup uses `pipewire-pulseaudio`. Do not replace a working audio setup just to build this app.

The desktop uses `/usr/bin/pactl` to read and change output levels. Cover art needs `/usr/bin/curl` and ImageMagick 7’s `/usr/bin/magick`. The optional **Bluetooth settings** shortcut appears when `/usr/bin/gnome-control-center` exists.

If you do not have a checkout yet:

```sh
git clone https://github.com/zzwong/nothing-audio.git
cd nothing-audio
```

## 2. Use Blood 0.0.28

If `blood --version` reports `0.0.28`, skip to step 3. If you already use Blood’s toolchain manager, `blood toolchain install 0.0.28` adds the version pinned by [workspace.blood](../workspace.blood).

Alternatively, from the repository root, unpack the [official Linux x86-64 toolchain](https://github.com/anomalyco/blood/releases/tag/v0.0.28) into the ignored build directory. These commands set `PATH` for the current shell only.

```sh
mkdir -p .build/compiler
curl -fLsS https://github.com/anomalyco/blood/releases/download/v0.0.28/blood-0.0.28-linux-x86_64.tar.gz -o .build/blood.tar.gz
echo '6722f48ec0407017595c0539682077132385607710f1657e3766884a6483365b  .build/blood.tar.gz' | sha256sum -c - && \
  tar -xzf .build/blood.tar.gz -C .build/compiler
export PATH="$PWD/.build/compiler:$PATH"
blood --version
```

Stop if the checksum fails. Keep the compiler next to its matching `std-store`.

## 3. Build and try it

```sh
./build.sh
.build/nothing-audio --help
.build/nothing-audio desktop
```

`./build.sh` runs [bootstrap.sh](../bootstrap.sh) and produces `.build/nothing-audio` with the renderer linked in. Bootstrap fetches the Blood packages pinned in [tools/deps/package.lock](../tools/deps/package.lock) and verifies the SHA-256 of [wgpu-native v29.0.1.1](https://github.com/gfx-rs/wgpu-native/releases/tag/v29.0.1.1).

Bootstrap prepares locked dependencies as local workspace members under `pkg/` for the static renderer and the Wayland patch. It leaves the compiler cache and application sources alone. After setup, you can work directly from the repository root:

```sh
./bootstrap.sh          # first checkout or after dependency or patch changes
blood check
blood test --release
blood build --release   # produces ./nothing from the nothing.main entry point
```

`--help` works without a headset. To try Bluetooth reads, pair and connect the headphones first, then run `.build/nothing-audio status`. See [troubleshooting](compatibility.md#troubleshooting) if the app opens but controls are unavailable.

## 4. Install or update

```sh
./install.sh
~/.local/bin/nothing-audio --help
```

| Path | Contents |
| --- | --- |
| `~/.local/lib/nothing-audio/` | Executable, icon and license notices |
| `~/.local/bin/nothing-audio` | Symlink to the executable |
| `${XDG_DATA_HOME:-$HOME/.local/share}/applications/nothing-audio-for-linux.desktop` | Launcher entry |

If your shell cannot find `nothing-audio`, add `~/.local/bin` to `PATH`. If a different program already owns that name, run `.build/nothing-audio` directly instead. The installer will not replace another program’s command.

To update, close the app, update the checkout and rerun `./build.sh && ./install.sh`. To uninstall, run `./install.sh --remove` from the checkout. Uninstalling does not unpair the headphones, undo settings saved on them or remove the compiler.
