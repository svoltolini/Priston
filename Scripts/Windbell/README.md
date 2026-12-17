# Windbell Vale scenery

The game uses the cooked packages in `Content/Vale/Scenery`. Python, Blender and Substance run only during art production. No source here saves levels, changes Blueprint defaults or calls the town generator.

## Masters and safe editing

The editable sources for this pass are stored locally under `~/PristonArt/WindbellVale`. Copy them to a new version directory before editing. Reopen the three separate .blend files per model and edit the matching components. Keep the centre pivot, world scale and object transforms applied. The bridge deck surface is at +8 cm and the deck endpoints are ±720 cm. The firmer waist of the bell, open skirt and clapper share the same coordinates at each distance. Keep the material, Pigment point colours, Contact bake and Rising damp attributes. The export copy evaluates the modifiers, collapses small degenerates and projects the fibre UVs. The integer U tile encodes wood, tile, metal or stone. Source geometry uses centimetres and the .blend scene uses metres. The importer uses linear colours and no collision hulls.

Use an isolated local project snapshot with the same original and local game assets. Close any second writer in that snapshot. Run the following examples from its root on this Mac. The example starts a new directory and refuses an existing output root. To export existing artwork instead, copy the chosen masters into these new output directories and skip the model steps.

```bash
set -eu
project="$PWD"
work="$HOME/PristonArt/WindbellVale/Rebuild-$(date +%Y%m%d-%H%M%S)"
mkdir "$work"
mkdir "$work"/{East,Spans,Design}
mkdir -p Saved/Windbell
b=/Applications/Blender.app/Contents/MacOS/Blender
run_vale_blender() {
    "$b" -b --factory-startup --disable-autoexec --python-exit-code 1 \
        --python "$project/Scripts/Windbell/workshop.py" -- "$@"
}
run_vale_blender "$work/East" model Refuge Waybell Haycart
run_vale_blender "$work/Spans" model Cartspan Hazelspan Rushspan PaleFork GreatBell
```

Inspect both preview angles, clearances, hand-painted colour and contact wear. The export step reopens each source and verifies its UVs, bake and external dependencies. Use new work directories for the evaluated FBX copies.

```bash
run_vale_blender "$work/East" export Refuge Waybell Haycart
run_vale_blender "$work/Spans" export Cartspan Hazelspan Rushspan PaleFork GreatBell
cp "$work"/{East,Spans}/*.fbx Saved/Windbell/
```

## Designer and materials

To regenerate the masks, use Designer 16.1.1 and Python 3.9+ with Pillow and NumPy. Alternatively place a copy of the editable Bellwood.sbs master in the new Design directory and omit the graph-generation command. Never run the generator from the master directory.

```bash
sub="/Applications/Adobe Substance 3D Designer/Adobe Substance 3D Designer.app/Contents/MacOS"
(
    cd "$work/Design"
    python3 "$project/Scripts/Windbell/weaves.py"
    "$sub/sbscooker" --alias "sbs://$sub/../Resources/packages" --inputs Bellwood.sbs --output-path .
    "$sub/sbsrender" render --inputs Bellwood.sbsar --output-path . --output-name '{outputNodeName}' --output-format png
)
python3 Scripts/Windbell/pack.py "$work/Design" Saved/Windbell
```

## Targeted Unreal import

The import skips existing packages. Copy any packages to be refreshed out of the isolated project's Content directory after taking a checkpoint and before starting the editor. Leave unchanged packages in place. Keep the same paths and names. Importing the complete set requires the eight model families and the TGA mask. Auxiliary LOD sources under /Game/Vale/Working are never saved.

```bash
./Scripts/mac.sh build
export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
ue="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}/Engine"
"$ue/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" \
    "$project/Priston.uproject" /Engine/Maps/Entry \
    -ExecutePythonScript="$project/Scripts/Windbell/import_vale.py" \
    -unattended -nosplash -NoSound -stdout -FullStdOutLogOutput
```

Check the VALE_MESH bounds, three LODs per model, VALE_ART_COMPLETE and the shader compiler logs. The build helper preserves existing map packages. Only copy verified files under Scenery back to the working project, checking for intervening changes first. Run the standard package and travel tests in the protected workspace.

```bash
./Scripts/mac.sh package
./Scripts/mac.sh tour -RenderOffScreen -NoSound
./Scripts/mac.sh tour -RenderOffScreen -NoSound -ValeWalk -ValeRoad
./Scripts/mac.sh screenshots -RenderOffScreen -NoSound -ValeWalk -MarketHour=14
PRISTON_TOUR_SIZE=2560x1920 ./Scripts/mac.sh screenshots -RenderOffScreen -NoSound -ValeWalk -ValeSurvey -MarketHour=13 '-ExecCmds=r.Fog 0'
```

Keep raw sources and test results local. Before any commit check the LFS attribute and index pointer for every .uasset. Never add generated files from Saved, editor modes, personal settings or game bundles.
