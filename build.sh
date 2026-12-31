#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
root=$PWD/.build
mkdir -p "$root"
if ! test -f "$root/lib/libwgpu_native.so"; then
    curl -fLsS https://github.com/gfx-rs/wgpu-native/releases/download/v29.0.1.1/wgpu-linux-x86_64-release.zip -o "$root/gpu.zip"
    echo "95a4d90c071005a98d03eab348beaa6b07e16eb00d1dcdb9f8348f75eb97ec5a  $root/gpu.zip" | sha256sum -c -
    unzip -qo "$root/gpu.zip" 'include/*' 'lib/libwgpu_native.so' -d "$root"
fi
export CPATH="$root/include${CPATH:+:$CPATH}"
export LIBRARY_PATH="$root/lib${LIBRARY_PATH:+:$LIBRARY_PATH}"
export LD_LIBRARY_PATH="$root/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
# Blood 0.0.22 refuses inline assembler in external ui's Linux .deplibs.
# Stage the locked sources as local members, leaving the package cache intact.
# A fresh checkout has no provenance receipts. Blood cannot create them
# in frozen mode, so fetch first and reject any change to the lockfile.
cp package.lock "$root/package.lock.expected"
blood pkg fetch
cmp package.lock "$root/package.lock.expected"
blood pkg fetch --frozen >/dev/null
rm -rf -- "$root/app" "$root/pkg"
mkdir -p "$root/app"
cp -r native ./*.blood "$root/app/"
sed -i 's/, source: .Blood//g; s/, allow_callbacks: \[.*\]//; /toolchain:/d' "$root/app/package.blood"
awk '/name: / {gsub(/"/, "", $2); name=$2} /hash:/ {gsub(/"|blake3:/,"",$2); print name, $2}' package.lock | while read -r name hash; do
    dir="$root/pkg/${name//.//}"
    mkdir -p "$(dirname "$dir")"
    cp -r ".blood/pkgs/$hash" "$dir"
done
cp native/window.h "$root/pkg/ui/linux/"
chmod u+w "$root/pkg/ui/linux/wayland_linux.c"
patch -s --fuzz=0 -d "$root/pkg/ui/linux" -p1 < native/wayland.patch
cd "$root"
# Native test runners sanitize LD_LIBRARY_PATH. Pure tests need no GPU.
if [[ ${1:-} != test ]]; then cp -r include/webgpu pkg/ui/linux/; fi
cp lib/libwgpu_native.so pkg/ui/linux/
sed -i '/^        linux: Link {$/a\            lib_dirs: ["linux"]' pkg/ui/package.blood
# The upstream guide example declares its own main with an incompatible FFI grant.
rm pkg/ui/app/guide_tests.blood
printf 'Workspace { toolchain: "0.0.22", members: ["app", "pkg/verify", "pkg/abi", "pkg/ui", "pkg/ui/app", "pkg/ui/authority", "pkg/ui/doc", "pkg/ui/handoff", "pkg/ui/render_plan", "pkg/ui/tokens"] }\n' > workspace.blood
if (($#)); then exec blood "$@"; fi
blood build nothing.main --release -o "$root/nothing-audio"
patchelf --set-rpath "\$ORIGIN/lib" "$root/nothing-audio"
