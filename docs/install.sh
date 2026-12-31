#!/usr/bin/env bash
# Nothing Audio for Linux — https://github.com/zzwong/nothing-audio
# Keep the release and its checksum together so a changed archive fails closed.
install_nothing_audio() (
    set -euo pipefail
    version=v0.1.0
    sha256=2644441cf526d41e269ad5b68bc6e333764d688e5cf20085f2a2faa80da175d3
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
