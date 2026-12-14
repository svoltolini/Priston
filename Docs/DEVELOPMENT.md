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

MarketSquare.cpp assembles the town, lighting groups and collision. MarketStreets.cpp lays out the blocks and street furniture. MarketArchitecture.cpp builds the timber houses, walls and towers. MarketQuays.cpp builds the canal, walkable bridges and pottery interior. The shop roof is a separate section hidden near the entrance by the local player’s position. Each building has a separate mesh for visibility culling. Facets.h projects centimetre-scale coordinates onto weathered surfaces. TownFigure.cpp animates the temporary cast. MarketPlay.cpp handles local Enhanced Input, navigation and interaction requests. MarketHUD.cpp draws the prompts and dialogue. The guide's range check belongs to the character. A future networked version will need server validation, replication and client testing.

The level, two static meshes, material and four Blueprints use Git LFS when versioned. A clean source-only checkout generates them automatically on the first build. Keep the resulting files while working on the town. The helper `./Scripts/mac.sh generate` is for rebuilding the initial asset setup in a recovery branch. It can change defaults and resave the level. Preserve work first and check for `PRISTON_MARKET_SAVED` in the editor log. Use Git to recover exact versions of edited assets.

### Blender landmarks

Run `./Scripts/mac.sh model` to generate grouped, editable `Saved/Blender/SunGate.blend` and `Saved/Blender/Cathedral.blend` files and their `SM_*.fbx` exports. Keep manual edits in separate files. The generator overwrites these working files. The original sources are `Scripts/sun_gate.py` and `Scripts/cathedral.py`. They share geometry and export code in `Scripts/blender_parts.py`. Authoring dimensions use centimetres. The Blender scene uses metres, with the FBX conversion applied on export.

The gate is about 13.12 m wide and 13.57 m high. The cathedral is about 19.16 m wide and 21.82 m high. BP_Sunwell references both. Use the existing static mesh's Reimport command to apply new exports. Check scale, vertex colours, normals, collision and the approach view in-game before saving. MarketArchitecture.cpp places the meshes and provides separate collision boxes. The cathedral and gate are exterior landmarks. Building-level mesh sections allow Unreal to skip hidden geometry as the camera turns.

For a previously generated source-only 0.1.0 through 0.1.2 town, save your assets and close the editor before running `./Scripts/mac.sh town`. This compiles the editor target, imports missing landmarks, updates M_Sunwell and BP_Sunwell and expands the navigation bounds. LFS checkouts of 0.1.3 already contain these changes.

## Lighting

The editor viewport shows the daytime layout. Start play to run the clock. BP_Sunwell exposes **Starting Hour** and **Cycle Minutes** under Town → Lighting. The defaults start each session at 15:00 and advance an hour per real minute. The development build maps **N** to a three-second advance to the next preview time, including across midnight.

`MarketLighting.cpp` drives the existing movable sun, a second directional light for the moon and the tint of the cached skylight. The directional lights cast shadows. Local lights have short ranges and no shadow maps. One warm light stays on inside the shop during daylight. The height fog starts beyond the immediate play area and takes its colour from the time of day. The flame meshes share one dynamic section updated at 30 Hz while lit. The original vertex colors in `M_Sunwell` feed the base color and multiply the **Radiance** parameter for emissive sections. The brightness values assume the project's fixed exposure.

The helper `./Scripts/mac.sh lighting` only upgrades the original material graph.

## Verify a change

```sh
git lfs fsck
./Scripts/mac.sh build
./Scripts/mac.sh package
./Scripts/mac.sh tour
./Scripts/mac.sh tour -MarketHour=22
./Scripts/mac.sh screenshots -MarketCycle -TownViews
```

The second tour starts at night. The cycle test starts at 15:00, checks clock progression and lamp states, presses N four times, captures five views and runs the usual movement checks. The optional TownViews pass adds eight inspection angles and a click into the pottery shop to check roof visibility. The tour validates the scale of the two Blender landmarks, tests a direct crossing on each bridge and checks paths to six destinations. Use the two tours without screenshots for frame timings.

The package command stages a Development build, verifies the Apple Silicon slice, signature and game archives, and copies the signed bundle to Builds/Mac. The export command repeats the copy using the latest successful stage.

The tour runs the packaged game with a 2560 × 1440 window and VSync off. After a four-second warmup, it supplies input events with a test cursor, checks a detour around the fountain, turns and zooms the camera, tests W and D while stationary, tilts and turns with A and S during a second route, approaches Mira and clicks Close. Look for `PristonTour PASS` in Saved/Logs/tour.log. Compare the mean and 95th percentile frame times with the 16.67 ms budget for 60 FPS. Run `./Scripts/mac.sh screenshots` separately for visual review. Screenshot readback can distort timing.

For a manual check, double-click the app with the editor closed, walk along building walls, rotate near a stall, try Shift and test the trackpad. Click the guide's label, orbit while approaching and close dialogue with Escape. Walk inside the shop, step back into the square and check that the roof returns. No account or server is required.
