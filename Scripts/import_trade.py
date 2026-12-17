"""Import the Sunwell miniatures or the HUD atlas. Only the requested paths are touched."""
from pathlib import Path
import unreal as ue

folder = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir())) / "Outfit/Icons"
names = "Boots Belt Clasp SunClasp Life Mana Endurance Bread Sunstone".split()
if "-PristonHUD" in ue.SystemLibrary.get_command_line():
    folder = folder.parents[1] / "Hud"
    names = ["Astrolabe"]
library = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
tasks = []
for name in names:
    source = folder / f"T_{name}.png"
    if not source.exists():
        raise RuntimeError(f"Missing {source}")
    task = ue.AssetImportTask()
    task.set_editor_property("automated", True)
    task.set_editor_property("filename", str(source))
    task.set_editor_property("destination_path", "/Game/Trade")
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("factory", ue.TextureFactory())
    tasks.append(task)
ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for name in names:
    tex = library.load_asset("/Game/Trade/T_" + name)
    assert isinstance(tex, ue.Texture2D), name
    tex.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property("lod_group", ue.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property("srgb", True)
    assert library.save_loaded_asset(tex, False), name
ue.log(f"PRISTON_ICONS_SAVED {len(names)}")
