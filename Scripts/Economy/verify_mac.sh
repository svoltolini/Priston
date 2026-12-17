#!/bin/bash
# Run from an isolated packaged project. Each helper invocation replaces tour.log.
set -eu
cd "$(dirname "$0")/../.."
out="${1:?absolute evidence directory}"
mkdir -p "$out"
export PRISTON_TOUR_SIZE="${PRISTON_TOUR_SIZE:-1280x720}"
bundle=$(/usr/libexec/PlistBuddy -c 'Print :CFBundleIdentifier' Builds/Mac/Priston.app/Contents/Info.plist)
home="$HOME/Library/Containers/$bundle/Data"
run=$(mktemp -d "$home/EconomyChecks.XXXXXXXX")
printf '%s\n' "$run" > "$out/container.txt"
failed=0
walk() {
    local tag="$1"
    shift
    mkdir -p "$out/$tag" "$run/$tag/Saved"
    if ./Scripts/mac.sh tour -RenderOffScreen "-UserDir=$run/$tag" "$@" >"$out/$tag/result.txt" 2>&1; then
        cat "$out/$tag/result.txt"
    else
        failed=1
        echo "Failed $tag"
    fi
    cp Saved/Logs/tour.log "$out/$tag/tour.log"
}
walk Town -NoSound
walk Class -ClassWalk -NoSound -MarketHour=15 -UseFixedTimeStep -FPS=30
walk Den -NoSound -ValeWalk -ValeReel -DenChecks -ValeSeed=44 -UseFixedTimeStep -FPS=30
walk Monster -NoSound -ValeWalk -MonsterWalk -UseFixedTimeStep -FPS=30 -MarketHour=14
walk Bell -NoSound -ValeWalk -BellThiefWalk -UseFixedTimeStep -FPS=30 -MarketHour=14
walk Road -NoSound -ValeWalk -ValeRoad
walk Outfit -OutfitWalk -MarketHour=15 -DeterministicAudio
walk Hud -HudWalk -MarketHour=13 -DeterministicAudio
walk Residents -ResidentsWalk -MarketHour=11 -DeterministicAudio
# Peg the calendar to game frames so a slow warm-up cannot miss basket pickup.
walk Pear -PearWalk -MarketHour=17.69 -DeterministicAudio -UseFixedTimeStep -FPS=30 -GraphicsPreset=Low
mkdir -p "$run/Atlas/Saved/Settings"
if ! Builds/Mac/Priston.app/Contents/MacOS/Priston -windowed -ResX=1280 -ResY=720 -ForceRes -NoVSync \
    -unattended -RenderOffScreen -NoSound -NoSplash -ClimateSeed=17 "-UserDir=$run/Atlas" \
    -AtlasCheck -stdout -FullStdOutLogOutput >"$out/Atlas.log" 2>&1 ||
    ! grep -F 'AtlasCheck PASS 1280x720' "$out/Atlas.log"; then
    failed=1
fi
exit "$failed"
