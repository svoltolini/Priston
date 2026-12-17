# Sunwell resident production record

| Resident | Baseline | Rig | Work | Routine | Speech | Detailed | Portable |
|---|---|---|---|---|---|---|---|
| Mira | captured | imported | authored | packaged | heard | day + night | day + night |
| Rowan | captured | imported | authored | packaged | heard | day + night | day + night |
| Elsbet | new | imported | authored | packaged | heard | day + night | day + night |
| Oswin | captured | imported | authored | packaged | heard | day + night | day + night |
| Aldren | captured | imported | authored | packaged | heard | day + night | day + night |
| Tobin | captured | imported | authored | packaged | heard | day + night | day + night |
| Anselm | captured | imported | authored | packaged | heard | day + night | day + night |
| Silvan | captured | imported | authored | packaged | heard | day + night | day + night |
| Reto | captured | imported | authored | packaged | heard | day + night | day + night |
| Lukas | captured | imported | authored | packaged | heard | day + night | day + night |
| Ulrich | new | imported | authored | packaged | heard | day + night | day + night |
| Matthias | new | imported | authored | packaged | heard | day + night | day + night |

## Pear delivery test record

Standalone development runs have verified the full street route, interruptions at five stages, safe replay, return and a morning pie. A second run walked the player into the path, checked that Rowan waited with the basket, moved the player aside, verified the retry and continued through two sunsets and two baking windows. The independent calendar run passed at one and 37 second steps, including eight natural midnights, four season changes, rain, snow, a short absence, a blocked absence and a fresh evening start.

The final Mac Development packages both passed the twelve daytime and nighttime visits, Waylight, outfit and forge, empty purse, rapid input and interrupted delivery checks at 2560 × 1440. Each delivery included five conversations and two intentionally long movement frames. Both underfunded and eligible actions were exercised. The detailed package also passed both HUD sizes, Low rain and Medium snow at 1280 × 720, muted dialogue, dusk and night services, and the four-season tour. The delivery checks covered a conversation across midnight, yielding to the visitor over two consecutive rounds, a pie in each baking window, and one offscreen handoff when leaving for Windbell during a validated carry. Twelve residents were present after returning.

The review folder identifies which app produced each result. The final arm64 build UUID is `62C2F26E-867C-31FE-A599-2AA58173E01D`. The original detailed walk and the revised day and night views use matching gameplay cameras. The base contact sheets came from the first corrected cook. Only the developer checks changed in the subsequent C++ snapshot.

A real frame hitch exposed a mistake in the previous test. The controller compared the distance Rowan had travelled with the duration of the new frame. The new guard uses the interval observed on the resident, with a separate floor check. The standalone stress run measured 22.95 cm loaded and 32.60 cm unloaded over 225 ms each. Both subsequent controller frames lasted about 33 ms. Neither required changing the movement rules.

## Where to look

Follow the live gold diamonds on the compass. Click a name or a body to reserve a conversation. A passer-by gets a glance. Escape cancels the walk or the conversation. A trader continues to serve from the same post in every period.

| Resident | Morning | Day | Evening | Night | Service |
|---|---|---|---|---|---|
| Mira | Steps towards the fountain tiles | Wave and indicate a direction | Looks towards the Sun & Bell | Greets arrivals at the fountain | Directions on a return visit |
| Rowan | Sorts the fruit | Turns a pear | Takes one basket to the board | Tidies the red stall | Conversation |
| Elsbet | Checks the pie after a delivery | Crimps a pastry | Meets Rowan | Prepares the next pastry | Conversation |
| Oswin | Checks the glaze | Turns the jug and feels the rim | Lowers the jug | Waits for the kiln | Conversation |
| Aldren | Paces beside the compass | Traces the star | Studies the seal | Lowers the instrument | Conversation |
| Tobin | Checks the pier | Coils line | Watches the lake | Secures the line | Conversation |
| Master Anselm | Reads a folio | Follows its star | Consults the page | Offers a quiet lesson | Waylight, practice and eligible restoration |
| Silvan | Checks stock | Lifts a vial | Turns it towards the light | Examines the threads | Three potions, sign shortcut |
| Reto | Fits a boot | Checks stitching | Lowers the boot | Checks the straps | Existing purchases and resale |
| Lukas | Inspects a clasp | Rubs the emblem | Checks the finish | Tends the forge | Confirmed clasp upgrade |
| Ulrich | Checks a sack | Brushes flour from the apron | Visits the bread stall | Returns to the grain sacks | Conversation |
| Matthias | Visits the tower steps | Inspects the rope | Returns to the steps | Checks the rope at the porch | Conversation |

