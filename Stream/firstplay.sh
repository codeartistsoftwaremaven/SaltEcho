#!/bin/bash
# Private Linux trial bundle, one viewport shared by both caption variants.
set -euo pipefail
cd "$(dirname "$0")/.."
[[ $EUID != 0 ]] || { echo 'UE5 must run as an unprivileged user.' >&2; exit 1; }
[[ -x Binaries/Linux/SaltEchoGame && ! -e SaltEchoGame.uproject ]] ||
    { echo 'Run this launcher inside the extracted Linux package.' >&2; exit 1; }
export SALT_ECHO_PORT="${SALT_ECHO_PORT:-17970}" SALT_ECHO_VIEWPORT=1 SALT_ECHO_TRIAL=1
python3 -B - <<'PYT'
import os, socket, tornado.web, PIL.Image
port=int(os.environ['SALT_ECHO_PORT'])
if not 1024 <= port <= 65535: raise SystemExit('Invalid trial port')
with socket.socket() as s:
    s.setsockopt(socket.SOL_SOCKET,socket.SO_REUSEADDR,1)
    s.bind(('127.0.0.1',port))
PYT
mkdir -p Saved/Stream
exec 8>Saved/Stream/trial.lock
flock -n 8 || { echo 'This copy is already running.' >&2; exit 1; }
cleanup() {
    trap - EXIT INT TERM
    for pid in "${web:-}" "${game:-}"; do
        if [[ -n "$pid" ]]; then kill -TERM "$pid" 2>/dev/null || :; fi
    done
    wait || :
}
trap cleanup EXIT
trap 'exit 0' INT TERM
bash Stream/gpu.sh -SaltEchoFirstPlay "$@" >Saved/Stream/native.log 2>&1 &
game=$!
ready=0
for ((i=0;i<90;i++)); do
    if ! kill -0 "$game" 2>/dev/null; then break; fi
    if python3 -B Stream/check_viewport.py >/dev/null 2>&1; then ready=1;break; fi
    sleep 1
done
((ready)) && kill -0 "$game" 2>/dev/null || { echo 'No viewport. Check Saved/Stream/native.log.' >&2; exit 1; }
python3 -uB Stream/server.py &
web=$!
python3 -B - <<'PYT'
import os, json, urllib.request, time
url='http://127.0.0.1:'+os.environ['SALT_ECHO_PORT']
client=urllib.request.build_opener(urllib.request.ProxyHandler({}))
for _ in range(25):
    try:
        with client.open(url+'/health',timeout=2) as response:
            state=json.load(response)
        if state['ue'] and state['renderer'] and state['viewport']=='UE5': break
    except OSError: pass
    time.sleep(.2)
else: raise SystemExit('Trial server failed to start')
for variant in 'AB': print(url+'/?firstplay='+variant)
PYT
wait -n "$web" "$game"
