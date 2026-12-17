"""Use only in the editor on /Engine/Maps/Entry. Create the original wardrobe in an empty folder."""
from pathlib import Path
import sys
import os
import unreal as ue

root=Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
sys.path.insert(0,str(root/'Scripts'))
from weather_art import Surface
source=Path(os.environ.get('PRISTON_MODELS',root/'Saved/Residents/Workshop'))
library='/Game/Residents'
tools=ue.AssetToolsHelpers.get_asset_tools()
assets=ue.get_editor_subsystem(ue.EditorAssetSubsystem)
if assets.does_directory_exist(library) and assets.list_assets(library):
    raise RuntimeError('Back up the wardrobe and rebuild in a clean scratch project.')
def import_file(path,factory,options=None):
    task=ue.AssetImportTask()
    for k,v in dict(filename=str(path),destination_path=library,factory=factory,automated=True).items():
        task.set_editor_property(k,v)
    if options: task.set_editor_property('options',options)
    tools.import_asset_tasks([task])
    return task.get_objects()

grain,=import_file(source/'Design/SunwellSurface_Quarry_Oxide.png',ue.TextureFactory())
grain.set_editor_property('srgb',False)
grain.set_editor_property('compression_settings',ue.TextureCompressionSettings.TC_MASKS)
assert assets.save_loaded_asset(grain,False)
mat=tools.create_asset('M_Tailoring',library,ue.Material,ue.MaterialFactoryNew())
mat.set_editor_property('used_with_skeletal_mesh',True)
mat.set_editor_property('two_sided',True)
graph=Surface(mat,grain)
graph.output('BASE_COLOR',3,'Pigment Coord Atlas','''
float2 uv=Coord.xy;
float nap=Texture2DSample(Atlas,AtlasSampler,uv*1.9).r;
float weave=cos(uv.x*540)*cos(uv.y*400)*saturate(1-length(fwidth(uv))*92);
// Preserve shadow depth in the bright outdoor exposure and portrait fill.
return pow(max(Pigment.rgb,0.),1.16)*(.265+.13*nap+.038*weave);''')
graph.output('ROUGHNESS',1,'Coord Atlas','return .64+.24*Texture2DSample(Atlas,AtlasSampler,Coord.xy).r;')
graph.output('EMISSIVE_COLOR',3,'Pigment','return Pigment.rgb*115.;')
graph.finish()
for sourcefile in sorted(source.glob('SK_*.fbx')):
    name=sourcefile.stem[3:]
    options=ue.FbxImportUI()
    for k,v in dict(automated_import_should_detect_type=False,import_as_skeletal=True,import_mesh=True,
            mesh_type_to_import=ue.FBXImportType.FBXIT_SKELETAL_MESH,import_materials=False,
            import_textures=False,import_animations=True,create_physics_asset=False,override_animation_name='A_'+name).items():
        options.set_editor_property(k,v)
    data=options.get_editor_property('skeletal_mesh_import_data')
    data.set_editor_property('normal_import_method',ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    data.set_editor_property('vertex_color_import_option',ue.VertexColorImportOption.REPLACE)
    options.get_editor_property('anim_sequence_import_data').set_editor_property('use_default_sample_rate',True)
    objs=import_file(sourcefile,ue.FbxFactory(),options)
    mesh,=[o for o in objs if isinstance(o,ue.SkeletalMesh)]
    motion=ue.load_asset(library+'/A_'+name)
    assert motion and abs(motion.get_play_length()-4)<.01
    # The stripped game target needs the same codecs as the player and Vale.
    for channel in ('Bone','Curve'):
        settings=ue.load_asset('/Engine/Animation/DefaultAnim'+channel+'CompressionSettings')
        assert settings
        motion.set_editor_property(channel.lower()+'_compression_settings',settings)
    skeleton=mesh.get_editor_property('skeleton')
    assert motion.get_editor_property('skeleton')==skeleton
    slots=list(mesh.get_editor_property('materials'))
    for slot in slots: slot.set_editor_property('material_interface',mat)
    mesh.set_editor_property('materials',slots)
    for obj in [motion,skeleton,mesh]: assert assets.save_loaded_asset(obj,False)
    ue.log('PRISTON_ORIGINAL '+mesh.get_path_name())
ue.log('PRISTON_WARDROBE_SAVED')
