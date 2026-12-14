"""Bootstrap the original art and the single, non-partitioned Sunwell map in UE 5.9."""
import unreal as ue

TOOLS = ue.AssetToolsHelpers.get_asset_tools()
ASSETS = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
LEVEL = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
ACTORS = ue.get_editor_subsystem(ue.EditorActorSubsystem)
MAP = "/Game/Maps/MarketSquare"
V = ue.Vector


def create(folder, name, cls, factory):
    path = folder + "/" + name
    asset = ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else None
    if not asset:
        asset = TOOLS.create_asset(name, folder, cls, factory)
    if not asset:
        raise RuntimeError("Could not create " + path)
    return asset


def material():
    mat = create("/Game/Art", "M_Sunwell", ue.Material, ue.MaterialFactoryNew())
    edit = ue.MaterialEditingLibrary
    count = edit.get_num_material_expressions(mat)
    if count == 0:
        tint = edit.create_material_expression(mat, ue.MaterialExpressionVertexColor, -440, 0)
        assert edit.connect_material_property(tint, "", ue.MaterialProperty.MP_BASE_COLOR)
    if count <= 1:
        # Keep the original vertex paint. Only light-bearing mesh sections override Radiance.
        color = edit.create_material_expression(mat, ue.MaterialExpressionVertexColor, -650, 220)
        glow = edit.create_material_expression(mat, ue.MaterialExpressionVectorParameter, -650, 430)
        glow.set_editor_property("parameter_name", "Radiance")
        glow.set_editor_property("group", "Lighting")
        glow.set_editor_property("default_value", ue.LinearColor(0, 0, 0, 1))
        product = edit.create_material_expression(mat, ue.MaterialExpressionMultiply, -280, 240)
        assert edit.connect_material_expressions(color, "", product, "A")
        assert edit.connect_material_expressions(glow, "", product, "B")
        assert edit.connect_material_property(product, "", ue.MaterialProperty.MP_EMISSIVE_COLOR)
        errors = edit.recompile_material(mat)
        assert not errors, errors
        assert ASSETS.save_loaded_asset(mat, False)
    assert "Radiance" in [str(key) for key in edit.get_vector_parameter_names(mat)]
    return mat


def blueprint(name, parent, **values):
    factory = ue.BlueprintFactory()
    factory.set_editor_property("parent_class", parent)
    bp = create("/Game/Blueprints", name, ue.Blueprint, factory)
    defaults = ue.get_default_object(bp.generated_class())
    for key, value in values.items():
        defaults.set_editor_property(key, value)
    ue.BlueprintEditorLibrary.compile_blueprint(bp)
    assert ASSETS.save_loaded_asset(bp, False)
    for key, value in values.items():
        assert ue.get_default_object(bp.generated_class()).get_editor_property(key) == value, key
    return bp.generated_class()


def place(cls, label, xyz, pitch=0, yaw=0):
    for actor in ACTORS.get_all_level_actors():
        if actor.get_actor_label() == label:
            return actor
    actor = ACTORS.spawn_actor_from_class(cls, V(*xyz), ue.Rotator(pitch=pitch, yaw=yaw, roll=0))
    if not actor:
        raise RuntimeError("Failed to place " + label)
    actor.set_actor_label(label)
    return actor


def build():
    paint = material()
    traveler = blueprint("BP_Traveler", ue.Traveler, paint=paint)
    guide = blueprint("BP_Mira", ue.TownGuide, paint=paint)
    town = blueprint("BP_Sunwell", ue.MarketSquare, paint=paint)
    blueprint("BP_MarketMode", ue.MarketMode, default_pawn_class=traveler)
    if not ASSETS.does_asset_exist(MAP):
        assert LEVEL.new_level(MAP)
    elif ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_editor_world().get_path_name().split(".")[0] != MAP:
        assert LEVEL.load_level(MAP)

    place(town, "Sunwell", (0, 0, 0))
    place(ue.PlayerStart, "South approach", (-555, -136, 97), yaw=12)
    place(guide, "Mira", (-174, 396, 94), yaw=-132)

    bounds = place(ue.NavMeshBoundsVolume, "Market navigation", (0, 0, 85))
    bounds.set_actor_scale3d(V(1, 1, 1))
    _, extent = bounds.get_actor_bounds(False)
    if min(extent.x, extent.y, extent.z) <= 0:
        raise RuntimeError("The navigation volume needs a brush")
    bounds.set_actor_scale3d(V(2210/extent.x, 2210/extent.y, 360/extent.z))
    ue.log("Market bounds " + str(bounds.get_actor_bounds(False)))
    light = place(ue.DirectionalLight, "Honey sunlight", (200, -400, 980), -49, 53)
    sun = light.get_component_by_class(ue.DirectionalLightComponent)
    sun.set_mobility(ue.ComponentMobility.MOVABLE)
    sun.set_editor_property("atmosphere_sun_light", True)
    sun.set_intensity(85000.0)
    sun.set_light_color(ue.LinearColor(1.0, .87, .69, 1.0))
    place(ue.SkyAtmosphere, "Summer sky", (0, 0, 0))
    sky = place(ue.SkyLight, "Ambient sky", (0, 0, 650)).get_component_by_class(ue.SkyLightComponent)
    sky.set_mobility(ue.ComponentMobility.MOVABLE)
    sky.set_intensity(1.4)
    sky.set_editor_property("real_time_capture", False)
    sky.recapture_sky()
    ACTORS.set_selected_level_actors([])
    ue.get_editor_subsystem(ue.UnrealEditorSubsystem).set_level_viewport_camera_info(
        V(-1730, -438, 1130), ue.Rotator(pitch=-35, yaw=14, roll=0))
    assert LEVEL.save_current_level()
    ue.log("PRISTON_MARKET_SAVED")


if "-MarketMaterialOnly" in ue.SystemLibrary.get_command_line():
    material()
    ue.log("PRISTON_MARKET_SAVED")
else:
    build()
