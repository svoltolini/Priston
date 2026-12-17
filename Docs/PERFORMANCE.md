# Measuring the packaged single-player game

Use a signed UE 5.9 Development package of the current local project, including the player, resident and monster art. Keep copies of the app and logs outside source control. Use an isolated checkout for packaging when another editor or build owns the main checkout. Follow [development setup](DEVELOPMENT.md) before building.

## Run a comparison

The runner needs Python 3.9 or newer and the executable Mac helper. The standard tours use the helper with VSync off. Each invocation gets a new Saved directory in the sandbox, its own log and a separate folder for captures. No normal save is used. Keep the input apps at fixed paths until the run finishes. Use a fresh output path each time.

```sh
./Scripts/mac.sh build
./Scripts/mac.sh package
python3 -B Scripts/test_performance.py
review="$(mktemp -d "$HOME/Priston-timings.XXXXXXXX")"
xcrun clang -fobjc-arc -framework Cocoa -framework CoreGraphics Scripts/performance_host.m -o "$review/host"
export PRISTON_HOST_PROBE="$review/host"
python3 -B Scripts/performance.py --out "$review/smoke" market
python3 -B Scripts/performance.py --out "$review/visits" outside inn exits rooms
python3 -B Scripts/performance.py --out "$review/ab" --compare-street --repeat 3 --wait-quiet exits rooms
python3 -B Scripts/performance.py --out "$review/display" --display --compare-street --repeat 3 --wait-quiet exits rooms
python3 -B Scripts/performance.py --out "$review/window" --display atlas journey
python3 -B Scripts/performance.py --out "$review/regression" --display --wait-quiet --repeat 3 --check market --check market-opening rooms
```

For the same-package comparison, A adds `-PristonPerf -RecreateStreet`. B uses the normal rendering path. The control switch only exists in Development and requires the recorder. Outside room visits the switch has no effect. Use those negative controls to estimate noise. To compare two instrumented packages instead, use `--app /path/to/control/Priston.app --candidate /path/to/current/Priston.app`. Keep hour, seed, camera, actual viewport, display path, sound and preset matched. A and B run consecutively in each repetition.

Use `--check` once per required warm segment in a regression run. Missing segments, exclusions and misses in any repetition return a nonzero status. Use only names present on every requested route. The check uses 2560×1440 High and a minimum of 30 frames. Verify the intended path and sample duration in the raw files. The default command permits slower comparison baselines and stores the results for review.

The optional Mac host probe above records thermal state, power mode, maximum refresh, pixel scale, sleep, game visibility and foreground status. Compare `display_samples`, `visible_samples` and `foreground_samples` for windowed runs. Zero display samples means window state was unobserved. Each sample checks process IDs against the launched executable. Check `power.jsonl` for changes. The probe cannot measure the refresh rate actually presented or how much of a window another app covered.

Use `atlas --copy-profile /path/to/private/Saved` to check a copy of a save. This copies the .sav files, text preferences and Mac GameUserSettings.ini into a new session. The new files and resulting captures contain private player data. Keep the output outside the repository. Without this option the runner always starts with empty settings.

`--wait-quiet` checks for AC and other game or build activity before each launch. It never terminates anything. Read the workload samples and power logs afterwards. Archive interrupted runs even if they were fast. Wait for contention to clear, repeat exclusions and investigate borderline results. Compare each route independently. Keep launches, transitions, warm gameplay, fixed-step checks, captures and profiling separate. Review desktop runs for focus, compositing, refresh, power mode and actual device sound. The menu and journey driver uses the normal input path outside tour mode and leaves VSync at its isolated settings. It does not test physical display or speaker latency.

## What the runner covers

| Names | Workload |
| --- | --- |
| market, rooms | Standard SunwellBench and legacy three rooms followed by BankWalk. Legacy summaries remain in the log. |
| outside, inn, exits | Same approach, waits and street positions with zero visits, the inn only, or all three visits. Each doorway is held for four seconds after the exit frame ends. Fixed steps use game time. Review the recorded position, angle and clock. |
| repeat | Five sets of three visits and component counts. This is diagnostic. `-CountStreet` also records static mesh bounds at the first entrance. |
| college, mill, snow, GateWalk, LaneWalk, LakeWalk, OrchardWalk, PortalWalk | University, night rain, winter night, gate, inn lane, waterfront, orchard and portal. |
| MarketCycle, SeasonCycle, ClimateTravel | Calendar and transition tests. Some periods advance artificially. |
| ResidentsWalk, pear, block, interrupt, pearTravel | Residents and portraits, evening delivery, path recovery, interruptions, and reconciliation after travel. |
| atlas, journey, PointerWalk, ClassWalk, HudWalk, OutfitWalk, WaylightWalk, GraphicsWalk | Menu and map checks, ordinary controller journey, input, class selection, HUD, equipment, trade, lesson and settings. |
| road, look0 through look6, soak | Moving town and field road test, each travel appearance, and a first hunt followed by four more cart and bell round trips in the same session. |
| east, wet | Historical seven Vale camera pans with 96 warm frames and 240 measured samples each, in clear weather or rain. |
| circuit0 through circuit8 | Pear Rows, Clover Fold, Hazel Rise, Reed Bend, Bellscar, Bell Road and the north, middle and south bridges. Each starts at its first stop and follows real navigation through the loop. |
| fight, monster, players | Buffered combat scenes, the original verbose MonsterBench, and PlayerBench. The staged fight places actors and restores health between scenes. Check actual attackers and stars in the raw data. |
| MonsterWalk, BellThiefWalk, den, stars | Roster fights, Bell Thief, fixed-step encounter checks and the Starfall lock, cooldown, contact and target loss checks at 30 and 60 Hz. Use the default seed 44 for stars and the real-time fight. Seed 5 rolls only four targets at the third clearing. |
| study30, study60, study120, PlayerNear, PlayerInterrupt, PlayerMobility, audio, valeAudio | Player timing and movement checks, and deterministic audio in each world. |

