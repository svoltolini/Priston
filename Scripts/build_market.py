"""Bootstrap the original art and the single, non-partitioned Sunwell map in UE 5.9."""
from pathlib import Path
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
    if edit.get_num_material_expressions(mat) == 4:
        # UV0 is in centimetres on the town mesh. Moving figures use the
        # constant origin so the surface grain never swims across their clothes.
        tint = edit.get_material_property_input_node(mat, ue.MaterialProperty.MP_BASE_COLOR)
        assert isinstance(tint, ue.MaterialExpressionVertexColor)
        uv = edit.create_material_expression(mat, ue.MaterialExpressionTextureCoordinate, -1320, -510)
        zero = edit.create_material_expression(mat, ue.MaterialExpressionConstant, -1320, -310)
        coords = edit.create_material_expression(mat, ue.MaterialExpressionAppendVector, -1100, -470)
        grain = edit.create_material_expression(mat, ue.MaterialExpressionNoise, -890, -490)
        grain.set_editor_property("noise_function", ue.NoiseFunction.NOISEFUNCTION_GRADIENT_TEX3D)
        grain.set_editor_property("levels", 4)
        grain.set_editor_property("scale", .069)
        grain.set_editor_property("turbulence", False)
        grain.set_editor_property("output_min", .68)
        grain.set_editor_property("output_max", 1.32)
        finish = edit.create_material_expression(mat, ue.MaterialExpressionMultiply, -250, -280)
        assert edit.connect_material_expressions(uv, "", coords, "A")
        assert edit.connect_material_expressions(zero, "", coords, "B")
        assert edit.connect_material_expressions(coords, "", grain, "World Position")
        assert edit.connect_material_expressions(grain, "", finish, "A")
        assert edit.connect_material_expressions(tint, "", finish, "B")
        assert edit.connect_material_property(finish, "", ue.MaterialProperty.MP_BASE_COLOR)
        errors = edit.recompile_material(mat)
        assert not errors, errors
        assert ASSETS.save_loaded_asset(mat, False)
    assert "Radiance" in [str(key) for key in edit.get_vector_parameter_names(mat)]
    return mat


def landmark_mesh(name, width_cm, height_cm):
    path = "/Game/Art/" + name
    if not ASSETS.does_asset_exist(path):
        fbx = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir())) / "Blender" / (name+".fbx")
        assert fbx.is_file(), fbx
        options = ue.FbxImportUI()
        options.set_editor_property("automated_import_should_detect_type", False)
        options.set_editor_property("mesh_type_to_import", ue.FBXImportType.FBXIT_STATIC_MESH)
        options.set_editor_property("import_materials", False)
        options.set_editor_property("import_textures", False)
        data = options.get_editor_property("static_mesh_import_data")
        data.set_editor_property("combine_meshes", True)
        data.set_editor_property("auto_generate_collision", False)
        data.set_editor_property("generate_lightmap_u_vs", False)
        data.set_editor_property("vertex_color_import_option", ue.VertexColorImportOption.REPLACE)
        task = ue.AssetImportTask()
        task.set_editor_property("automated", True)
        task.set_editor_property("filename", str(fbx))
        task.set_editor_property("destination_path", "/Game/Art")
        task.set_editor_property("destination_name", name)
        task.set_editor_property("options", options)
        task.set_editor_property("factory", ue.FbxFactory())
        TOOLS.import_asset_tasks([task])
        meshes = [o for o in task.get_objects() if isinstance(o, ue.StaticMesh)]
        assert len(meshes) == 1, meshes
        assert ASSETS.save_loaded_asset(meshes[0], False)
    mesh = ASSETS.load_asset(path)
    assert mesh
    extent = mesh.get_bounds().box_extent * 2.0
    ue.log(name + " dimensions " + str(extent))
    assert abs(max(extent.x, extent.y) - width_cm) < 8 and abs(extent.z - height_cm) < 8, extent
    return mesh


def landmarks():
    return dict(sun_gate=landmark_mesh("SM_SunGate", 1312, 1357),
                cathedral=landmark_mesh("SM_Cathedral", 1916, 2182))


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


def resize_navigation(bounds):
    bounds.set_actor_scale3d(V(1, 1, 1))
    _, extent = bounds.get_actor_bounds(False)
    if min(extent.x, extent.y, extent.z) <= 0:
        raise RuntimeError("The navigation volume needs a brush")
    bounds.set_actor_scale3d(V(6100/extent.x, 6100/extent.y, 360/extent.z))
    ue.log("Market bounds " + str(bounds.get_actor_bounds(False)))


def build():
    paint = material()
    traveler = blueprint("BP_Traveler", ue.Traveler, paint=paint)
    guide = blueprint("BP_Mira", ue.TownGuide, paint=paint)
    town = blueprint("BP_Sunwell", ue.MarketSquare, paint=paint, **landmarks())
    blueprint("BP_MarketMode", ue.MarketMode, default_pawn_class=traveler)
    if not ASSETS.does_asset_exist(MAP):
        assert LEVEL.new_level(MAP)
    elif ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_editor_world().get_path_name().split(".")[0] != MAP:
        assert LEVEL.load_level(MAP)

    place(town, "Sunwell", (0, 0, 0))
    place(ue.PlayerStart, "South approach", (-555, -136, 97), yaw=12)
    place(guide, "Mira", (-174, 396, 94), yaw=-132)

    bounds = place(ue.NavMeshBoundsVolume, "Market navigation", (0, 0, 85))
    resize_navigation(bounds)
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


if "-MarketTownUpgrade" in ue.SystemLibrary.get_command_line():
    material()
    blueprint("BP_Sunwell", ue.MarketSquare, **landmarks())
    assert LEVEL.load_level(MAP)
    resize_navigation(next(a for a in ACTORS.get_all_level_actors() if a.get_actor_label() == "Market navigation"))
    assert LEVEL.save_current_level()
    ue.log("PRISTON_MARKET_SAVED")
elif "-MarketMaterialOnly" in ue.SystemLibrary.get_command_line():
    material()
    ue.log("PRISTON_MARKET_SAVED")
else:
    build()
