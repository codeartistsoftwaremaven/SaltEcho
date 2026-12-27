#!/bin/bash
# Run after packaging. Use an explicit output path and a clean tar allowlist.
set -euo pipefail
repo=$(cd "$(dirname "$0")/.." && pwd)
release=$(cd "${1:?usage: trial_bundle.sh /release/Linux output.tar.gz}" && pwd)
out=${2:?output.tar.gz}
[[ ! -e "$out" ]] || { echo 'Output already exists.' >&2; exit 1; }
umask 077
temp=$(mktemp "$out.part.XXXXXX")
trap 'if [[ -e "$temp" ]]; then unlink "$temp"; fi' EXIT
# A staging volume may be mounted noexec. Check the archived mode bits.
binary="$release/SaltEchoGame/Binaries/Linux/SaltEchoGame"
test -f "$binary" && test -r "$binary" || exit 1
(( (8#$(stat -c %a "$binary") & 0100) != 0 ))
test -f "$release/SaltEchoGame/Plugins/SaltEcho/Resources/Cistern.wav"
tar --owner=0 --group=0 --numeric-owner --sort=name --exclude='Saved' --exclude='Intermediate' \
    --exclude='*.log' --exclude='*.sym' --exclude='*.debug' --exclude='libVkLayer_*' \
    --transform='s,^Stream/,Linux/SaltEchoGame/Stream/,' \
    --transform='s,^Engine/,Linux/Engine/,' --transform='s,^Engine$,Linux/Engine,' \
    --transform='s,^SaltEchoGame/,Linux/SaltEchoGame/,' \
    -C "$release" -cf - Engine SaltEchoGame/{Binaries,Content,Plugins} \
    -C "$repo" Stream/{firstplay.sh,firstplay.js,game.js,index.html,gpu.sh,check_viewport.py,server.py,actions.py,vertical_look.py} \
    Docs/{FirstPlay091,FirstPlay092}.md Docs/FirstPlayPilot.csv Tools/trial_report.py | gzip -2 >"$temp"
tar -tzf "$temp" >/dev/null
mv -n "$temp" "$out"
test ! -e "$temp"
sha256sum "$out"