```sh
python3 -B Scripts/performance.py --out "$review/field" --display --repeat 3 road east fight
python3 -B Scripts/performance.py --out "$review/seed5" --seed 5 road
python3 -B Scripts/performance.py --out "$review/graphics" --size 1920x1080 --quality Medium PointerWalk market
python3 -B Scripts/performance.py --out "$review/preview" --display ClassWalk
python3 -B Scripts/performance.py --out "$review/classes" --shots --flag=-UseFixedTimeStep --flag=-FPS=30 ClassWalk
python3 -B Scripts/performance.py --out "$review/images" --shots --compare-street --flag=-UseFixedTimeStep --flag=-FPS=30 exits
python3 -B Scripts/performance.py --out "$review/gpu" --compare-street profile
python3 -B Scripts/performance_gpu.py "$review/gpu"
python3 -B Scripts/performance.py --out "$review/insights" --trace --sound market fight
python3 -B Scripts/performance_report.py "$review"
```

`--flag=-Option` forwards one additional argument. Use `--display` for a real window with sound. This sets `PRISTON_TOUR_SPLASH=1` for the helper, letting Unreal request foreground activation at startup. The default helper still skips the splash. Avoid mixing these different launch paths when comparing startup times. Offscreen runs default to silent and `--sound` enables their device output. The deterministic audio cases use an offline device. `--shots` is a separate functional pass. For a class preview, use the fixed-step capture documented in [the player guide](PLAYERS.md). Writing a large image can consume the preview interval on a real clock. Keep the real-time class pass capture-free. Never quote fixed playback rates as measured throughput.

## Read the evidence

`runs.csv` lists launch conditions, warnings, executable hash prefix, viewport checks, times for LoadMap and the first observation of navigation readiness. `segments.csv` keeps one row per contiguous visit. Some extra rows are subsets of a longer row. `market-opening` ends at the first orbit. The exit event is the first outside interval and the following window contains whole intervals ending in the next four wall-clock seconds. The original full phase includes the event. A hitch can leave a one-second bucket empty. Never fill missing buckets with zero. `load-Vale` and `load-Sunwell` span departure through the first new-world frame. The separate captured LoadMap duration excludes other parts of the trip.

The full arrival row includes the interval that loaded the new world. This row stays in the report as a transition. The `-after-load` subset starts on the very next frame, keeping every later stall. Use it to distinguish a long map load from a slowdown after arriving. These rows overlap the original visit.

The `exit_frames_4s` column counts completed intervals after restoration within the hold. A `-crossing` row reports the full interval that crosses the four-second boundary when recorded. If one stall occupies the entire window, there are zero completions and no percentile for that window. The legacy rooms route has a shorter hold.

Each `capture/PristonFrames.csv` is buffered until engine shutdown. Wall intervals come from consecutive engine frame ends. Frame numbers are absolute game frames. The clock is seconds since process initialization. Thread values may be delayed or include waits. CPU, GPU and nested passes overlap. Memory is process physical usage sampled about once per second. GC is the engine's latest collection frame. The additional raw profile and console outputs stay private.

Compute FPS from interval count divided by elapsed seconds. Percentiles use nearest rank. The three threshold counts use strict comparisons above 16.67, 33.33 and 50 ms. Lost time sums excess over 16.67 ms. Hitch excess applies the same calculation only to intervals above 33.33 ms. Report individual repetitions and ranges. The target is at least 60 FPS and p95 at most 16.67 ms on every representative warm route at verified High, 2560×1440, 100% scale. A budget cell is a numerical screen only. Inspect sample duration, actors, HUD, audio, actual settings, workload, visual matches and run validity before accepting it. A successful tour alone verifies its gameplay assertions.

The GPU profile starts the UE CSV Profiler with GPU events, ends recording after the market route and continues into the civic walk for the file to flush. The GPU reader requires consistent in-band frame markers and skips incomplete segments. Missing or all-zero counters are unavailable. The Insights option writes a local trace with game, task, frame, GPU, file and loading channels where provided by the build. Open it in Unreal Insights. Do not infer completion of a track from its requested channel name.
