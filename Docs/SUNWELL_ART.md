# Sunwell environment

## What owns each view

The level and BP_Sunwell supply the shell and existing asset references. The runtime town builders place the meshes and make the rest of the city. No level or Blueprint resave is needed for this art pass. Keep a single writer for binary assets. Never save stale packages over an import.

| Place | Editable source and handoff |
| --- | --- |
| Sun & Bell | `craft_models.py` and `sunwell_joinery.py` produce SM_SunBell. The front faces Blender −Y. In `MarketArchitecture.cpp`, House maps this to local −X, then adds lettering, lights, panes, chimney anchors and CellarRack. Keep the arch and gallery clear of the threshold. |
| Old Town and workshop rows | The same Blender scripts produce SM_Guildhall, SM_Weaver, SM_Malthouse, SM_CountingHouse and SM_Dyers. Preserve the order in House. `MarketLake.cpp` draws the painted lakeside family separately. The development survey records each placement without sampling the placement RNG. |
| Market | `MarketSquare.cpp`, `MarketStreets.cpp`, `Smithy.cpp` and `MarketQuays.cpp` own the fountain, stalls, workstations and potter's shop. SM_KilnRoof switches with the street cutaway. |
| Bank, university and inn | `MarketInteriors.cpp` furnishes all three walkable rooms. Keep the tags, return positions and floor origins in `MarketPlaces.h` aligned. These rooms have their own camera and weather behaviour. |
| Cathedral and belfry | `cathedral.py` remains the source for the original static nave. `MarketArchitecture.cpp` adds the front crest, clerestory, rear supports, chapter ring details and lights. Preserve the moving hands and pennant anchors. |
| Sun Gate and Orchard Ward | `sun_gate.py` remains the source for the underlying model. `MarketGate.cpp` owns the gate and moving leaves. `MarketStreets.cpp` owns planted beds, market fittings and the west cart. |
| Civic Square and college | `MarketCivic.cpp` and `MarketUniversity.cpp` build the four civic façades, college wings, quadrangle, emblems and reading desks. |
| Canal, Upper River and Starwater | `MarketQuays.cpp`, `MarketMill.cpp` and `MarketPortal.cpp` own the crossings, parapets, mill workings and portal setting. Do not bake moving rims or seal geometry into the pavement. |
| Water and skyline | SM_FishingSkiff comes from the Blender kit. `MarketLake.cpp` owns shore, piers, boats and outer houses. `MarketHills.cpp` and `MarketMeadow.cpp` build ridges, woodland and ground cover. `MarketWeather.cpp` and `MarketLighting.cpp` govern cloth, weather and the outdoor daylight fill. |

## Keep the editable originals

The production Mac uses `~/Documents/PristonArt/Sunwell`. Resolve the home directory on the authoring machine. This folder is separate from the checkout. Keep a backup before editing. The generators in Scripts and the imported Unreal assets are the portable project inputs.

| Folder | Contents |
| --- | --- |
| Archive/Models and Archive/Blender | Pre-redesign copies of Saved/Lane/Models and Saved/Blender. The old installed inn had 119,884 triangles at LOD0, matching the Lane export. The alternate Blender export had 68,592. The legacy FBX import label alone was misleading. |
| Masters | Eight named, editable .blend models with grouped parts, unapplied bevels, linear Pigment and an integer surface per part. No external image is required for the pigment previews. The SUNWELL_MASTERS marker prevents direct regeneration here. |
| Exports | Approved FBX files, three per model. Retain this set when revising one object. |
| Materials | SunwellSurface.sbs and its three rendered fields, Planished.blend with packed tangent bake, and the four exported TGAs. |
| Proofs | Neutral Cycles turnarounds. Check the actual Unreal lights and weather before accepting an edit. |

## Reimport in a disposable project copy

Start from a complete copy of this revision including LFS content. Use a clean scratch Saved directory with no working art. Run from that copy's root with its editor closed. Never point a generator at the master directories. Keep the old installed assets until both reimport and the packaged game have passed.

```bash
ART="$HOME/Documents/PristonArt/Sunwell"
B="/Applications/Blender.app/Contents/MacOS/Blender"
D="/Applications/Adobe Substance 3D Designer/Adobe Substance 3D Designer.app/Contents/MacOS"
MODELS="$PWD/Saved/Lane/Models"
MAPS="$PWD/Saved/Blender"
mkdir -p "$MODELS" "$MAPS"
cp "$ART/Exports/"*.fbx "$MODELS/"
cp "$ART/Materials/"T_Bell*.tga "$MAPS/"
```

For a local close-up edit, duplicate the master set, edit the copies and pass the copy's path below. Keep the original mesh origins, surface indices, metre scale, Pigment point colours and bevel modifiers. Apply object scale. The exporter projects the Craft UV channel again and exports only parts with a surface property. It writes a new LOD0 FBX in scratch. Leave off `--only SunBell` to export all eight close meshes. If the silhouette changes, carry it through the lower levels in the generator before importing.

```bash
"$B" -b --factory-startup --disable-autoexec --python-exit-code 1 \
  -P Scripts/craft_models.py -- "$MODELS" --from-masters "$ART/Masters" --only SunBell
```

