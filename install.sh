#!/bin/bash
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
if [[ -L $dir || ( -e $dir && ! -f $dir/.installed-by-nothing-audio ) ]]; then
    echo "Refusing to replace $dir" >&2; exit 1
fi
if [[ ${1:-} == --remove ]]; then
    if [[ ! -L $dir/lib ]]; then rm -f "$dir/lib/libwgpu_native.so"; fi
    rm -f "$bin" "$entry" "$dir/nothing-audio" "$dir/install.sh" \
        "$dir/mark.svg" "$dir/LICENSE" "$dir/THIRD_PARTY.md" "$dir/.installed-by-nothing-audio" \
        "$dir/THIRD-PARTY-NOTICES.md" "$dir/UNICODE-LICENSE.txt"
    rmdir --ignore-fail-on-non-empty "$dir/lib" "$dir" 2>/dev/null || true
    exit 0
fi
exe=.build/nothing-audio
if [[ -x bin/nothing-audio ]]; then exe=bin/nothing-audio; fi
[[ -x $exe ]] || { echo 'Run ./build.sh first.' >&2; exit 1; }
"$exe" --help >/dev/null || { echo 'Cannot run this build. Check the Linux runtime dependencies.' >&2; exit 1; }
install -d "$prefix/bin" "$dir" "$apps"
touch "$dir/.installed-by-nothing-audio"
install -m 644 LICENSE THIRD_PARTY.md docs/mark.svg "$dir/"
if [[ $exe == bin/nothing-audio ]]; then
    install -m 644 THIRD-PARTY-NOTICES.md UNICODE-LICENSE.txt "$dir/"
fi
install -m 755 install.sh "$dir/install.sh"
install -m 755 "$exe" "$dir/nothing-audio.new"
mv -f "$dir/nothing-audio.new" "$dir/nothing-audio"
# Older releases installed a separate renderer.
if [[ -d $dir/lib && ! -L $dir/lib ]]; then
    rm -f "$dir/lib/libwgpu_native.so"
    rmdir --ignore-fail-on-non-empty "$dir/lib"
fi
ln -sfn "$dir/nothing-audio" "$bin"
printf '%s\n' '[Desktop Entry]' 'Type=Application' 'Name=Nothing Audio for Linux' \
    'Comment=Manage Nothing and CMF headphones, earbuds and neckbands' \
    "Exec=\"$bin\" desktop" "Icon=$dir/mark.svg" 'Terminal=false' \
    'Categories=AudioVideo;Audio;' 'Keywords=Nothing X;CMF;ANC;Bluetooth;Headphones;Earbuds;Equalizer;' \
    'X-Nothing-Audio=true' > "$entry.new"
mv -f "$entry.new" "$entry"
echo "Installed $bin and $entry"
