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
