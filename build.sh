#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
./bootstrap.sh
if (($#)); then exec blood "$@"; fi
exec blood build --release -o .build/nothing-audio
