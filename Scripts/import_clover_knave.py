"""Import the refined local Knave. Run with Scripts/mac.sh editor in a closed project."""
from pathlib import Path
import unreal as ue

folder = '/Game/Vale/Knave'
assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
if assets.does_directory_exist(folder) and assets.list_assets(folder):
    raise RuntimeError('Checkpoint the existing Knave import before replacing it.')
source = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir()))/'Knave'/'SK_Knave.fbx'
assert source.is_file()
materials = {slot:ue.load_asset('/Game/Vale/Monsters/M_CloverKnave'+suffix)
             for slot,suffix in [('Hide',''), ('Enamel','Trim')]}
assert all(materials.values())
task = ue.AssetImportTask()
opts = ue.FbxImportUI()
for key,value in dict(automated_import_should_detect_type=False, import_as_skeletal=True,
                      mesh_type_to_import=ue.FBXImportType.FBXIT_SKELETAL_MESH,
                      import_mesh=True, import_materials=False, import_textures=False,
                      import_animations=True, create_physics_asset=False,
                      override_animation_name='A_KnaveMotion').items():
    opts.set_editor_property(key,value)
data=opts.get_editor_property('skeletal_mesh_import_data')
data.set_editor_property('vertex_color_import_option',ue.VertexColorImportOption.REPLACE)
data.set_editor_property('normal_import_method',ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
opts.get_editor_property('anim_sequence_import_data').set_editor_property('use_default_sample_rate',True)
task.set_editor_property('filename',str(source))
task.set_editor_property('automated',True)
task.set_editor_property('destination_path',folder)
task.set_editor_property('factory',ue.FbxFactory())
task.set_editor_property('options',opts)
ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
mesh,=[a for a in task.get_objects() if isinstance(a,ue.SkeletalMesh)]
motion=ue.load_asset(folder+'/A_KnaveMotion')
assert isinstance(motion,ue.AnimSequence) and abs(motion.get_play_length()-12.5)<.01
skeleton=mesh.get_editor_property('skeleton')
assert motion.get_editor_property('skeleton')==skeleton
for channel in ('Bone','Curve'):
    setting=ue.load_asset(f'/Engine/Animation/DefaultAnim{channel}CompressionSettings')
    assert setting
    motion.set_editor_property(f'{channel.lower()}_compression_settings',setting)
slots=list(mesh.get_editor_property('materials'))
assert len(slots)==2
for slot in slots:
    slot.set_editor_property('material_interface',materials[str(slot.get_editor_property('material_slot_name'))])
mesh.set_editor_property('materials',slots)
for asset in (skeleton,motion,mesh):
    assert assets.save_loaded_asset(asset,False)
ue.log('PRISTON_KNAVE_SAVED '+mesh.get_path_name()+' '+str(motion.get_play_length()))
