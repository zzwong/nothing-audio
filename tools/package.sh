#!/bin/bash
# Bundle the tested executable and notices from the matching Blood distribution.
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ $# != 3 || ! $1 =~ ^v[0-9]+\.[0-9]+\.[0-9]+$ ]]; then
    echo 'Usage: tools/package.sh vX.Y.Z EXECUTABLE BLOOD_DISTRIBUTION' >&2
    exit 2
fi
name=nothing-audio-$1-linux-x86_64
mkdir -p .build/releases
stage=$(mktemp -d .build/releases/stage-XXXXXXXX)
trap 'rm -rf -- "$stage"' EXIT
root=$stage/$name
install -Dm755 "$2" "$root/bin/nothing-audio"
"$root/bin/nothing-audio" --help >/dev/null
"$root/bin/nothing-audio" skills export nothing-audio --dir "$root/skills" >/dev/null
install -Dm644 docs/mark.svg "$root/docs/mark.svg"
install -m755 install.sh "$root/"
install -m644 LICENSE THIRD_PARTY.md "$3/THIRD-PARTY-NOTICES.md" "$3/UNICODE-LICENSE.txt" "$root/"
tar --sort=name --mtime=@0 --owner=0 --group=0 --numeric-owner -C "$stage" -czf ".build/releases/$name.tar.gz" "$name"
(cd .build/releases && sha256sum "$name.tar.gz" | tee "$name.tar.gz.sha256")
