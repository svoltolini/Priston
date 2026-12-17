# Listening to Priston

Start beside the fountain. Orbit until the water crosses the centre. Greet Mira, replay her line, then leave the stalls for the river. Walk under the pottery roof in the rain and visit the bank, library and Sun & Bell. Listen for the change from a hard entrance hall to boards and a nearby fire. Take the west cart to East Bell. Cross the brook, change class outside combat and try an occupied clearing. Listen for the approach, warning, release and actual contact. Leave the clearing to hear the recovery.

## Controls

Open Settings and select Audio. Each slider runs from silence to its authored full level. Quiet dynamics narrows the range of the world mix and trims speech. **M** fades the regional music for this session. **K** changes the traveller’s footsteps in Windbell Vale. Both preserve the saved fader. The menu shows an active shortcut mute next to its slider. Reset restores the seven faders and dynamics. Settings live under the platform’s project Saved directory in `Settings/PristonAudio.txt`. A standard development tour uses `Tests/PristonAudio.txt` and ignores stored values unless asked to reload them.

| Fader | Sources |
|---|---|
| Master | World, interface and spoken readings |
| Music | Sunwell plucked and bowed strings, Vale pipe, strings and percussion |
| Environment | Water, fire, weather, birds, hourly bell, market life, work, creatures’ footfalls, residents’ steps |
| Effects | Combat, rewards, breath, interaction, doors, trade, magic, travel |
| Footsteps | The traveller’s paired contacts, equipment and cloth |
| Dialogue | The current resident reading |
| Interface | Title, controls, pause, resume, focus, pages and menu confirmations |

## Implementation

Source paths below are relative to `Source/Priston`. `PristonAudio.cpp` owns the session settings. Each map has a world component and a separate interface component that can play during a pause. Each procedural SoundWave is a stereo 24 kHz source. Unreal resamples at the mixer. Speech uses the existing cooked SoundWaves. Scene targets and at most 128 immediate events pass to each renderer through a bounded mailbox. On contention the render thread keeps its current target and retries on the next pull. It reads no actor or Blueprint data. The encounter journal has independent readers for live and review playback.

The listener position follows the traveller. The active camera supplies yaw. Source direction, range, daily weather and shelter determine the target for the stereo beds. The bed gains, dynamics and room sends are smoothed in samples. Three separate early reflection paths keep a muted category’s tail out of the others. `PristonFoley.cpp` allocates up to 128 damped resonances and filtered noise bursts per renderer. Distant details have lower priority than warnings and hit confirmations. A stolen mode leaves a short decaying tail. Consecutive loot acknowledgements share a 200 ms window. The main bell follows the calendar even if music is silent. Resident chime reactions run without an audio device.

## Supplied themes

The project’s original note and rhythm tables remain in `SunwellMusic.cpp` and `WindbellMusic.cpp`. This pass edits playback of those two scores. It adds no new composition. The score clock continues during slider and shortcut mutes. Room changes adjust the existing performance without restarting it. Travel rebuilds the appropriate regional renderer at the new map.

| Export | Existing parts in order | Playback edits |
|---|---|---|
| Lanterns | Lead, lute, bass bow, upper bow | Twelve passes of the existing 16-bar source. Daybreak brings up the lead and upper bow. The inn favours the close lute, shortens the room return and increases tempo. Winter and night retain the source’s slower pulse. Two quiet spans let the street surface. |
| Reeds | Reed, plucked strings, drum, shaker | Thirteen passes of the existing 16-bar source. The refuge favours strings. Increasing threat raises percussion and suppresses competing wildlife. The pipe recedes in a pack and returns as pressure falls. Quiet spans apply away from danger. |

## Cue inventory

`AudioEvents.h` defines the event names and the surface order. `MarketSound.cpp` and `SunwellSound.cpp` own the continuous city mix. `WindbellSound.cpp` owns field beds. `PristonFoley.cpp` is the editable event bank.

