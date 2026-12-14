# Priston

Sunwell Market is the first playable area in an original free-to-play fantasy RPG. Circle the fountain, speak with Mira and follow the lanes past the Sun & Bell inn. Look for the twin spires of the Sun Gate to the north and the clock tower to the south. This build runs locally on Apple Silicon. Multiplayer and Windows are later [milestones](Docs/ROADMAP.md).

![Sunwell Market with Mira beside the fountain](Docs/Sunwell.png)

## Play on Mac

After packaging, double-click `Builds/Mac/Priston.app`. The app contains the game data and runs with the editor closed. This is a locally signed development build for playtesting.

| Control | Action |
| --- | --- |
| Click the paving | Follow a route around obstacles |
| WASD | Move relative to the camera and cancel the route |
| Hold Shift | Walk instead of running |
| Hold the right mouse button and drag | Rotate and tilt the view |
| Scroll the mouse wheel or trackpad | Zoom |
| N | Preview the next time of day in the development build |
| Click Mira or her name | Approach her and open the conversation |
| Close or Escape | Dismiss dialogue or cancel a route |
| Command + Q | Quit |

The market starts at 3 PM. A full day takes 24 minutes of play. At dusk the lanterns, windows and braziers light up as the square falls into moonlight. Press **N** once for sunset and again for night, then try dawn and noon. Allow three seconds for each transition. The clock keeps moving after each preview.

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

Use `./Scripts/mac.sh editor` to open the project with local Unreal MCP support. If the seven assets are present in Git LFS, the build uses them directly. A source-only checkout uses Blender to model Sun Gate and Unreal to create its static mesh, the map, a material and four Blueprints. Tested with Blender 5.3.1. Set `BLENDER` to the executable if installed outside /Applications. See [town development](Docs/DEVELOPMENT.md) for the upgrade path from older source-only builds.

Run `./Scripts/mac.sh tour` to test the standalone build and print frame times at 2560 × 1440. See [development notes](Docs/DEVELOPMENT.md) for instructions on editing the market and testing changes.

## Project

- [Roadmap](Docs/ROADMAP.md)
- [Changes](CHANGELOG.md)
- [Contributing](CONTRIBUTING.md)
- [Original code license](LICENSE) and [separate asset terms](ASSETS.md)

Priston is a working title. The project is independent and contains original prototype artwork. The Unreal Engine installation is supplied separately by Epic.
