# Working on Sunwell Market

## Toolchain

Use the Epic Games Launcher build of UE 5.9. Launch Xcode once to finish setup. In a shell, select full Xcode for this session and confirm the Metal compiler is available.

```sh
export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
xcodebuild -checkFirstLaunchStatus
xcrun metal --version
```

If the compiler is missing, use `xcodebuild -downloadComponent MetalToolchain`. Install Git LFS before cloning. The build script defaults to the Launcher installation in `/Users/Shared/Epic Games/UE_5.9`. Commands below run from the project root.

## Edit the town

1. Run `./Scripts/mac.sh build` with the editor closed, then `./Scripts/mac.sh editor`.
2. Open MarketSquare. The editor script starts the local MCP listener. Verify the connection with a read-only current-level query. The expected response is `/Game/Maps/MarketSquare`.
3. Use BP_Mira for the name, greeting, clothing colors and interaction radius. BP_Traveler controls the player palette. BP_Sunwell holds the town seed, wood and water colors, and ambient volume. Start a fresh play session after editing these defaults.
4. Save, check the changed files and commit the source and affected assets together. Avoid concurrent edits to a Blueprint or map.

MarketSquare.cpp assembles the town, lighting groups and collision. MarketStreets.cpp lays out the blocks and street furniture. MarketArchitecture.cpp places the Blender houses, fits the illuminated panes and trade signs, and builds the walls and towers. MarketQuays.cpp builds the canal, walkable bridges and pottery interior. The pottery roof is attached to the shop sign. Both hide when the local player approaches the doorway and return when the player leaves. Each building has a separate mesh for visibility culling. Facets.h projects centimetre-scale coordinates onto weathered surfaces. TownFigure.cpp animates the temporary cast. MarketPlay.cpp handles local Enhanced Input, navigation and interaction requests. MarketHUD.cpp draws the prompts and dialogue. The guide's range check belongs to the character. A future networked version will need server validation, replication and client testing.

The level, eight static meshes, eight materials, four textures and four Blueprints use Git LFS when versioned. A clean source-only checkout generates them automatically on the first build. Keep the resulting files while working on the town. The helper `./Scripts/mac.sh generate` is for rebuilding the initial asset setup in a recovery branch. It can change defaults and resave the level. Preserve work first and check for `PRISTON_MARKET_SAVED` in the editor log. Use Git to recover exact versions of edited assets.

### Blender buildings and vegetation

Run `./Scripts/mac.sh model` to regenerate the working files in `Saved/Blender`. Copy any manual edits elsewhere first. The generator overwrites the editable full-detail `.blend` files, FBX exports and textures. Authoring dimensions use centimetres. Blender stores metres, with FBX conversion on export.

- `Scripts/sun_gate.py` and `Scripts/cathedral.py` create Sun Gate (13.12 m wide, 13.57 m high) and the Cathedral of the Tides (19.16 m wide, 21.82 m high). Both are exterior landmarks.
- `Scripts/craft_models.py` creates Guildhall, Weaver, Malthouse, CountingHouse, Dyers and KilnRoof. Each has a full mesh and two simpler versions named `_LOD1` and `_LOD2`. The middle distance uses one face per tile. The far roof uses continuous slopes. Keep the window recesses aligned with the panes in `FMarketBuilder::House` so the evening lights stay behind the leadwork. Check the dormers and side windows too.
- `Scripts/blender_parts.py` handles shared geometry and export. The craft models project their UVs along each face's longest edge into four padded regions for oak, limestone, plaster and tile.
- `Scripts/craft_maps.py` creates four linear TGA maps. The 2048 × 2048 `T_CraftDetail` stores tangent normal X and Y in red and green, colour variation in blue and roughness in alpha. `M_Craft` combines the texture with vertex colour. The 1024 × 1024 `T_LeafSpray` uses an alpha mask for a twig with leaves. `MarketStreets.cpp` grows the trunk and branches from a seed and arranges the leaf clusters around their tips. `M_Leaves` draws both sides.

BP_Sunwell references the models and materials. The first import embeds each model's distance levels in a single static mesh. To apply later changes, reimport the affected mesh, its two lower levels where applicable and any changed textures in Unreal. Check vertex colours, normals, scale and roof coverage at all distances. Collision uses separate shapes in C++ so individual tiles and timbers stay out of the navigation mesh.

To upgrade a previously generated source-only town from versions 0.1.0 through 0.1.4, save the assets and close the editor before running `./Scripts/mac.sh town`. This compiles the editor target, imports missing art, updates M_Sunwell and BP_Sunwell and resizes the navigation bounds. It leaves existing mesh and texture files in place. LFS checkouts of 0.1.5 already contain these changes.

## Streets and weather

`MarketRoutes.h` holds the street plan in centimetres. The signed distance to the edge is negative on the road. Use this function for the edge stones, lamp placement and clearance tests. Keep the towpaths and the ends of the bridge decks free. `MarketHills.cpp` samples a continuous ring of ridges beyond the walls, with snow by height and slope.

`MarketWeather.cpp` shares dynamic material instances between the town meshes. Its weather vector contains rain intensity, residual wetness and wind strength. The second vector holds daylight, twilight and solar altitude. The moving streams, impact rings and pennants update at 45 Hz. The material animates the canal, clouds, raindrops, puddles and foliage. Screen space reflections add highlights from visible objects and lights.