| Place or action | Trigger and sound |
|---|---|
| Market and fountain | Distance from centre, daylight and cloud control street noise, cloth, intermittent hooves, spray and droplets. |
| Cathedral and Sun Gate | Two bell strikes between 07:00 and 21:00 on a qualifying hour change. Hinge and stop follow gate travel. |
| Pottery, mill and river | Roof shelter, Oswin’s ceramic contact, visible wheel phase and a river bed panned to the bank. |
| Lake, piers and boats | Nearest shore, waterbirds, wooden contacts, hull strain and the end of a visible trout leap. |
| Fire court and Starwater | Hearth by position and heat. Portal bed and progress edges at the seal. |
| Interiors | Signed door transition, longer vault return and latch in the bank, low page rustle in the library, fire, crockery and wood in the inn. |
| East Bell, tracks, crossings, fields and camps | Travel and return threshold, brook direction, three wooden crossings, grass and wet banks, brush, wind, camp heat and barn shelter. |
| Weather and wildlife | Calendar weights, dawn, sun height, wind, precipitation, dampness and snow cover. Birds retreat during speech and threat. |
| Traveller | `TownFigure.cpp` compares the mesh contact serial across the existing gait advance. Side, contact speed, appearance, boots, floor and wetness drive each event. Surface order is stone, grass, trail, bank, wood, hall and snow. |
| Residents | `ResidentWork.cpp` follows stride and the work gesture. Mira, Rowan, Oswin, Aldren, Tobin, Anselm, Silvan, Reto, Lukas, Ulrich, Matthias and Elsbet use the role index. The pear basket follows actual pickup and transfer. |
| Conversation | `MarketPlay.cpp` stops a preceding line before replay or dismissal. `VoiceTrim.inl` lists all twelve Day, Night and Context sets and Rowan’s Delivered take. Subtitles stay available independently of playback. |
| Basic action | `Windbell.cpp` follows existing action, release and damage decisions. Both mages share timing. Court adds glass and cuff rustle. Knight has a low metallic clack, archer a short snap, cleric a longer ring, orc a heavy low contact and berserker a coarse double rush. No new skill or damage rule. |
| Creatures | Walk, notice, warning, projectile where supported, contact, flinch, stop and fall follow the live encounter events. See the palette below. |
| Starfall and packs | Rejection, falling sparks, locked target loss, one central landing, per-target reaction, retreat, defeat, recovery, gathered plant, grouped loot and level. |
| Services | The inventory owns accepted purchases, sales, eating, three potion types, equipping, removal and forge success. Trade handles review, back and rejection. Waylight has separate lesson, restore, cast, unavailable and arrival events. |
| Menus and navigation | Atlas owns title, pause, resume, focus, tabs, options, guide, map and bag. The controller owns routes, compass range, shortcut mutes, replay and close. The class picker owns preview, selection, confirmation and cancellation. |

| Species | Identifying detail |
|---|---|
| Clover Knave | Short rasp and two settling body contacts |
| Orchard Guard | Low chest resonance and hard trim |
| Thornshot | High warning and a brief descending hiss |
| Briar Watch | Three dry brush contacts |
| Reed Hexer | Rising reed-like resonance and a breathy release |
| Brook Seer | Staggered glass partials |
| Scale Warden | Scrape and heavy plate tap |
| Bellscar Orc | Low double body response |
| Vale Wyrm | Long, low, noisy breath and upper rasp |
| Bell Thief | Bright contact and two close belt-bell strikes |

## Reproduction

Use UE 5.9 and the project helper. Avoid simultaneous cooks. Preserve the tour log before each new run. Use a writable private project Saved directory for media. On a sandboxed Mac this must be inside the app’s container. The local build outputs and media stay outside Git.

```sh
./Scripts/mac.sh build
./Scripts/mac.sh package
./Scripts/mac.sh tour -RenderOffScreen -GraphicsPreset=High
./Scripts/mac.sh tour -RenderOffScreen -DeterministicAudio -SoundCheck -MarketHour=11
./Scripts/mac.sh tour -RenderOffScreen -DeterministicAudio -SoundCheck -ValeWalk -ValeRoad -PlayerAudio -ValeSeed=5 -MarketHour=14 -UseFixedTimeStep -FPS=30
./Scripts/mac.sh tour -RenderOffScreen -NoSound -SoundCheck -AudioLab -UseFixedTimeStep -FPS=30
python3 Scripts/check_residents.py --wav
python3 Scripts/audio_trim.py --ffmpeg /path/to/ffmpeg
```

Add `-AudioTrace` for game frames, event indices, actor or contact serial, side, material, wetness, pan and renderer frame. `-MixProof` captures up to 240 seconds per map from the UE main submix as interleaved float32. Check the logged channel count, rate, save and overflow fields. `-MixFilm` with that flag captures viewport BGRA and prints the corresponding audio frame stamp. Use it separately from the screenshot and existing reel modes. The default reel PCM uses a separate frame-driven renderer.

For a control sweep, run the packaged executable outside tour mode with `-QuickPlay -MixProof -MixExercise`. Repeat with `-AudioReload` and the same private user directory. `Scripts/audio_measure.py --exercise` checks silent windows, midpoints and alternating side probes against an adjacent log named `log`. The probe measures from submission to the main submix. Speaker and headphone latency are outside that measurement.

