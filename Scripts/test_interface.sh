#!/bin/bash
# Exercise the Development controller, with its ordinary input path and clock.
# No -PristonTour, shared preferences or reused logs.
set -euo pipefail
cd -P "$(dirname "$0")/.."
app="${PRISTON_APP:-$PWD/Builds/Mac/Priston.app}"
mode="${1:-controls}"
size="${PRISTON_TOUR_SIZE:-1280x720}"
if ! [[ "$size" =~ ^[1-9][0-9]{2,4}x[1-9][0-9]{2,4}$ ]]; then
    echo 'Expected WIDTHxHEIGHT' >&2
    exit 2
fi
codesign --verify --deep --strict "$app"
parent="$HOME/Library/Containers/io.github.svoltolini.Priston/Data/InterfaceChecks"
mkdir -p "$parent"
sandbox="$(mktemp -d "$parent/$mode.XXXXXXXX")"
args=(-NoSplash -NoVSync -ForceRes -windowed "-ResX=${size%x*}" "-ResY=${size#*x}"
      "-UserDir=$sandbox" -stdout -FullStdOutLogOutput -MarketHour=13 -ClimateSeed=8271 -ValeSeed=44)
case "$mode" in
    controls) extra=(-NoSound -MarketShots) ;;
    viewport|retina) extra=(-AtlasViewport -AtlasObserve -MarketShots -NoSound) ;;
    pointerjourney) extra=(-AtlasViewport -AtlasObserve -AtlasJourney -MarketShots -NoSound) ;;
    cycles) extra=(-AtlasStats -AtlasCycles -NoSound) ;;
    edge) extra=(-NoSound -MarketShots -AtlasJourney -QuickPlay -AtlasFieldCheck -UseFixedTimeStep -FPS=24) ;;
    unwritable)
        mkdir -p "$sandbox/Saved/Settings/Interface.txt"
        extra=(-AtlasUnwritable -MarketShots -NoSound) ;;
    malformed)
        mkdir -p "$sandbox/Saved/Settings"
        printf '2 133 153 104 1 0 1 14' > "$sandbox/Saved/Settings/Interface.txt"
        extra=(-AtlasMalformed -NoSound) ;;
    maximum) extra=(-NoSound -MarketShots -AtlasText=200) ;;
    journey) extra=(-MarketShots -AtlasJourney) ;;
    quick) extra=(-MarketShots -AtlasJourney -QuickPlay) ;;
    minimal) extra=(-MarketShots -AtlasJourney -AtlasMinimal) ;;
    film) extra=(-AtlasFilm -AtlasJourney) ;;
    profile) extra=(-NoSound -AtlasStats) ;;
    window) extra=(-AtlasObserve) ;;
    *) echo 'Use controls, viewport, retina, pointerjourney, cycles, edge, unwritable, malformed, maximum, journey, quick, minimal, film, profile or window.' >&2; exit 2 ;;
esac
if [[ "$mode" != window ]]; then
    args+=(-unattended -AtlasCheck)
    if [[ "$mode" != retina ]]; then args+=(-RenderOffScreen); fi
fi
echo "Evidence in $sandbox"
printf '%s\n' "$app" "${args[@]}" "${extra[@]}" > "$sandbox/arguments.txt"
"$app/Contents/MacOS/Priston" "${args[@]}" "${extra[@]}" > "$sandbox/run.log" 2>&1 || {
    tail -30 "$sandbox/run.log" >&2
    exit 1
}
if [[ "$mode" != window ]]; then
    if grep -F 'AtlasCheck FAIL' "$sandbox/run.log"; then exit 1; fi
    grep -F "AtlasCheck PASS $size " "$sandbox/run.log"
fi
