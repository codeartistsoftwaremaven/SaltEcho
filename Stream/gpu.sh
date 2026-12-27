#!/bin/bash
# Explicit native Linux mode. Keep the Vulkan device and ICD selection external.
set -eu
cd "$(dirname "$0")/.."
mkdir -p Saved/Stream
exec 9>Saved/Stream/game.lock
flock -n 9
printf '0 0 0 0 0 0 0\n' >Saved/Stream/input
export SDL_VIDEODRIVER=dummy
if [[ -x "$PWD/Binaries/Linux/SaltEchoGame" && ! -f "$PWD/SaltEchoGame.uproject" ]]; then
    launch=("$PWD/Binaries/Linux/SaltEchoGame" SaltEchoGame /Engine/Maps/Entry)
else
    launch=("$UE_ROOT/Engine/Binaries/Linux/UnrealEditor" "$PWD/SaltEchoGame.uproject" /Engine/Maps/Entry -game)
fi
size=(-ResX=1280 -ResY=720)
if [[ ${SALT_CAPTURE_HD:-0} == 1 ]]; then size=(-ResX=1920 -ResY=1080 -ForceRes); fi
exec "${launch[@]}" \
  -SaltEchoStream -SaltEchoViewport -RenderOffScreen -vulkan -sm5 -windowed "${size[@]}" \
  -ddc=InstalledNoZenLocalFallback -NoSendAnalytics -ini:Engine:[CrashReportClient]:bStartCRCFromEngineHandler=False -unattended -NoCrashDialog -nocrashreports \
  -nop4 -nosplash -nosound -stdout -FullStdOutLogOutput -ExecCmds="t.MaxFPS 30" "$@"
