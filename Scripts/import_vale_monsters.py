"""Import the nine processed Tripo models, their motion, colour and enamel. Editor only."""
from pathlib import Path
import sys
import unreal as ue

folder = "/Game/Vale/Monsters"
source = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir())) / "Monsters"
sys.path.insert(0, str(source.parents[1] / "Scripts"))
from weather_art import Surface
library = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
tools = ue.AssetToolsHelpers.get_asset_tools()
if library.does_directory_exist(folder) and library.list_assets(folder):
    raise RuntimeError("Existing monster assets preserved. Checkpoint them before rebuilding.")


def load(file, factory, options=None):
    task = ue.AssetImportTask()
    task.set_editor_property("filename", str(source / file))
    task.set_editor_property("automated", True)
    task.set_editor_property("destination_path", folder)
    task.set_editor_property("factory", factory)
    if options:
        task.set_editor_property("options", options)
    tools.import_asset_tasks([task])
    return task.get_objects()


def install(hero):
    texture, = load(f"T_{hero}.jpg", ue.TextureFactory())
    texture.set_editor_property("srgb", True)
    texture.set_editor_property("max_texture_size", 2048)
    options = ue.FbxImportUI()
    for key, value in dict(automated_import_should_detect_type=False, import_as_skeletal=True,
                           mesh_type_to_import=ue.FBXImportType.FBXIT_SKELETAL_MESH,
                           import_mesh=True, import_materials=False, import_textures=False,
                           import_animations=True, create_physics_asset=False,
                           override_animation_name=f"A_{hero}").items():
        options.set_editor_property(key, value)
    data = options.get_editor_property("skeletal_mesh_import_data")
    data.set_editor_property("vertex_color_import_option", ue.VertexColorImportOption.REPLACE)
    data.set_editor_property("normal_import_method", ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    options.get_editor_property("anim_sequence_import_data").set_editor_property("use_default_sample_rate", True)
    imported = load(f"SK_{hero}.fbx", ue.FbxFactory(), options)
    ue.log("Monster imports " + str(imported))
    mesh, = [o for o in imported if isinstance(o, ue.SkeletalMesh)]
    motion = ue.load_asset(folder+f"/A_{hero}")
    assert isinstance(motion, ue.AnimSequence) and abs(motion.get_play_length()-233/30) < .01, motion
    assert motion.get_editor_property("skeleton") == mesh.get_editor_property("skeleton")
    # The editor defaults to ACL. PristonTarget disables optional engine plugins.
    for channel in ("Bone", "Curve"):
        compression = ue.load_asset(f"/Engine/Animation/DefaultAnim{channel}CompressionSettings")
        assert compression
        motion.set_editor_property(f"{channel.lower()}_compression_settings", compression)
    edit = ue.MaterialEditingLibrary
    slots = list(mesh.get_editor_property("materials"))
    assert len(slots) == 2
    for slot in slots:
        name = str(slot.get_editor_property("material_slot_name"))
        ue.log("Monster slot " + name)
        assert name in ("Enamel", "Hide"), name
        trim = name == "Enamel"
        mat = tools.create_asset(f"M_{hero}Trim" if trim else f"M_{hero}", folder, ue.Material, ue.MaterialFactoryNew())
        mat.set_editor_property("used_with_skeletal_mesh", True)
        if trim:
            pigment = edit.create_material_expression(mat, ue.MaterialExpressionVertexColor, -340, 0)
        else:
            pigment = edit.create_material_expression(mat, ue.MaterialExpressionTextureSample, -340, 0)
            pigment.set_editor_property("texture", texture)
        assert edit.connect_material_property(pigment, "", ue.MaterialProperty.MP_BASE_COLOR)
        # Simulate bounced sky light with the same daylight weight as the orchard.
        surface = Surface(mat)
        surface.inputs["Dye"] = pigment
        surface.output("EMISSIVE_COLOR", 3, "Dye LightState", """
            return Dye.rgb * lerp(float3(410,560,870), float3(5400,5160,4940), LightState.r);
        """)
        rough = edit.create_material_expression(mat, ue.MaterialExpressionConstant, -340, 330)
        rough.set_editor_property("r", .38 if trim else .84)
        assert edit.connect_material_property(rough, "", ue.MaterialProperty.MP_ROUGHNESS)
        if trim:
            metallic = edit.create_material_expression(mat, ue.MaterialExpressionConstant, -340, 450)
            metallic.set_editor_property("r", .34)
            assert edit.connect_material_property(metallic, "", ue.MaterialProperty.MP_METALLIC)
        assert not edit.recompile_material(mat)
        slot.set_editor_property("material_interface", mat)
    mesh.set_editor_property("materials", slots)
    for asset in (texture, mesh.get_editor_property("skeleton"), motion,
                  *(s.get_editor_property("material_interface") for s in slots), mesh):
        assert library.save_loaded_asset(asset, False), asset
    ue.log("PRISTON_MONSTER_SAVED " + hero + " " + str(motion.get_play_length()))

for model in ("CloverKnave", "OrchardGuard", "Thornshot", "BriarWatch", "ReedHexer",
              "BrookSeer", "ScaleWarden", "BellscarOrc", "ValeWyrm"):
    install(model)