To regenerate the full kit and texture sources from code instead, use **fresh** scratch folders. This path replaces all three levels and writes new .blend files. The joinery and skiff variants have hand-selected detail levels. Inspect the shoulders, the bell roof and the distance silhouette. For an edited Designer graph, render its named outputs directly in Designer and skip the graph generator.

```bash
for script in craft_models craft_maps alpine_maps; do
    dest="$MAPS"
    if [[ "$script" == craft_models ]]; then dest="$MODELS"; fi
    "$B" -b --factory-startup --disable-autoexec --python-exit-code 1 \
      -P "Scripts/$script.py" -- "$dest" || exit 1
done
python3 Scripts/sunwell_substance.py "$PWD/Saved/Designer" "$D"
"$B" -b --factory-startup --disable-autoexec --python-exit-code 1 \
  -P Scripts/sunwell_surfaces.py -- "$MAPS" "$PWD/Saved/Designer"
"$B" -b --factory-startup --disable-autoexec --python-exit-code 1 \
  -P Scripts/proof_sunwell.py -- "$PWD/Saved/ReviewRenders" "$MODELS/"*.blend
```

Designer renders 1024² scalar fields named Scale, Oxide and Lichen. Blender bakes relief in tangent space on a plane and negates the V slope once for the top-down packed maps. The fields modulate the project's original seeded maps. Use linear masks with sRGB off. Red and green hold slopes, blue holds surface value or caustics, and alpha holds roughness or spatial variation. T_BellJoinery is a 2048² atlas of oak, stone, plaster and roof surfaces. Craft UVs stay within the quadrant gutters, with the grain along the longest edge. T_BellRender adds limewash and foot staining, T_BellPaving adds sett relief and T_BellWater carries waves, caustics and large-scale variation. Keep T_Sett, T_Current and the original source textures intact for other consumers.

```bash
./Scripts/mac.sh build
./Scripts/mac.sh sunwell-craft -ModelContextProtocolPort=8195
./Scripts/mac.sh sunwell-surfaces -ModelContextProtocolPort=8195
./Scripts/mac.sh package
./Scripts/mac.sh tour -RenderOffScreen -NoSound -GraphicsPreset=High -MarketHour=15
```

Use the craft command with `-InnOnly` if only that mesh changed. Import via the helper, since generic static mesh reimport can follow a stale source path. `Scripts/build_market.py` checks the bounds against the installed meshes, copies all levels and keeps the existing slots. Check the three decreasing vertex counts in the log and screen sizes 1.0, 0.40 and 0.16. The surface command refreshes the four masks and rebuilds M_Craft, M_River and M_Cobbles. Review the exact binary diff. Do not copy working packages, stale maps, other assets or editor caches back. Keep the editor and build jobs serialised for the same project.

## Reproduce the review

Use the packaged walks in [DEVELOPMENT.md](DEVELOPMENT.md). These additional switches are development-only. Run one selector per process. Archive images between commands, including between changes to hour, weather or graphics preset.

```bash
./Scripts/mac.sh screenshots -RenderOffScreen -NoSound -GraphicsPreset=High -LaneViews -MarketHour=9 -RoomWalk
PRISTON_TOUR_SIZE=1600x900 ./Scripts/mac.sh screenshots -RenderOffScreen -NoSound -GraphicsPreset=High -TownViews -DistrictSurvey -MarketHour=15 -UseFixedTimeStep -FPS=24
PRISTON_TOUR_SIZE=768x432 ./Scripts/mac.sh screenshots -RenderOffScreen -NoSound -GraphicsPreset=High -TownViews -DistrictSurvey -PlotSurvey -MarketHour=15 -UseFixedTimeStep -FPS=24
PRISTON_TOUR_SIZE=864x486 ./Scripts/mac.sh screenshots -RenderOffScreen -NoSound -GraphicsPreset=High -TownViews -DistrictSurvey -PlotSurvey -ApproachSurvey -MarketHour=16 -UseFixedTimeStep -FPS=16
```

The lot number follows placement order. A faces the street and B looks back across the roof. Compare by position if the plan changes. Additional close approaches cover both sides of each bridge and views obscured by roofs. For a repeatable comparison, keep the player, preset, hour, speed and actual viewport identical. Check the tour log and actual PNG dimensions.

Time separately. Use AC power, disable other active renders where practical, and repeat each command. The default helper viewport is 2560 × 1440. Verify that the log reports High at 100 percent and `captures=0`.

```bash
./Scripts/mac.sh tour -RenderOffScreen -NoSound -GraphicsPreset=High -SunwellBench -MarketHour=15
./Scripts/mac.sh tour -RenderOffScreen -NoSound -GraphicsPreset=High -SunwellBench -MarketHour=15 -RoomWalk -BankWalk
./Scripts/mac.sh tour -RenderOffScreen -NoSound -GraphicsPreset=High -SunwellBench -MarketHour=15 -CollegeWalk
./Scripts/mac.sh tour -RenderOffScreen -NoSound -GraphicsPreset=High -SunwellBench -MarketHour=22 -MarketRain -MillWalk
```

Read the standard market sample from PristonTour PASS. Read additional sections from SunwellTime in Saved/Logs/tour.log before starting another test. The room command holds each interior for five seconds. The camera, HUD and render load remain live. Render thread time includes waits. A zero RHI counter on Metal does not establish the number of draws. Compare 95th-percentile frame time with 16.67 ms as well as mean FPS.
