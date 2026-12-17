"""Bootstrap the original art and the single, non-partitioned Sunwell map in UE 5.9."""
from pathlib import Path
import unreal as ue
import sys

sys.path.insert(0, str(Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())) / "Scripts"))
from weather_art import Surface, cobbles, river, weather_materials, winter_paint, starwater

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
    if "-RefreshWeather" in ue.SystemLibrary.get_command_line():
        edit.delete_all_material_expressions(mat)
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
    winter_paint(mat, craft_texture)
    return mat


def craft_texture(name, refresh=False):
    path = "/Game/Art/" + name
    if refresh or not ASSETS.does_asset_exist(path):
        folder = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir())) / "Blender"
        task = ue.AssetImportTask()
        task.set_editor_property("automated", True)
        task.set_editor_property("filename", str(folder / (name + ".tga")))
        task.set_editor_property("destination_path", "/Game/Art")
        task.set_editor_property("destination_name", name)
        task.set_editor_property("factory", ue.TextureFactory())
        task.set_editor_property("replace_existing", refresh)
        TOOLS.import_asset_tasks([task])
        texture = ASSETS.load_asset(path)
        assert isinstance(texture, ue.Texture2D), name
        texture.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_MASKS)
        texture.set_editor_property("srgb", False)
        assert ASSETS.save_loaded_asset(texture, False)
    return ASSETS.load_asset(path)


def city_texture(name):
    # Keep shared shaders and the Vale on their original sources.
    replacement = {"T_CraftDetail":"T_BellJoinery","T_Current":"T_BellWater",
                   "T_Limewash":"T_BellRender","T_Sett":"T_BellPaving"}.get(name)
    return craft_texture(replacement if replacement and ASSETS.does_asset_exist("/Game/Art/"+replacement) else name)


def craft_material(leaves=False):
    tex = city_texture("T_LeafSpray" if leaves else "T_CraftDetail")
    mat = create("/Game/Art", "M_Leaves" if leaves else "M_Craft", ue.Material, ue.MaterialFactoryNew())
    edit = ue.MaterialEditingLibrary
    if edit.get_num_material_expressions(mat):
        if "-RefreshWeather" not in ue.SystemLibrary.get_command_line():
            return mat
        edit.delete_all_material_expressions(mat)

    def node(kind, x, y, **settings):
        instance = edit.create_material_expression(mat, getattr(ue, "MaterialExpression"+kind), x, y)
        for key, value in settings.items():
            instance.set_editor_property(key, value)
        return instance

    def wire(source, output, dest, socket):
        assert edit.connect_material_expressions(source, output, dest, socket), (output, socket)

    def connect(source, output, prop):
        assert edit.connect_material_property(source, output, getattr(ue.MaterialProperty, "MP_"+prop)), prop

    sample = node("TextureSample",-1280,90,texture=tex,sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_MASKS)
    tint = node("VertexColor",-680,-280)
    color = node("Multiply",-330,-135)
    wire(tint,"",color,"A")
    if leaves:
        mat.set_editor_property("blend_mode",ue.BlendMode.BLEND_MASKED)
        mat.set_editor_property("two_sided",True)
        # Keep an outward canopy normal on the backs of the leaves too.
        sign = node("TwoSidedSign",-810,440)
        direction = node("Constant3Vector",-810,595,constant=ue.LinearColor(0,0,1,1))
        normal = node("Multiply",-390,502)
        wire(direction,"",normal,"A")
        wire(sign,"",normal,"B")
        connect(normal,"","NORMAL")
        wire(sample,"RGB",color,"B")
        connect(sample,"A","OPACITY_MASK")
        connect(node("Constant",-340,270,r=.83),"","ROUGHNESS")
    else:
        # Blue modulates the pigment. Alpha is perceptual roughness. Red and
        # green hold tangent-space relief, remapped from [0,1] into [-1,1].
        gain = node("Multiply",-740,-10,const_b=1.6)
        wire(sample,"B",gain,"A")
        wire(gain,"",color,"B")
        connect(sample,"A","ROUGHNESS")
        mask = node("ComponentMask",-990,390,r=True,g=True,b=False,a=False)
        wire(sample,"RGB",mask,"")
        scale = node("Multiply",-790,390,const_b=2.0)
        bias = node("Subtract",-580,390,const_b=1.0)
        normal = node("DeriveNormalZ",-370,390)
        wire(mask,"",scale,"A")
        wire(scale,"",bias,"A")
        wire(bias,"",normal,"")
        connect(normal,"","NORMAL")
    connect(color,"","BASE_COLOR")
    errors = edit.recompile_material(mat)
    assert not errors, errors
    assert ASSETS.save_loaded_asset(mat, False)
    return mat