The morning begins as solar altitude crosses 0.04 upwards. Day starts at noon. Evening starts below 0.18 on the descending arc, with delivery due below 0.04. Late night starts at 21:30. Rain or snow keeps short walkers near their home stops. Matthias and Tobin react to the same chime that the town mix plays. The tour clock and the saved climate keep their original rules.

## Continuity

A non-serialised midnight counter belongs to the calendar. Changing the season never changes that counter. A new session starting at night has no historical basket or pie. Landing after the descending threshold, even at 22:00 via **N**, can start one trip for the destination day. Landing after midnight and before daylight skips the unobserved evening. A trip already in progress waits through conversation until the player leaves. If a handoff runs past midnight the pie can still appear that morning. No backlog is queued. The visitor holds only the selected resident. An interrupted trip keeps its own destination, owner and stage. Only the offer can record a handoff. A successful delivery schedules the pie for the next morning, clearing at noon.

Windbell keeps session data without level references. A brief absence restores Rowan's last position during a round. After 28 seconds away or a midnight crossing, a validated unblocked carry can finish offscreen. An unstarted, blocked or unvalidated delivery cannot earn a pie. The return walk remains visible when in town.

## Sources and rebuild

Keep the supplied vendor folder and all working art outside version control. Use a separate, backed-up scratch copy and an empty Content/Residents for reimport. Run the Designer command from the project root with the installed Designer executable directory as the second argument. Save the resulting graph and Blender masters before repeating the generators.

```sh
WORK="$PWD/Saved/Residents/Workshop"
python3 Scripts/sunwell_substance.py "$WORK/Design" "/Applications/Adobe Substance 3D Designer/Adobe Substance 3D Designer.app/Contents/MacOS"
/Applications/Blender.app/Contents/MacOS/Blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P "$PWD/Scripts/resident_models.py" -- "$WORK"
./Scripts/mac.sh build
PRISTON_MODELS="$WORK" ./Scripts/mac.sh residents
python3 Scripts/check_residents.py
```

Use the existing offline Kokoro environment. Supply individual keys such as `Elsbet_Night` or `Rowan_Delivered` to make_voices.py after the model directory. A resident name selects all their lines. Audition the selected WAVs first. Then run `PRISTON_VOICES="Elsbet_Night Rowan_Delivered" ./Scripts/mac.sh voices`. The matching keys select only those SoundWaves. With the full reviewed set in Saved/Voice/en_GB, run `python Scripts/resident_speech.py` in the voice environment to regenerate the jaw curves. Run `python3 Scripts/check_residents.py --wav` before cooking.

### Cooked animation compatibility

All twelve `Content/Residents/A_*.uasset` files were resaved with `/Engine/Animation/DefaultAnimBoneCompressionSettings` and `/Engine/Animation/DefaultAnimCurveCompressionSettings`. The initial importer took the editor’s ACL defaults, which caused a packaged startup crash in `UAnimCurveCompressionSettings::GetCodec`. The updated importer explicitly selects the Engine assets to support the stripped game target with the unchanged project descriptor. An old working copy taken before 00:04:30 GMT on 16 December may still contain the original clips. Check with `python3 Scripts/check_residents.py`. Compare the actual cooked container directory with `LC_ALL=C strings Priston-Mac.utoc > listing.txt` and pass `--base listing.txt` or `--detailed listing.txt` to that same check.

The ten optional presets remain local. Mira and Elsbet always load their original skeletal meshes. The other ten use original skeletal models in a base package. Missing or incompatible assets fall back to the next available representation. The lowest procedural fallback is for recovery.

