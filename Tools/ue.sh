#!/usr/bin/env bash
# Build on the Linux server, with an authorized UE 5.4 installation.
set -euo pipefail
cd "$(dirname "$0")/.."
action=${1:-check}
case "$action" in
    check|build|smoke|play) ;;
    *) echo 'Usage: Tools/ue.sh [check|build|smoke|play]' >&2; exit 2;;
esac
python3 Tools/preflight.py "$action"
if [[ "$action" == check ]]; then exit 0; fi

root="$(cd "$UE_ROOT" && pwd)"
builder="$root/Engine/Build/BatchFiles/Linux/Build.sh"
editor="$root/Engine/Binaries/Linux/UnrealEditor"
cmd="$root/Engine/Binaries/Linux/UnrealEditor-Cmd"
project="$PWD/SaltEchoGame.uproject"
if [[ ! -x "$cmd" ]]; then cmd="$editor"; fi
mkdir -p Saved/Logs
bash "$builder" SaltEchoGameEditor Linux Development -Project="$project" -WaitMutex
# The headless host has no usable IPv6 loopback for the Zen service.
cache=(-ddc=InstalledNoZenLocalFallback -NoSendAnalytics -unattended -NoCrashDialog -nocrashreports -ini:EditorSettings:[/Script/UnrealEd.CrashReportsPrivacySettings]:bSendUnattendedBugReports=False -ini:EditorSettings:[/Script/UnrealEd.AnalyticsPrivacySettings]:bSendUsageData=False)
headless=("${cache[@]}" -nullrhi -nop4 -nosplash -nosound -stdout -FullStdOutLogOutput)
# A cold commandlet launch can take several minutes on glibc 2.23.
for mat in Site Echo Lake Weathered; do
    if [[ ! -s "Content/Harbor/M_$mat.uasset" ]]; then
        "$cmd" "$project" -run=pythonscript -script="$PWD/Tools/Materials.py" "${headless[@]}"
        break
    fi
done
for mat in Site Echo Lake Weathered; do
    if [[ ! -s "Content/Harbor/M_$mat.uasset" ]]; then
        echo "Missing generated material M_$mat" >&2
        exit 1
    fi
done
if [[ ! -s Content/Harbor/Quarter/M_Quay.uasset || ! -s Content/Harbor/Quarter/M_Boards.uasset ]]; then
    "$cmd" "$project" -run=pythonscript -script="$PWD/Tools/QuarterMaterials.py" "${headless[@]}"
    test -s Content/Harbor/Quarter/M_Quay.uasset && test -s Content/Harbor/Quarter/M_Boards.uasset || exit 1
fi
if [[ ${SALT_ECHO_SHORE:-1} == 1 ]] && ! python3 Tools/FetchShore.py --ready; then
    python3 Tools/FetchShore.py
    "$cmd" "$project" -run=pythonscript -script="$PWD/Tools/Shore.py" "${headless[@]}"
    python3 Tools/FetchShore.py --ready || { echo 'Incomplete shore import' >&2; exit 1; }
fi
if [[ ${SALT_ECHO_ART11:-1} == 1 ]] && ! python3 Tools/SurveyAssets.py --ready; then
    python3 Tools/SurveyAssets.py
    "$cmd" "$project" -run=pythonscript -script="$PWD/Tools/LinImport.py" "${headless[@]}"
    python3 Tools/SurveyAssets.py --seal
fi
if [[ ${SALT_ECHO_ART11:-1} == 1 ]] && ! python3 Tools/CityAssets.py --ready; then
    python3 Tools/CityAssets.py
    "$cmd" "$project" -run=pythonscript -script="$PWD/Tools/CityImport.py" "${headless[@]}"
    python3 Tools/CityAssets.py --seal
fi
case "$action" in
    smoke)
        log="$PWD/Saved/Logs/SaltEchoSmoke-$(date -u +%Y%m%d-%H%M%S)-$$.txt"
        timeout --kill-after=30s 900s "$editor" "$project" /Engine/Maps/Entry -game \
            -SaltEchoSmoke "${headless[@]}" 2>&1 | tee "$log"
        if ! grep -Fq SALT_ECHO_SMOKE_PASS "$log" || grep -Fq SALT_ECHO_SMOKE_FAIL "$log"; then
            echo "Chapter test failed. Inspect $log" >&2
            exit 1
        fi
        ;;
    play)
        exec "$editor" "$project" /Engine/Maps/Entry -game -ddc=InstalledNoZenLocalFallback -vulkan -sm5 \
            -windowed -ResX=1600 -ResY=900 -log
        ;;
esac
