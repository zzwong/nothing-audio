#!/bin/bash
# Prepare only the locked Linux UI dependencies. App and library sources are
# ordinary workspace members and never copied into the generated workspace.
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p .build
exec 9>.build/bootstrap.lock
flock 9
host=libs/linux-host/native
stamp=$(sha256sum bootstrap.sh tools/deps/package.{blood,lock} "$host"/{window.h,wayland.patch} | sha256sum)
if [[ -f pkg/.nothing-audio && $(<pkg/.nothing-audio) == "$stamp" && -f pkg/ui/linux/libwgpu_native.a ]]; then
    exit 0
fi
if [[ -e pkg && ! -f pkg/.nothing-audio ]]; then
    echo 'Refusing to replace an unmanaged pkg/ directory.' >&2
    exit 1
fi
stage=$(mktemp -d .build/bootstrap-XXXXXXXX)
trap 'rm -rf -- "$stage"' EXIT
# Resolve in a scratch directory: the first fetch creates the receipts
# required by frozen mode and must not rewrite the checked-in lockfile.
mkdir "$stage/deps"
cp tools/deps/package.{blood,lock} "$stage/deps/"
(cd "$stage/deps" && blood pkg fetch)
cmp tools/deps/package.lock "$stage/deps/package.lock"
(cd "$stage/deps" && blood pkg fetch --frozen >/dev/null)
archive=.build/gpu.zip
sha=95a4d90c071005a98d03eab348beaa6b07e16eb00d1dcdb9f8348f75eb97ec5a
if [[ ! -f $archive ]]; then
    curl -fLsS https://github.com/gfx-rs/wgpu-native/releases/download/v29.0.1.1/wgpu-linux-x86_64-release.zip -o "$stage/gpu.zip"
    echo "$sha  $stage/gpu.zip" | sha256sum -c -
    mv "$stage/gpu.zip" "$archive"
fi
echo "$sha  $archive" | sha256sum -c -

# Blood 0.0.22 forbids external packages' inline assembler, but the Linux
# backend uses .deplibs. Build production sources as pinned local members;
# upstream's test batches and standalone example mains are not our tests.
awk '/hash: / {gsub(/"|blake3:/,"",$2); hash=$2} /path: / {gsub(/"/,"",$2); print hash,$2}' tools/deps/package.lock |
while read -r hash path; do
    [[ $hash =~ ^[a-f0-9]{64}$ && $path =~ ^pkg/[a-z_/]+$ ]]
    dir="$stage/$path"
    mkdir -p "$dir"
    tar --exclude='*_tests.blood' -C "$stage/deps/.blood/pkgs/$hash" -cf - . | tar -xf - -C "$dir"
    sed -i '/^    batches: \[/,/^    \]/d' "$dir/package.blood"
done
linux="$stage/pkg/ui/linux"
cp "$host/window.h" "$linux/"
chmod u+w "$linux/wayland_linux.c"
patch -s --fuzz=0 -d "$linux" -p1 < "$host/wayland.patch"
# A static renderer also works in Blood's sanitized native test subprocesses.
unzip -qo "$archive" 'include/webgpu/*' 'lib/libwgpu_native.a' -d "$stage"
mv "$stage/include/webgpu" "$stage/lib/libwgpu_native.a" "$linux/"
sed -i '/^        linux: Link {$/a\            lib_dirs: ["linux"]' "$stage/pkg/ui/package.blood"
printf '%s\n' "$stamp" > "$stage/pkg/.nothing-audio"
if [[ -d pkg ]]; then mv pkg "$stage/previous"; fi
mv "$stage/pkg" pkg
