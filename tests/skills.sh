#!/bin/bash
# No network, real agent homes, session bus or radio required.
set -euo pipefail
cd "$(dirname "$0")/.."
bin=${1:-.build/nothing-audio}
root=$(mktemp -d)
trap 'rm -rf -- "$root"' EXIT
export HOME="$root/user home" DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent
unset DISPLAY WAYLAND_DISPLAY DBUS_SESSION_BUS_ADDRESS
mkdir "$HOME"
run() { "$bin" skills "$@"; }
expect() {
    local expected=$1 rc=0
    shift
    "$bin" "$@" >"$root/out" 2>"$root/err" || rc=$?
    [[ $rc == "$expected" ]] || { echo "Unexpected exit $rc: $*" >&2; exit 1; }
}
run list --json | jq -e 'length == 1 and .[0].name == "nothing-audio" and .[0].version != ""' >/dev/null
run show nothing-audio >"$root/skill"
run show nothing-audio --json | jq -rj . | cmp - "$root/skill"
grep -Fxq 'name: nothing-audio' "$root/skill"
for agent in pi claude codex; do
    case $agent in
        pi) dir=$HOME/.pi/agent/skills/nothing-audio ;;
        claude) dir=$HOME/.claude/skills/nothing-audio ;;
        codex) dir=$HOME/.agents/skills/nothing-audio ;;
    esac
    dest=(nothing-audio --agent "$agent")
    run install "${dest[@]}" --dry-run --json | jq -e --arg path "$dir/SKILL.md" '.path == $path and .dry_run and .changed' >/dev/null
    [[ ! -e $dir ]]
    run install "${dest[@]}" --json | jq -e '.changed and (.dry_run|not)' >/dev/null
    cmp -n "$(wc -c <"$root/skill")" "$dir/SKILL.md" "$root/skill"
    run install "${dest[@]}" --json | jq -e '.changed|not' >/dev/null
    run update "${dest[@]}" --json | jq -e '.changed|not' >/dev/null
    run remove "${dest[@]}" --dry-run >/dev/null
    cp "$dir/SKILL.md" "$root/pristine"
    printf 'personal note\n' >>"$dir/SKILL.md"
    for op in install update remove; do expect 1 skills "$op" "${dest[@]}"; done
    grep -Fxq 'personal note' "$dir/SKILL.md"
    cp "$root/pristine" "$dir/SKILL.md"
    touch "$dir/extra"
    expect 1 skills remove "${dest[@]}"
    [[ -f $dir/extra && -f $dir/SKILL.md ]]
    rm "$dir/extra"
    run remove "${dest[@]}" >/dev/null
    run remove "${dest[@]}" --json | jq -e '.changed|not' >/dev/null
    [[ ! -e $dir ]]
    expect 1 skills update "${dest[@]}"
done
run export nothing-audio --dir "$root/export" >/dev/null
cmp "$root/skill" "$root/export/nothing-audio/SKILL.md"
expect 1 skills remove nothing-audio --dir "$root/export"
ln -s "$root/export" "$root/link"
expect 1 skills install nothing-audio --dir "$root/link/child"
[[ ! -e $root/export/child ]]
mkdir "$root/conflict"
ln -s "$root/export/nothing-audio" "$root/conflict/nothing-audio"
expect 1 skills install nothing-audio --dir "$root/conflict"
mkdir "$root/owned" "$root/owned/nothing-audio"
ln -s "$root/pristine" "$root/owned/nothing-audio/SKILL.md"
expect 1 skills remove nothing-audio --dir "$root/owned"
[[ -f $root/pristine && -L $root/owned/nothing-audio/SKILL.md ]]
expect 2 skills install nothing-audio --agent unknown
expect 2 skills install other --agent pi
expect 2 skills remove nothing-audio --agent pi --force
expect 2 skills install nothing-audio --agent pi --json --dry-run
"$bin" doctor --json | jq -e '.offline and (.display_env|not) and (.session_bus_env|not)' >/dev/null
"$bin" schema --json | jq -e '.properties.bands.items.properties.hz.type == "integer" and (.required|index("battery") != null)' >/dev/null
"$bin" examples list --json | jq -e 'index("nothing-audio status --json") != null' >/dev/null
"$bin" capabilities --json | jq -e '.offline and (.settings|length) == 6 and ([.settings[].values[]]|length)==26' >/dev/null
"$bin" capabilities --model B157 --json | jq -e '.conditional == ["anc high","anc off"]' >/dev/null
"$bin" anc high --dry-run --model B157 --firmware 1.0.2.0 --json | jq -e '.result=="profile_supported"' >/dev/null
"$bin" anc adaptive --dry-run --json | jq -e '.result=="syntax_only"' >/dev/null
expect 1 anc high --dry-run --model B157 --json
jq -e '.result=="firmware_required"' "$root/out" >/dev/null
expect 1 dual on --dry-run --model B172 --json
jq -e '.result=="unsupported"' "$root/out" >/dev/null
"$bin" dual on --dry-run --model B195 --json | jq -e '.result=="profile_supported"' >/dev/null
expect 2 capabilities --model BFFF --json
expect 2 anc high --dry-run --model B157 --firmware x.0.2.1 --json
expect 2 apply-curve '{}' --dry-run --json
expect 2 anc wrong --dry-run --json
expect 2 status --dry-run --json
echo 'ok offline CLI discovery, validation and skill lifecycle'
