#!/usr/bin/env bash
# UE 5.4 installed build. Run Tools/ue.sh build first for the editor modules.
set -eu
cd "$(dirname "$0")/.."
: "${UE_ROOT:?Set UE_ROOT to the Linux engine installation}"
bash "$UE_ROOT/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun -installed \
  -project="$PWD/SaltEchoGame.uproject" -nop4 -unattended -utf8output \
  -platform=Linux -clientconfig=Development -build -cook -map=/Engine/Maps/Entry \
  -ddc=InstalledNoZenLocalFallback -stagingdirectory="${SALT_ECHO_STAGE:-$PWD/Saved/StagedBuilds}" -stage -pak -package -archive \
  -archivedirectory="${SALT_ECHO_ARCHIVE:-$PWD/Saved/Archive}" -AdditionalCookerOptions="-NoSendAnalytics -NoCrashDialog -ini:EditorSettings:[/Script/UnrealEd.CrashReportsPrivacySettings]:bSendUnattendedBugReports=False -ini:EditorSettings:[/Script/UnrealEd.AnalyticsPrivacySettings]:bSendUsageData=False -nullrhi -nosound"

# Non-UFS, versioned Blender region files, adjacent to Content in a Linux build.
harbor=Harbor017
if [[ -d "$PWD/Harbor018" ]]; then harbor=Harbor018; fi
if [[ -d "$PWD/Harbor019" ]]; then harbor=Harbor019; fi
if [[ -d "$PWD/$harbor" ]];then
    for dir in "${SALT_ECHO_STAGE:-$PWD/Saved/StagedBuilds}" "${SALT_ECHO_ARCHIVE:-$PWD/Saved/Archive}";do
        dest="$dir/Linux/SaltEchoGame/$harbor"
        mkdir -p "$dest"
        cp "$PWD/$harbor/"{Strand,Landing,Lock,Berths,Coast,Kunlun,Brine}.sem \
            "$PWD/$harbor/manifest.json" "$dest/"
    done
fi
