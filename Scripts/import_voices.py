"""Import only the original readings. The model and licensed meshes stay local."""
import os
from pathlib import Path
import unreal as ue

folder = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir())) / "Voice/en_GB"
sources = sorted(folder.glob("VO_*.wav"))
selected = os.environ.get("PRISTON_VOICES", "").split()
if selected:
    wanted = set()
    for key in selected:
        matches = {p.stem for p in sources if p.stem == "VO_"+key or p.stem.startswith("VO_"+key+"_")}
        if not matches:
            raise RuntimeError(f"Missing voice {key}")
        wanted.update(matches)
    sources = [path for path in sources if path.stem in wanted]
    if len(sources) != len(wanted):
        raise RuntimeError(f"Missing voice clips {wanted - {path.stem for path in sources}}")
if not sources:
    raise RuntimeError(f"No generated speech in {folder}")

tasks = []
for source in sources:
    task = ue.AssetImportTask()
    task.set_editor_property("filename", str(source))
    task.set_editor_property("destination_path", "/Game/Speech/en_GB")
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    tasks.append(task)
ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for source in sources:
    sound = ue.load_asset(f"/Game/Speech/en_GB/{source.stem}")
    if not isinstance(sound, ue.SoundWave) or sound.get_editor_property("duration") <= 0:
        raise RuntimeError(f"Missing reading for {source.stem}")
ue.log(f"PRISTON_VOICES_SAVED {len(tasks)}")
