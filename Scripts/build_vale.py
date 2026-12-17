"""Create only the new, non-partitioned map. Never rebuild an existing level."""
import unreal as ue

MAP = "/Game/Maps/WindbellVale"
level = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
actors = ue.get_editor_subsystem(ue.EditorActorSubsystem)
V = ue.Vector


def place(cls, name, point, pitch=0, yaw=0):
    actor = actors.spawn_actor_from_class(cls, V(*point), ue.Rotator(pitch=pitch, yaw=yaw, roll=0))
    if not actor:
        raise RuntimeError("Could not place " + name)
    actor.set_actor_label(name)
    return actor


if assets.does_asset_exist(MAP):
    raise RuntimeError("Windbell Vale already exists. Open it in the editor to make changes.")
palette = assets.load_asset("/Game/Blueprints/BP_Sunwell").generated_class()
assert level.new_level(MAP)
place(palette, "Windbell landscape", (0, 0, 0))
place(ue.PlayerStart, "East Bell", (24000, 0, 100), yaw=180)
bounds = place(ue.NavMeshBoundsVolume, "Vale navigation", (0, 0, 800))
_, extent = bounds.get_actor_bounds(False)
bounds.set_actor_scale3d(V(27000 / extent.x, 20000 / extent.y, 1900 / extent.z))
light = place(ue.DirectionalLight, "Afternoon sun", (0, 0, 980), -49, 53)
sun = light.get_component_by_class(ue.DirectionalLightComponent)
sun.set_mobility(ue.ComponentMobility.MOVABLE)
sun.set_editor_property("atmosphere_sun_light", True)
sun.set_intensity(85000.0)
place(ue.SkyAtmosphere, "Vale sky", (0, 0, 0))
sky = place(ue.SkyLight, "Skylight", (0, 0, 650)).get_component_by_class(ue.SkyLightComponent)
sky.set_mobility(ue.ComponentMobility.MOVABLE)
sky.set_intensity(1.4)
sky.set_editor_property("real_time_capture", False)
sky.recapture_sky()
actors.set_selected_level_actors([])
ue.get_editor_subsystem(ue.UnrealEditorSubsystem).set_level_viewport_camera_info(
    V(25800, 0, 1350), ue.Rotator(pitch=-28, yaw=180, roll=0))
assert level.save_current_level()
ue.log("PRISTON_VALE_SAVED")
