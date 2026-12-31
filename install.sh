#!/bin/bash
# Keep the CLI and renderer together so the executable's relative rpath works.
set -euo pipefail
cd "$(dirname "$0")"
prefix=$HOME/.local
dir=$prefix/lib/nothing-audio
bin=$prefix/bin/nothing-audio
apps=${XDG_DATA_HOME:-$prefix/share}/applications
entry=$apps/nothing-audio-for-linux.desktop
if [[ $# -gt 1 || ( $# == 1 && $1 != --remove ) ]]; then
    echo 'Usage: ./install.sh [--remove]' >&2; exit 2
fi
if [[ -e $bin || -L $bin ]]; then
    [[ $(readlink "$bin") == "$dir/nothing-audio" ]] || { echo "Refusing to replace $bin" >&2; exit 1; }
fi
if [[ -e $entry ]] && ! grep -Fxq 'X-Nothing-Audio=true' "$entry"; then
    echo "Refusing to replace $entry" >&2; exit 1
fi
if [[ -e $dir && ! -f $dir/.installed-by-nothing-audio ]]; then
    echo "Refusing to replace $dir" >&2; exit 1
fi
if [[ ${1:-} == --remove ]]; then
    rm -f "$bin" "$entry" "$dir/nothing-audio" "$dir/lib/libwgpu_native.so" \
        "$dir/mark.svg" "$dir/LICENSE" "$dir/THIRD_PARTY.md" "$dir/.installed-by-nothing-audio"
    rmdir --ignore-fail-on-non-empty "$dir/lib" "$dir" 2>/dev/null || true
    exit 0
fi
[[ -x .build/nothing-audio ]] || { echo 'Run ./build.sh first.' >&2; exit 1; }
install -d "$prefix/bin" "$dir/lib" "$apps"
touch "$dir/.installed-by-nothing-audio"
install -m 644 LICENSE THIRD_PARTY.md docs/mark.svg "$dir/"
install -m 644 .build/lib/libwgpu_native.so "$dir/lib/libwgpu_native.so.new"
install -m 755 .build/nothing-audio "$dir/nothing-audio.new"
mv -f "$dir/lib/libwgpu_native.so.new" "$dir/lib/libwgpu_native.so"
mv -f "$dir/nothing-audio.new" "$dir/nothing-audio"
ln -sfn "$dir/nothing-audio" "$bin"
printf '%s\n' '[Desktop Entry]' 'Type=Application' 'Name=Nothing Audio for Linux' \
    'Comment=Manage Nothing and CMF headphones, earbuds and neckbands' \
    "Exec=\"$bin\" desktop" "Icon=$dir/mark.svg" 'Terminal=false' \
    'Categories=AudioVideo;Audio;' 'Keywords=Nothing X;CMF;ANC;Bluetooth;Headphones;Earbuds;Equalizer;' \
    'X-Nothing-Audio=true' > "$entry.new"
mv -f "$entry.new" "$entry"
echo "Installed $bin and $entry"
