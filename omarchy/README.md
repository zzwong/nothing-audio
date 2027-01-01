# Omarchy battery widget

The optional Quickshell widget shows the battery level reported by BlueZ. Click it to open Nothing Audio or right-click to refresh. It runs `nothing-audio battery --json` every 30 seconds without opening a headset control connection.

## Install

[Follow the installation instructions](https://zzwong.github.io/nothing-audio/compatibility.html#omarchy). If you already have a checkout, [the same instructions are available locally](../docs/compatibility.md#omarchy).

The plugin lives in this directory. `omarchy plugin add` expects a manifest at the repository root, so it won’t work with the main repository URL. Review [BarWidget.qml](BarWidget.qml) and [manifest.json](manifest.json) before enabling it.

`HP` means no percentage is available. `HP ?` means the command failed or returned invalid JSON. Check that `nothing-audio` is on the shell’s `PATH`. For individual earbud and case levels, open the desktop app and select **Refresh**.

The widget is experimental. Its manifest passes Omarchy’s [validator](https://github.com/basecamp/omarchy/blob/HEAD/bin/omarchy-plugin-validate), but we haven’t tested it in a live Omarchy shell.