## Repeating the delivery tests

Run `./Scripts/resident_tests.sh base`, `./Scripts/resident_tests.sh detailed` or `./Scripts/resident_tests.sh timing` on the corresponding current Builds/Mac package for an archived log per tour. To collect individual screenshots use the packaged helper directly. Each invocation overwrites the last log for the same subcommand. Archive the log and screenshots before continuing. An accelerated check runs inside each pear tour. It combines the existing live calendar with simulated arrival events. The street test then exercises real navigation. It advances to the next morning only after Rowan has returned to work.

```sh
./Scripts/mac.sh screenshots -RenderOffScreen -DeterministicAudio -MarketHour=17.69 -PearWalk
./Scripts/mac.sh screenshots -RenderOffScreen -DeterministicAudio -MarketHour=17.69 -PearWalk -InterruptRound
./Scripts/mac.sh tour -RenderOffScreen -DeterministicAudio -MarketHour=17.69 -PearWalk -BlockRound -RepeatRound
./Scripts/mac.sh tour -RenderOffScreen -DeterministicAudio -MarketHour=17.69 -PearWalk -InterruptRound -MidnightRound
./Scripts/mac.sh tour -RenderOffScreen -DeterministicAudio -MarketHour=17.25 -ValeWalk -ValeRoad -PearTravel
```

`-ResidentFilm` records a developer viewport sequence when combined with `tour -UseFixedTimeStep -FPS=30 -DeterministicAudio` and either `-PearWalk` or `-ResidentsWalk`. Use a separate saved directory suffix per run. Put SunwellPeople.bgra, SunwellPeople.pcm and the matching tour log named `log` in a private folder. Run `python Scripts/resident_reel.py FOLDER FFMPEG 1280x720 OUTPUT.mp4` with the capture resolution. The audio bed is rendered offline by the project sound code. Speech uses the source recordings and the game's cue log. The review mix is independent of device output. The observation camera exists only in the test. The cast tour stages the visitor near each post. The pear tour uses player navigation from the fountain.

### Access and motion probes

The following checks are development-only. The access probe stages the visitor on projected street positions and creates a transient collision screen that cannot affect navigation. It checks both sides of a stall, switching and cancelling, a blocked portrait, a wall and a different floor. It tests remote, wrong and repeated actions. It fills the three potion rows and verifies the responses when the visitor has an empty purse, still owns a bottle or qualifies for restoration. It also checks two social relationships. The cadence check changes the world time scale for a single frame in each direction to create a long interval during normal character movement.

```sh
./Scripts/mac.sh tour -RenderOffScreen -DeterministicAudio -PearWalk -ResidentAccess -MarketHour=15
./Scripts/mac.sh tour -RenderOffScreen -DeterministicAudio -UseFixedTimeStep -FPS=30 -PearWalk -IntervalProbe -InterruptRound -MarketHour=17.69
```

When filming the interrupted trip, start at `-MarketHour=17.64` with `-PearWalk -InterruptRound -ResidentFilm`. The film waits for Mira’s whole reading at the fountain, so the visitor needs a little more time to walk to the stall before the basket is lifted. The non-recording test uses 17.69. Keep both at 30 simulation frames per second. The default review mix plays each distinct line once per uninterrupted cue. For the version with immediate restarts, append `--include-replay` to the encoding command for the interrupted film. It restores the five one-second restarts that the same-key recorder combines. Each restart follows the test action and has no service or story effect.

## Animation limits

The original rigs have brow, lid, gaze, lip and jaw bones. Their speech motion uses the amplitude and spectral balance of each actual take at 25 samples per second. It follows pauses and vowel energy without identifying phonemes. Each of the ten vendor presets tested has a single mesh LOD, 354 bones, no morph targets and no jaw bone named `jaw`. They use upper-body, hand and head performance. Motion is layered over the compatible idle. The distance cycle in C++ drives the feet, including the shortened loaded stride. The original figures are stylised, with hand-built face shapes. The moving fingers and support hand are approximate. The miller's apron is a shaped panel without cloth simulation.