AudioLab prints two ten-minute theme mixes, four shorter parts per theme, Footing, Services, Interface, Combat, Weather and the short Burst overload fixture. These are renderer exports at 24 kHz signed 16-bit stereo. Main submix captures on the tested Mac use 48 kHz stereo. Use `python3 Scripts/audio_measure.py --ffmpeg /path/to/ffmpeg file.f32 file.pcm` for these formats. The optional analysis script needs NumPy and FFmpeg with the ebur128 filter. It reports loudness, true and sample peaks, per-channel RMS, mono change, near-ceiling counts, silent runs and maximum first differences. Intentional rests can produce long quiet runs. Compare any discontinuity with the cue log. Use uncaptured real-time runs for frame cost.

### Additional packaged checks

Use the development tour in a disposable session. Preserve the output between commands.

```sh
./Scripts/mac.sh tour -RenderOffScreen -UseFixedTimeStep -FPS=30 -DeterministicAudio -MixProof -AudioTrace -WaylightWalk -AudioOutcomes -MarketHour=15
./Scripts/mac.sh tour -RenderOffScreen -UseFixedTimeStep -FPS=30 -DeterministicAudio -MixProof -AudioTrace -ResidentsWalk -AudioReadings -MarketHour=11
./Scripts/mac.sh tour -RenderOffScreen -UseFixedTimeStep -FPS=30 -DeterministicAudio -MixProof -AudioTrace -PearWalk -InterruptRound -MarketHour=17.69
```

The Waylight extension follows the second trail to its endpoint, verifies a failed attempt to drink at full mana, then uses an isolated inventory to exercise bread, depletion and the teacher’s free restore. The reading extension waits for each ordinary line and auditions that resident’s contextual take in place. It uses the same cooked sound, subtitle text, mouth animation and mix gain as a conversation. It leaves the story conditions alone. Verify the ordinary night branch separately with `-ResidentsWalk -MarketHour=21`. The interrupted delivery exercises Rowan’s Delivered key and the actual handover.

Use the fixed-step player study at 30 and 60 fps to compare `PLAYER_MARK` serials and sides to step events. A pose diagnostic can follow submission by one frame. The booted pace trace samples once every five frames. For performance use ordinary real time with recording and forced time steps disabled. The den logic stress test runs many seconds of enemy simulation in a single game tick. Check overflow counters separately from a normal encounter.

### Comparing game time and recorded time

UE 5.9's non-realtime mixer reads the initial application delta before the first fixed game tick. In an early build a 60 Hz deterministic capture advanced by 33.3 ms per game frame. The Development game module now uses the capture's explicit `-FPS` when `-PristonTour -DeterministicAudio -UseFixedTimeStep -MixProof` are all set. It logs `MIX_CLOCK` and leaves normal play and editor timing unchanged. Check elapsed source frames divided by 24,000 against elapsed game frames divided by the simulation rate, within a mixer block or two. Run the test in both regions. A ratio near two indicates an invalid recording.

For an independent 60 Hz picture and audio check, record the frame-driven study with the command below. Verify 3,780 pictures and 400 stereo sample frames per picture for a 63-second study at 24 kHz. This test runs without the device. Use ordinary real-time playback to test the live mixer.

```sh
PRISTON_TOUR_SIZE=1280x720 ./Scripts/mac.sh tour -RenderOffScreen -ValeWalk -ValeSeed=44 -MarketHour=14 -PlayerStudy -PlayerFilm -UseFixedTimeStep -FPS=60 -NoSound -AudioTrace
```


### Bursts, contacts and timing

The game-thread history has independent world and reel readers. A simulation can run many substeps in one frame. Entries older than 250 ms of encounter progression expire. One update counts at most 100 ms towards that age to protect a single slow frame. The trace distinguishes expired history and an actual full ring. In the accelerated den test, the last restock alone advances more than 100 seconds without presentation. Do not treat its expired trials as a real-time fight. In ordinary play investigate any `MIX_JOURNAL` entry.

The mailbox filters zero-gain requests before enqueueing. A repeated route indication or the same actor's identical warning, incoming strike, wind-up, cancellation, retreat, fall or loot request can share a pending entry within one game frame. Different attackers keep separate entries. Player releases, impacts and foot plants never merge here. A separate 200 ms reward window limits dense pickup acknowledgements. Only the first stage affects the queued count. `-NoSound` bypasses the queue and leaves the encounter and calendar active.

