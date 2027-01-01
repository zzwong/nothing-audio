#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
./bootstrap.sh
blood check
blood lint src/*.blood src/*/*.blood libs/*/*.blood
blood test --release
./build.sh
./tests/skills.sh
cc -Wall -Wextra -Werror -fsyntax-only libs/linux-host/native/*.c
check() {
    local scenario=$1 writes=$2 expected=$3 filter=$4 result rc=0
    shift 4
    result=$(FIXTURE="$scenario" WRITES="$writes" dbus-run-session -- /usr/bin/python3 tests/bluez.py .build/nothing-audio "$@" --json) || rc=$?
    if [[ $rc != "$expected" || -z $result ]] || ! jq -e "$filter" <<<"$result" >/dev/null; then
        echo "Unexpected $scenario $*: $result (exit $rc)" >&2; exit 1
    fi
    echo "ok ${scenario:-connected} $1"
}
check '' 0 0 '.battery == 74 and .model == ""' battery
check '' 0 0 '.model == "B192" and .wear == "on" and .anc == "high"' status
check '' 0 0 '.dry_run and .result == "profile_supported"' anc adaptive --dry-run --model B192
check '' 0 0 '.wear == "on"' wear on
check '' 1 0 '.wear == "off"' wear off
for mode in low mid adaptive off transparency; do
    check '' 1 0 ".anc == \"$mode\"" anc "$mode"
done
for mode in bass voice treble; do
    check '' 1 0 ".eq == \"$mode\"" eq "$mode"
done
check '' 1 0 '.spatial == "fixed"' spatial fixed
check '' 1 0 '.spatial == "tracking"' spatial tracking
check '' 1 0 '.dual == "on"' dual on
check '' 1 0 '.latency == "on"' latency on
check advanced 0 1 '.eq == "advanced"' eq bass
check advanced 1 0 '.eq == "balanced"' bypass-curve
curve=$(jq -cn '{before:[], after:([40,100,250,500,1000,2500,6300,14000] | map({hz:.,half_db:2,q10:10}))}')
check '' 1 0 '.eq == "advanced" and (.bands|length)==8' apply-curve "$curve"
check ignore 1 1 '.error | contains("not confirmed")' apply-curve "$curve"
check '' 0 1 '.error | contains("not confirmed")' apply-curve "$(jq -c '.before=.after' <<<"$curve")"
check '' 0 1 '.error | contains("not confirmed")' apply-curve "$(jq -c '.after[0].half_db=13' <<<"$curve")"
check unsupported 0 1 '.spatial == "unknown"' spatial fixed
check ignore 1 1 '.eq == "balanced" and (.error | contains("not confirmed"))' eq treble
check other 0 1 '.error | contains("Unrecognized")' wear off
check two 0 1 '.error | contains("one")' anc off
check offline 0 1 '.connected == false' status
check timeout 0 1 '.error | contains("No model")' wear off
check ignore 1 1 '.anc == "high" and (.error | contains("not confirmed"))' anc low
FIXTURE=timeout WRITES=0 dbus-run-session -- /usr/bin/python3 tests/bluez.py /usr/bin/python3 tests/contention.py
/usr/bin/python3 tests/models.py
if [[ ${1:-} == --ui ]]; then
    xvfb-run -a -s '-screen 0 940x734x24' env -u WAYLAND_DISPLAY \
        VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.x86_64.json WRITES=7 TEST_MPRIS=1 \
        /usr/bin/dbus-run-session -- bash tests/audio.sh
fi
