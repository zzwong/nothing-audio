#!/usr/bin/env bash
# Nothing Audio for Linux — https://github.com/zzwong/nothing-audio
# Keep the release and its checksum together so a changed archive fails closed.
install_nothing_audio() (
    set -euo pipefail
    version=v0.2.0
    sha256=a4f6e60bfdd0e7e40f913d9e6807f3930280ddcc5c2fbade4ffa3881df81eaa9
    if [[ $# != 0 ]]; then
        echo 'Usage: bash install.sh' >&2
        exit 2
    fi
    if [[ $(uname -sm) != 'Linux x86_64' ]]; then
        echo 'This release requires Linux x86-64. See https://github.com/zzwong/nothing-audio' >&2
        exit 1
    fi
    if (( EUID == 0 )); then
        echo 'Run as your desktop user, without sudo.' >&2
        exit 1
    fi
    name=nothing-audio-$version-linux-x86_64
    url=https://github.com/zzwong/nothing-audio/releases/download/$version/$name.tar.gz
    tmp=$(mktemp -d "${TMPDIR:-/tmp}/nothing-audio.XXXXXXXX")
    trap 'rm -rf -- "$tmp"' EXIT
    echo "Downloading Nothing Audio $version for Linux x86-64..."
    curl -qfsSL --proto '=https' --proto-redir '=https' --max-time 120 --retry 2 "$url" -o "$tmp/$name.tar.gz"
    (cd "$tmp" && printf '%s  %s\n' "$sha256" "$name.tar.gz" | sha256sum -c -)
    tar -xzf "$tmp/$name.tar.gz" -C "$tmp" --no-same-owner
    bash "$tmp/$name/install.sh"
    echo 'Open Nothing Audio for Linux from the app launcher or run ~/.local/bin/nothing-audio desktop.'
    echo 'To uninstall: ~/.local/lib/nothing-audio/install.sh --remove'
)
install_nothing_audio "$@"