| Trace | Interpretation |
|---|---|
| `MIX_CONTACT` | Region, model availability, shortcut mute, look, previous and current serials, final side, speed and frame. Compare with the following step events. |
| `MIX_REACTION` | The hour, role and remaining chime reaction time after the authoritative event. Compare roles 4 and 10 with the bell's game frame, including with `-NoSound`. |
| `MIX_STATS` | Issued and read count admitted events. Silent, combined and bypassed count requests filtered before admission. Grouped counts reward grouping in synthesis. Culled counts rate-limited interface feedback. Queue loss and synthesis loss sum to dropped. |
| `MIX_BURST` | The offline regression submits 146 requests to the actual mailbox, including 71 inaudible movements and repeated actions. It verifies individual warnings and incoming contacts for five distinct attackers and tests consecutive hits and foot plants separately. |

The interruption capture waits for the final class selection tail before exit, then rechecks class, picker and hit count. To repeat the checks, use a writable test profile. Save each log before the next run.

```sh
./Scripts/mac.sh tour -RenderOffScreen -SoundCheck -AudioLab -NoSound -UseFixedTimeStep -FPS=30
./Scripts/mac.sh tour -RenderOffScreen -ValeWalk -ValeSeed=44 -MarketHour=14 -PlayerInterrupt -UseFixedTimeStep -FPS=60 -AudioTrace -DeterministicAudio -MixProof
./Scripts/mac.sh tour -RenderOffScreen -BaseCast -ValeWalk -ValeRoad -ValeSeed=5 -MarketHour=14 -UseFixedTimeStep -FPS=30 -AudioTrace -DeterministicAudio -MixProof
```

### Paused inventory

Opening the bag stops the world sound clock. The game sends an inventory or route action once to the component that is still running. While paused, it compensates for the difference in scene and interface component volume. These sounds keep the Effects and Master faders and quiet dynamics. Tab changes and menu confirmations use Interface and Master. The world stream takes over for actions after resume. The two components share no backlog of gear changes.

With `-AudioTrace -MixProof`, inspect `MIX_EVENT` for the action. For an inventory event, `menu=1` identifies the running component during pause. The source counter `frame` is in 24 kHz stereo frames on that component. `output` is the number of stereo frames received by the main submix capture just before the request. Use the rate logged by `MIX_END`. A stamp of −1 means the main counter was unavailable or the event was outside the inventory trace. These clocks measure software timing. The device still has to play the buffer.

`-AudioLab` runs the paused renderer with 11 action cues, tab and confirm. Each `MIX_PAUSED` row records five peak absolute sample values. Master mute and the cue's own mute produce zero. Muting the other group preserves full output. The half-gain result is within one 16-bit unit after doubling. For a live check, launch with `-AtlasCheck -AtlasJourney -AudioTrace -MixProof -MarketHour=14 -ValeSeed=44` and an isolated user directory. The outfit changes use kinds 3, 4 and 5 in order. Check that each produces its own transient before resume.

### Shelter, snow and close approaches

Both regions use the camera right vector and traveller position. Within 180 cm of a continuous point or water source, the stereo difference approaches zero with distance. Crossing the centre or passing over the brook therefore keeps the left and right gains continuous. Beyond that distance each layer retains its own stereo width. The three fire sources use the camp positions in Windbell.h.

The Vale mixer follows the same generated roof as the weather and traveller’s foot contacts. The rain outside stays audible under the canvas at a lower level, and the sheltered floor is dry. The renderer smooths changes of exposure in samples. Falling snow has a soft wind-driven texture made from the local filtered noise and droplet envelopes. It runs through Environment and fades indoors. Snowfall takes precedence when both precipitation inputs are nonzero. Settled snow still determines the footstep surface independently.

In a packaged Development run, pass `-SoundCheck -AudioLab -NoSound` to the tour. The lab advances a private calendar through 384 half-hour samples. It checks both channels against actual rain, falling snow and clear intervals and exercises a separate mixed front. The live game clock is untouched. `MIX_CANOPY` covers a 45 by 37 grid around the refuge. `MIX_ORBIT` checks the fountain and each camp at 72 yaw angles and with the listener one centimetre either side of centre. `MIX_CROSSING` checks channel order at the brook and the three separate interiors.

| Source export | Audition |
|---|---|
| `Priston-Eaves.pcm` | Twenty-four seconds with music muted. Rain outside, under the roof and outside again. Repeat with snowfall. Each interval is four seconds. |
| `Priston-Powder.pcm` | Only the snow layer at the square and by the brook, four seconds apiece. |
| `Priston-Camps.pcm` | Three isolated eight-second passes across the actual campfire positions. Approach from one side and leave on the other. |

These are stereo 24 kHz signed 16-bit renderer exports. Gameplay recordings use the main submix and include scene gain, speech and the rest of the active game.
