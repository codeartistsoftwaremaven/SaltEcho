#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p Saved/Stream
exec 9>Saved/Stream/game.lock
flock -n 9
printf '0 0 0 0 0 0\n' >Saved/Stream/input
exec "$UE_ROOT/Engine/Binaries/Linux/UnrealEditor" "$PWD/SaltEchoGame.uproject" /Engine/Maps/Entry -game \
  -SaltEchoStream -ddc=InstalledNoZenLocalFallback -NoSendAnalytics -unattended -NoCrashDialog \
  -nocrashreports -nullrhi -nop4 -nosplash -nosound -stdout -FullStdOutLogOutput -ExecCmds="t.MaxFPS 45"