- `T_Current` stores slope in RG, refracted light patterns in B and the cloud field in A. `T_Sett` stores weathered cobble relief in RG, value in B and the pooled water mask in A. Both use 1024 × 1024 linear samples.
- After backing up any manual material work, use `./Scripts/mac.sh weather` with the editor closed to rebuild the seven generated weather and craft graphs. The command also performs the town upgrade. Regenerate and reimport textures separately when editing the maps.
- BP_Sunwell exposes **Automatic Showers**. The initial clear period lasts 140 seconds, then 84 seconds of rain alternate with 210 seconds of fair weather. R toggles the current target and starts a new interval. Automatic changes are suspended during tours. `-MarketRain` starts a development session in rain.
- `MarketSound.cpp` crossfades the bird and shower layers. The local pottery cutaway masks raindrops in the shop and reduces the rain volume.

## Lighting

The sky light captures the clear atmosphere once, before the visible cloud dome appears. Keep that dome out of reflection captures so the sky light can reach shaded walls in the packaged build. The editor viewport shows the daytime layout. Start play to run the clock. BP_Sunwell exposes **Starting Hour** and **Cycle Minutes** under Town → Lighting. The defaults start each session at 15:00 and advance an hour per real minute. The development build maps **N** to a three-second advance to the next preview time, including across midnight.

`MarketLighting.cpp` drives the existing movable sun, a second directional light for the moon and the tint of the cached skylight. The directional lights cast shadows. Local lights have short ranges and no shadow maps. One warm light stays on inside the shop during daylight. The height fog starts beyond the immediate play area and takes its colour from the time of day. Torch flames share one dynamic section updated at 30 Hz while lit. Each light has its own phase. Passing showers also bring up the street lights at reduced intensity. The original vertex colors in `M_Sunwell` feed the base color and multiply the **Radiance** parameter for emissive sections. The brightness values assume the project's fixed exposure.

The helper `./Scripts/mac.sh lighting` only upgrades the original material graph.

## Verify a change

```sh
git lfs fsck
./Scripts/mac.sh build
./Scripts/mac.sh package
./Scripts/mac.sh tour
./Scripts/mac.sh tour -MarketHour=22
./Scripts/mac.sh tour -MarketRain
./Scripts/mac.sh screenshots -MarketCycle -TownViews
```

The second tour starts at night and the third in daytime rain. The cycle test starts at 15:00 and presses R twice to check the shower and its drying period. It then presses N four times, checks lamp states and torch flicker, and samples the wind. Seven captures cover the sequence. The optional TownViews pass adds seventeen inspection angles and clicks into and out of the pottery shop to check the sign and roof. Every tour checks the street posts against the road edges and verifies that each new model is placed, uses the craft material and contains all three detail levels. It also validates the scale of the two landmarks, tests a direct crossing on each bridge and checks paths to six destinations. Use the three tours without screenshots for frame timings.

The package command stages a Development build, verifies the Apple Silicon slice, signature and game archives, and copies the signed bundle to Builds/Mac. The export command repeats the copy using the latest successful stage.

The tour runs the packaged game with a 2560 × 1440 window and VSync off. After a four-second warmup, it supplies input events with a test cursor, checks a detour around the fountain, turns and zooms the camera, tests W and D while stationary, tilts and turns with A and S during a second route, approaches Mira and clicks Close. Look for `PristonTour PASS` in Saved/Logs/tour.log. Compare the mean and 95th percentile frame times with the 16.67 ms budget for 60 FPS. Run `./Scripts/mac.sh screenshots` separately for visual review. Screenshot readback can distort timing.

For a manual check, double-click the app with the editor closed, walk along building walls, rotate near a stall, try Shift and test the trackpad. Click the guide's label, orbit while approaching and close dialogue with Escape. Walk inside the shop, step back into the square and check that the roof returns. No account or server is required.

### Market performance

These samples used the packaged Apple Silicon Development app on an M5 Max. Each row represents a single walk with one game instance at a verified 2560 × 1440, with VSync and capture off. Frame times cover the route around the fountain and the approach to Mira. They exclude startup and the architectural inspection views.

| Version | Start | Mean frame | 95th percentile | Mean FPS |
| --- | --- | --- | --- | --- |
| 0.1.3 | 15:00 | 8.33 ms | 8.52 ms | 120.0 |
| 0.1.3 | 22:00 | 10.03 ms | 10.35 ms | 99.7 |
| 0.1.4 | 15:00 | 8.33 ms | 8.50 ms | 120.0 |
| 0.1.4 | 22:00 | 8.44 ms | 8.58 ms | 118.5 |
| 0.1.5 | 15:00 clear | 8.33 ms | 8.43 ms | 120.0 |
| 0.1.5 | 15:00 rain | 8.33 ms | 8.43 ms | 120.0 |
| 0.1.5 | 22:00 clear | 8.33 ms | 8.43 ms | 120.0 |

All three 0.1.5 runs reached the same 120 FPS cadence, with 784 measured frames per run. The measurements show that these routes met the 16.67 ms budget at the 95th percentile. They do not measure performance with a crowd or the maximum rate the GPU can sustain. Repeat the tests for a populated square when multiplayer is available.

The separate 0.1.5 capture run checked 52 lamp and torch posts, all three bridge crossings and all five house designs at three levels of detail. The sampled torch intensity ranged from 69,800 to 79,682 around a nominal 75,200. Rain stopped before the pavement dried, and all 27 images were 2560 × 1440.
