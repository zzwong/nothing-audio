#!/bin/bash
# GitHub Pages serves docs/ at /nothing-audio/. Keep web dependencies out of
# the desktop workspace and never replace hand-written guides or install.sh.
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p ../.build
exec 9>../.build/site.lock
flock 9
# Blood workspace members must be real directories inside the workspace.
for lib in headset presentation; do
    if [[ -e $lib && ! -f $lib/.staged ]]; then
        echo "Refusing to replace an unmanaged site/$lib directory." >&2
        exit 1
    fi
    rm -rf -- "$lib"
    cp -r "../libs/$lib" "$lib"
    touch "$lib/.staged"
done
blood pkg fetch
blood pkg fetch --frozen
blood check
blood lint generator/*.blood preview/*.blood
blood test --release
blood build preview.bw_call --target wasm32-unknown-unknown --emit cdylib --release --opt z --lto full -o preview.wasm
blood build site.main --release -o ../.build/site-generator
../.build/site-generator
mkdir -p ../docs/assets ../docs/images
install -m644 out/images/*.svg ../docs/images/
install -m644 out/assets/* ../docs/assets/
install -m644 out/*.html out/sitemap.xml out/licenses.txt ../docs/
for file in ../docs/assets/*; do
    name=${file##*/}
    if [[ $name =~ ^(site|demo|driver|shell|preview|sound|blood-[a-z]+)\.[a-f0-9]{12}\.(css|js|wasm|svg)$ && ! -f out/assets/$name ]]; then
        rm -- "$file"
    fi
done