def import_model(name, folder, source="Blender"):
    fbx = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir())) / source / (name+".fbx")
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
    # The craft exporter weights corner normals across the rounded mouldings.
    if name not in ("SM_SunGate", "SM_Cathedral"):
        data.set_editor_property("normal_import_method", ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    data.set_editor_property("vertex_color_import_option", ue.VertexColorImportOption.REPLACE)
    task = ue.AssetImportTask()
    task.set_editor_property("automated", True)
    task.set_editor_property("filename", str(fbx))
    task.set_editor_property("destination_path", folder)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("options", options)
    task.set_editor_property("factory", ue.FbxFactory())
    TOOLS.import_asset_tasks([task])
    meshes = [o for o in task.get_objects() if isinstance(o, ue.StaticMesh)]
    assert len(meshes) == 1, meshes
    return meshes[0]


def refresh_crafts(inn_only=False):
    # Preserve asset paths, references and materials. The working packages
    # are transient inputs, never saved or attached to BP_Sunwell.
    editor = ue.get_editor_subsystem(ue.StaticMeshEditorSubsystem)
    for key in ("SunBell", "Guildhall", "Weaver", "Malthouse", "CountingHouse", "Dyers", "KilnRoof", "FishingSkiff"):
        if inn_only and key != "SunBell":
            continue
        name = "SM_" + key
        mesh = ASSETS.load_asset("/Game/Art/" + name)
        assert mesh and editor.get_lod_count(mesh) == 3, name
        original = mesh.get_bounds().box_extent
        levels = [import_model(name + suffix, "/Game/Art/Working", "Lane/Models")
                  for suffix in ("", "_LOD1", "_LOD2")]
        assert (levels[0].get_bounds().box_extent - original).length() < 5, name
        for i, model in enumerate(levels):
            assert editor.set_lod_from_static_mesh(mesh, i, model, 0, True) == i
        assert editor.set_lod_screen_sizes(mesh, [1., .40, .16])
        assert editor.get_lod_count(mesh) == 3
        assert ASSETS.save_loaded_asset(mesh, False)
        sizes = [editor.get_number_verts(mesh, i) for i in range(3)]
        assert sizes[0] > sizes[1] > sizes[2] > 0, (name, sizes)
        ue.log(f"Smoothed {name} {sizes}")


def landmark_mesh(name, width_cm, height_cm, lods=False):
    path = "/Game/Art/" + name
    mesh = ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else import_model(name, "/Game/Art")
    assert mesh
    if lods:
        editor = ue.get_editor_subsystem(ue.StaticMeshEditorSubsystem)
        if editor.get_lod_count(mesh) == 1:
            # Import each handmade level into an unsaved package, then copy
            # its geometry and vertex colours into the one runtime asset.
            for index in (1,2):
                source = import_model(name+"_LOD"+str(index), "/Game/Art/Working")
                assert editor.set_lod_from_static_mesh(mesh,index,source,0,True) == index
            assert editor.set_lod_screen_sizes(mesh,[1.,.40,.16])
        ue.log(name + " LOD count " + str(editor.get_lod_count(mesh)))
        assert editor.get_lod_count(mesh)==3
    assert ASSETS.save_loaded_asset(mesh, True)
    extent = mesh.get_bounds().box_extent * 2.0
    ue.log(name + " dimensions " + str(extent))
    assert abs(max(extent.x, extent.y) - width_cm) < 8 and abs(extent.z - height_cm) < 8, extent
    return mesh


def waterside():
    return dict(sun_bell=landmark_mesh("SM_SunBell", 794, 1319, True),
                fishing_skiff=landmark_mesh("SM_FishingSkiff", 514, 136, True))


def landmarks():
    timber = craft_material()
    leaves = craft_material(True)
    weather = weather_materials(create, craft_texture, timber, leaves)
    return dict(**weather, **waterside(), portal_paint=starwater(create, craft_texture), sun_gate=landmark_mesh("SM_SunGate", 1312, 1235),
                cathedral=landmark_mesh("SM_Cathedral", 1916, 2182),
                craft_paint=timber, leaf_paint=leaves,
                guildhall=landmark_mesh("SM_Guildhall", 788, 1051, True),
                weaver=landmark_mesh("SM_Weaver", 768, 1012, True),
                malthouse=landmark_mesh("SM_Malthouse", 880, 1276, True),
                counting_house=landmark_mesh("SM_CountingHouse", 770, 1366, True),
                dyers=landmark_mesh("SM_Dyers", 823.5, 1019, True),
                kiln_roof=landmark_mesh("SM_KilnRoof", 954, 533, True))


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
    bounds.set_actor_scale3d(V(19500/extent.x, 16500/extent.y, 360/extent.z))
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


if "-SunwellSurfaces" in ue.SystemLibrary.get_command_line():
    for mask in ("Joinery","Render","Water","Paving"):
        tex = craft_texture("T_Bell"+mask, True)
        assert not tex.get_editor_property("srgb")
        assert tex.get_editor_property("compression_settings") == ue.TextureCompressionSettings.TC_MASKS
        ue.log("Sunwell linear mask "+tex.get_name())
    for name in ("Craft","River","Cobbles"):
        ue.MaterialEditingLibrary.delete_all_material_expressions(ASSETS.load_asset("/Game/Art/M_"+name))
    weather_materials(create, city_texture, craft_material(), ASSETS.load_asset("/Game/Art/M_Leaves"))
    ue.log("PRISTON_MARKET_SAVED")
elif "-SunwellCraft" in ue.SystemLibrary.get_command_line():
    refresh_crafts("-InnOnly" in ue.SystemLibrary.get_command_line())
    ue.log("PRISTON_MARKET_SAVED")
elif "-MarketAlpine" in ue.SystemLibrary.get_command_line():
    # Leave the map, Blueprints and cast intact.
    if "-MarketSmooth" in ue.SystemLibrary.get_command_line():
        refresh_crafts()
    material()
    weather_materials(create, craft_texture, craft_material(), craft_material(True))
    ue.log("PRISTON_MARKET_SAVED")
elif "-MarketPortal" in ue.SystemLibrary.get_command_line():
    blueprint("BP_Sunwell", ue.MarketSquare, portal_paint=starwater(create, craft_texture, True))
    ue.log("PRISTON_MARKET_SAVED")
elif "-MarketRefine" in ue.SystemLibrary.get_command_line():
    material()
    weather_materials(create, craft_texture, craft_material(), craft_material(True))
    blueprint("BP_Sunwell", ue.MarketSquare, **waterside())
    ue.log("PRISTON_MARKET_SAVED")
elif any(flag in ue.SystemLibrary.get_command_line() for flag in ("-MarketCobblesOnly", "-MarketWaterOnly")):
    # Refresh just one shared material without resaving the level or other art.
    water = "-MarketWaterOnly" in ue.SystemLibrary.get_command_line()
    surface = ASSETS.load_asset("/Game/Art/M_River" if water else "/Game/Art/M_Cobbles")
    assert surface
    graph = Surface(surface, city_texture("T_Current" if water else "T_Sett"))
    ue.MaterialEditingLibrary.delete_all_material_expressions(surface)
    paint = river if water else cobbles
    paint(graph)
    graph.finish()
    ue.log("PRISTON_MARKET_SAVED")
elif "-MarketSeasons" in ue.SystemLibrary.get_command_line():
    # Rebuild only weather materials and their references, preserving the level.
    material()
    shaders = weather_materials(create, craft_texture, craft_material(), craft_material(True))
    blueprint("BP_Sunwell", ue.MarketSquare, **shaders)
    ue.log("PRISTON_MARKET_SAVED")
elif "-MarketTownUpgrade" in ue.SystemLibrary.get_command_line():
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
