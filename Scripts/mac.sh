#!/bin/bash
set -euo pipefail
cd -P "$(dirname "$0")/.."
export DEVELOPER_DIR="${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}"
UE="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}/Engine"
BATCH="$UE/Build/BatchFiles"
PROJECT="$PWD/Priston.uproject"
EDITOR="$UE/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
APP="$PWD/Builds/Mac/Priston.app"

verify_bundle() {
    local path="$1"
    local data="$path/Contents/UE/Priston/Content/Paks/Priston-Mac"
    for file in "$data.pak" "$data.ucas" "$data.utoc"; do
        test -s "$file" || { echo "Missing game data at $file" >&2; return 1; }
    done
    lipo -verify_arch arm64 "$path/Contents/MacOS/Priston"
    codesign --verify --deep --strict "$path"
}

copy_bundle() {
    # UE 5.9's Mac -archive step can instead copy Binaries/Mac without Contents/UE.
    local staged="$PWD/Saved/StagedBuilds/Mac/Priston.app"
    verify_bundle "$staged"
    mkdir -p "$PWD/Builds/Mac"
    local temp
    temp="$(mktemp -d "$PWD/Builds/Mac/staging.XXXXXX")"
    ditto "$staged" "$temp/Priston.app"
    verify_bundle "$temp/Priston.app"
    if [[ -d "$APP" ]]; then mv "$APP" "$temp/previous.app"; fi
    mv "$temp/Priston.app" "$APP"
    if [[ -d "$temp/previous.app" ]]; then rm -rf "$temp/previous.app"; fi
    rmdir "$temp"
    echo "Ready to play at $APP"
}

generate_market() {
    mkdir -p Saved/Logs
    local report="$PWD/Saved/Logs/GenerateMarket.log"
    "$EDITOR" "$PROJECT" /Engine/Maps/Entry -ExecutePythonScript="$PWD/Scripts/build_market.py" \
        -unattended -nosplash -NoSound -stdout -FullStdOutLogOutput "$@" >"$report" 2>&1 || {
        tail -30 "$report" >&2
        return 1
    }
    grep -q PRISTON_MARKET_SAVED "$report" || { tail -30 "$report" >&2; return 1; }
}

check_content() {
    local -a files
    files=(
        Content/Maps/MarketSquare.umap
        Content/Art/M_Sunwell.uasset
        Content/Blueprints/BP_MarketMode.uasset
        Content/Blueprints/BP_Mira.uasset
        Content/Blueprints/BP_Traveler.uasset
        Content/Blueprints/BP_Sunwell.uasset
    )
    local count=0
    for file in "${files[@]}"; do
        if [[ -e "$file" ]]; then count=$((count+1)); fi
    done
    if [[ $count == 0 ]] && ! git ls-files --error-unmatch -- "${files[0]}" >/dev/null 2>&1; then
        echo "Generating Sunwell Market from the project source..."
        generate_market
    fi
    for file in "${files[@]}"; do
        if [[ ! -s "$file" ]] || head -c 64 "$file" | grep -aq '^version https://git-lfs'; then
            echo "Missing asset or Git LFS pointer at $file. Restore the file or run git lfs pull." >&2
            return 1
        fi
    done
}

case "${1:-}" in
  build) "$BATCH/Mac/Build.sh" PristonEditor Mac Development -Project="$PROJECT" -Architecture=arm64 -WaitMutex
    check_content ;;
  editor) shift; exec "$EDITOR" "$PROJECT" -ModelContextProtocolStartServer "$@" ;;
  generate) generate_market ;;
  lighting) generate_market -MarketMaterialOnly ;;
  package)
    if [[ ! -f Content/Maps/MarketSquare.umap ]]; then "$PWD/Scripts/mac.sh" build; fi
    check_content
    "$BATCH/RunUAT.sh" BuildCookRun -project="$PROJECT" -nop4 -platform=Mac -gamearchitecture=arm64 \
      -clientconfig=Development -build -cook -stage -pak -iostore -unattended -utf8output
    copy_bundle ;;
  export) copy_bundle ;;
  tour|screenshots)
    verify_bundle "$APP"
    mkdir -p Saved/Logs
    opts=(-NoSplash)
    if [[ "$1" = screenshots ]]; then opts+=(-MarketShots); fi
    log="$PWD/Saved/Logs/$1.log"
    "$APP/Contents/MacOS/Priston" -windowed -ResX=2560 -ResY=1440 -ForceRes -NoVSync -unattended \
      -PristonTour -stdout -FullStdOutLogOutput "${opts[@]}" "${@:2}" >"$log" 2>&1
    grep 'PristonTour PASS 2560x1440' "$log" ;;
  *) echo "Usage: $0 {build|editor|generate|lighting|package|export|tour|screenshots}" >&2; exit 2 ;;
esac
