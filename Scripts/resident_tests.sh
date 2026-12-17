#!/bin/bash
# Run from any directory against the current Mac package, saving each result.
set -euo pipefail
cd -P "$(dirname "$0")/.."
case "${1:-}" in
    base) cast=-BaseCast ;;
    detailed) cast=-RequireWardrobe ;;
    timing) cast= ;;
    *) echo "Usage: $0 {base|detailed|timing}" >&2; exit 2 ;;
esac
mkdir -p Saved/Residents
reports="$(mktemp -d "$PWD/Saved/Residents/$1.XXXXXX")"
echo "Reports in $reports"
fail=0
check_walk() {
    local name="$1" kind="$2"
    shift 2
    local run="$reports/$name"
    mkdir -p "$run"
    printf '%q ' ./Scripts/mac.sh "$kind" -RenderOffScreen "$@" >"$run/command"
    if ! ./Scripts/mac.sh "$kind" -RenderOffScreen "$@" >"$run/result" 2>&1; then
        fail=1
        printf 'Failed %s\n' "$name" >&2
    fi
    if [[ -f "Saved/Logs/$kind.log" && "Saved/Logs/$kind.log" -nt "$run/command" ]]; then
        cp "Saved/Logs/$kind.log" "$run/log"
        grep -E 'PristonTour (PASS|FAIL)|Resident timing|Pear frames|Market sample' "$run/log" || fail=1
    else
        echo "Missing fresh log for $name" >&2
        fail=1
    fi
}
if [[ $1 == timing ]]; then
    check_walk market tour -MarketHour=11 -GraphicsPreset=High
    check_walk delivery tour -MarketHour=17.69 -GraphicsPreset=High -SunwellBench -PearWalk
    check_walk portraits tour -MarketHour=15 -GraphicsPreset=High -SunwellBench -ResidentsWalk
    exit "$fail"
fi
archive=Builds/Mac/Priston.app/Contents/UE/Priston/Content/Paks/Priston-Mac.utoc
LC_ALL=C strings "$archive" >"$reports/container.txt"
python3 Scripts/check_residents.py "--$1" "$reports/container.txt"
check_walk normal tour -NoSound
for hour in 11 21; do
    check_walk "residents-$hour" tour -DeterministicAudio -ResidentsWalk "$cast" "-MarketHour=$hour"
done
for hour in 15 17.5 22; do
    for test in WaylightWalk OutfitWalk; do
        check_walk "$test-$hour" tour -DeterministicAudio "-$test" "-MarketHour=$hour"
    done
done
check_walk hud tour -DeterministicAudio -HudWalk -MarketHour=13
PRISTON_TOUR_SIZE=1280x720 check_walk hud-small tour -DeterministicAudio -HudWalk -MarketHour=13
check_walk road tour -NoSound -ValeWalk -ValeRoad
check_walk rain tour -DeterministicAudio -ResidentsWalk -MarketHour=15 -MarketRain -GraphicsPreset=Low
check_walk snow tour -DeterministicAudio -ResidentsWalk -MarketHour=22 -MarketSnow -GraphicsPreset=Medium
check_walk seasons tour -DeterministicAudio -SeasonCycle
check_walk subtitles tour -SilentResidents -ResidentsWalk -MarketHour=11
check_walk access tour -PearWalk -ResidentAccess -MarketHour=15
if ! grep -q 'PristonTour zero funds at four posts' "$reports/access/log"; then
    echo 'Missing the resident access probe. Check that this package includes the latest developer tests.' >&2
    fail=1
fi
check_walk cadence tour -UseFixedTimeStep -FPS=30 -PearWalk -IntervalProbe -InterruptRound -MarketHour=17.69
if ! grep -q 'Pear measured step=2 ' "$reports/cadence/log" || ! grep -q 'Pear measured step=5 ' "$reports/cadence/log"; then
    echo 'Both legs must include a measured long frame.' >&2
    fail=1
fi
check_walk basket tour -DeterministicAudio -PearWalk -MarketHour=17.69
check_walk pause tour -DeterministicAudio -PearWalk -MarketHour=17.69 -InterruptRound
check_walk midnight tour -DeterministicAudio -PearWalk -MarketHour=17.69 -InterruptRound -MidnightRound
check_walk obstruction tour -DeterministicAudio -PearWalk -MarketHour=17.69 -BlockRound -RepeatRound
check_walk away tour -DeterministicAudio -ValeWalk -ValeRoad -PearTravel -MarketHour=17.25
exit "$fail"
