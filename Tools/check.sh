#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
P=Plugins/SaltEcho/Source/SaltEcho
mode=${1:-host}
flags=(-Wall -Wextra -pedantic -Werror -O2 -I"$P/Public" -I"$P/Private")
case "$mode" in
    host)
        cxx=${CXX:-g++}
        flags+=(-std=c++14)
        if [[ "${SANITIZE:-0}" == 1 ]]; then
            flags+=(-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
            mode=sanitize
        fi
        ;;
    v22)
        sdk=${UE_SDK_V22:-"$PWD/../toolchains/v22_clang-16.0.6-centos7/x86_64-unknown-linux-gnu"}
        if [[ ! -x "$sdk/bin/clang++" || ! -x "$sdk/bin/ld.lld" ]]; then
            echo 'Set UE_SDK_V22 to the extracted Linux x86_64 v22 SDK folder.' >&2
            exit 2
        fi
        sdk="$(cd "$sdk" && pwd)"
        cxx="$sdk/bin/clang++"
        "$cxx" --version | grep -F 'clang version 16.0.6'
        "$sdk/bin/ld.lld" --version
        flags+=(-std=c++20 -Wshadow -fno-exceptions -fno-rtti -fuse-ld=lld
            --target=x86_64-unknown-linux-gnu --sysroot="$sdk" --gcc-toolchain="$sdk" -B"$sdk/bin")
        ;;
    *) echo 'Usage: Tools/check.sh [host|v22]' >&2; exit 2;;
esac
out="Saved/Tests/$mode"
mkdir -p "$out"
"$cxx" "${flags[@]}" Tests/Check.cpp -o "$out/check"
"$out/check"
"$cxx" "${flags[@]}" Tests/Scene.cpp "$P/Private/HarborScene.cpp" "$P/Private/Ferry.cpp" -o "$out/scene"
"$out/scene"
"$cxx" "${flags[@]}" Tests/Wall.cpp "$P/Private/HarborScene.cpp" -o "$out/wall"
"$out/wall"
"$cxx" "${flags[@]}" Tests/HighQuay.cpp "$P/Private/HarborScene.cpp" -o "$out/quay"
"$out/quay"
"$cxx" "${flags[@]}" Tests/Basin.cpp "$P/Private/HarborScene.cpp" -o "$out/basin"
"$out/basin"
python3 Tools/PortLayout.py --check
python3 Tests/FieldAssets.py
python3 Tools/SurveyAssets.py --fit
python3 Tools/InspectLin.py
python3 -B Tests/Hem.py --strict
"$cxx" "${flags[@]}" Tests/Skinned.cpp -o "$out/skinned"
"$out/skinned"
"$cxx" "${flags[@]}" Tests/Ankle.cpp -o "$out/ankle"
"$out/ankle"
python3 Tests/Package.py
python3 -B Stream/test_actions.py
python3 -B Stream/test_vertical_look.py
python3 -B Tests/TrialReport.py
if command -v node >/dev/null && node -e 'require("node:assert/strict");process.exit(require("node:buffer").Blob ? 0 : 1)' 2>/dev/null; then
    node Stream/test_firstplay.js
    node Stream/test_mouse_look.js
fi
