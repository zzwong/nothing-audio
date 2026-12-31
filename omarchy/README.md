# Omarchy battery widget

An optional Quickshell bar widget for **Nothing and CMF audio devices**. Only the aggregate battery provided by BlueZ is shown here. Use the desktop’s Refresh button to read the left, right and case levels. It calls the [local CLI](../docs/cli.md) for battery information every 30 seconds. It does not open the headset’s serial channel or implement its own protocol.

**Experimental.** The manifest has passed Omarchy’s [plugin validator](https://github.com/basecamp/omarchy/blob/HEAD/bin/omarchy-plugin-validate). The widget has not been tested in a live Omarchy shell. The desktop installer does not enable it.

1. [Install the desktop and CLI](../docs/build.md). Check `command -v nothing-audio` and make sure it is this project’s executable, not another program with the same name. The shell needs the same `PATH`.
2. From the checkout, verify `nothing-audio battery --json`, then `omarchy plugin validate ./omarchy`.
3. Review [BarWidget.qml](BarWidget.qml) and [manifest.json](manifest.json) before loading them. The plugin root is this directory, not the repository root. The widget ID is `io.github.zzwong.nothing-audio`.

Left-click opens the desktop. Right-click refreshes battery state. `HP` means no percentage is available. `HP ?` means the command could not be used or its response was not valid JSON.
