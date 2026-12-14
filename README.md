# Priston

Sunwell Market is the first playable area in an original free-to-play fantasy RPG. Circle the fountain, speak with Mira and follow the lanes past the Sun & Bell inn. Cross the canal to the Cathedral of the Tides, explore the pottery shop under its green roof or follow the clock tower south to Sun Gate. This build runs locally on Apple Silicon. Multiplayer and Windows are later [milestones](Docs/ROADMAP.md).

![Sunwell Market with Mira beside the fountain](Docs/Sunwell.png)

## Play on Mac

After packaging, double-click `Builds/Mac/Priston.app`. The app contains the game data and runs with the editor closed. This is a locally signed development build for playtesting.

| Control | Action |
| --- | --- |
| Click the paving | Follow a route around obstacles |
| A / D | Orbit left or right, including while following a click |
| W / S | Tilt toward an overhead view or back toward the horizon |
| Hold Shift | Walk instead of running |
| Hold the right mouse button and drag | Rotate and tilt the view |
| Scroll the mouse wheel or trackpad | Zoom |
| N | Advance through sunset, dark night, dawn and noon |
| R | Start or stop a rain shower at the current time of day |
| Click Mira or her name | Approach her and open the conversation |
| Close or Escape | Dismiss dialogue or cancel a route |
| Command + Q | Quit |

Only the mouse sets a destination. For a close look at the new buildings, zoom in on the red shutters beside the pottery shop, then tilt toward an overhead view with W to see how the slate and clay tiles overlap. To visit the pottery shop, look to the right of the fountain from the starting view and find the sign with three jugs. Click the ground by the door and the roof lifts as you approach. Walk through the opening to see the shelves. The shop is for exploration. Trading comes later.

The market starts at 3 PM. A full day takes 24 minutes of play. At dusk the lanterns, windows and torches light up as the square falls into moonlight. Press **N** once for sunset and again for night, then try dawn and noon. Allow three seconds for each transition. The clock keeps moving after each preview.

Press **R** to bring in rain. Watch the ripples in the fountain, the wind picking up in the trees and the warm reflections along the canal. Press **R** again to clear the sky. Wet stones take about twenty seconds to dry. Left alone, the town gets its first shower after 2 minutes and 20 seconds. Follow the pairs of lamps along the marked road between Sun Gate and the cathedral.

## Build from source

Use Unreal Engine 5.9 from Epic Games Launcher with Mac support, full Xcode with its first launch complete, Apple's Metal toolchain and Git LFS. Tested on an M5 Max using Unreal 5.9.0 and Xcode 27.2. Set `UE_ROOT` to the directory containing Engine if Unreal is outside the standard Epic installation. The build helper selects full Xcode for its own processes.

```sh
git lfs install
git clone https://github.com/svoltolini/Priston.git
cd Priston
git lfs pull
git lfs fsck
./Scripts/mac.sh build
./Scripts/mac.sh package
open Builds/Mac/Priston.app
```

Use `./Scripts/mac.sh editor` to open the project with local Unreal MCP support. The build uses the twenty-five assets in Git LFS directly. A source-only checkout uses Blender to generate the gate, cathedral, five house designs, pottery roof and textures. Unreal imports the art and creates the map, materials and Blueprints. Tested with Blender 5.3.1. Set `BLENDER` to the executable if installed outside /Applications. See [town development](Docs/DEVELOPMENT.md) for the upgrade path from older source-only builds.

Run `./Scripts/mac.sh tour` to test the standalone build and print frame times at 2560 × 1440. See [development notes](Docs/DEVELOPMENT.md) for instructions on editing the market and testing changes.

## Project

- [Roadmap](Docs/ROADMAP.md)
- [Changes](CHANGELOG.md)
- [Contributing](CONTRIBUTING.md)
- [Original code license](LICENSE) and [separate asset terms](ASSETS.md)

Priston is a working title. The project is independent and contains original prototype artwork. The Unreal Engine installation is supplied separately by Epic.
