"""Import the v2 roster in a checkpointed staging project, with the v1 Knave left in Monsters."""
from pathlib import Path
import unreal as ue
import sys
project=Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
sys.path.insert(0,str(project/'Scripts'))
from den_layout import profiles,end
from weather_art import Surface
src=project/'Saved/Den'
edit=ue.MaterialEditingLibrary
lib=ue.get_editor_subsystem(ue.EditorAssetSubsystem)
skeletal=ue.get_editor_subsystem(ue.SkeletalMeshEditorSubsystem)
tools=ue.AssetToolsHelpers.get_asset_tools()
base='/Game/Vale/Monsters'
for sub in ('Monsters','BellThief','Knave'):
    d='/Game/Vale/'+sub
    if lib.does_directory_exist(d):
        for obj in lib.list_assets(d):
            if sub!='Monsters' or 'CloverKnave' not in obj:
                raise RuntimeError('Checkpoint previous imports outside Content before installing. '+obj)
assert ue.load_asset(base+'/SK_CloverKnave')
def load(folder,filename,factory,options=None):
    file=src/filename
    assert file.is_file(),file
    task=ue.AssetImportTask()
    task.set_editor_property('filename',str(file))
    task.set_editor_property('automated',True)
    task.set_editor_property('destination_path',folder)
    task.set_editor_property('factory',factory)
    if options: task.set_editor_property('options',options)
    tools.import_asset_tasks([task])
    return task.get_objects()

atlas,=load(base,'T_DenFibre.tga',ue.TextureFactory())
atlas.set_editor_property('srgb',False)
atlas.set_editor_property('compression_settings',ue.TextureCompressionSettings.TC_MASKS)
assert lib.save_loaded_asset(atlas,False)

def material(folder,label,texture,trim,k):
    mat=tools.create_asset(label,folder,ue.Material,ue.MaterialFactoryNew())
    mat.set_editor_property('used_with_skeletal_mesh',True)
    surface=Surface(mat,atlas)
    if trim:
        surface.output('BASE_COLOR',3,'Pigment','return Pigment.rgb;')
        surface.output('METALLIC',1,'Pigment','return .34;')
        surface.output('ROUGHNESS',1,'Weather','return .35-.1*Weather.y;')
        surface.output('EMISSIVE_COLOR',3,'Pigment LightState',
            'return Pigment.rgb*lerp(float3(625,716,970),float3(5450,5240,4890),LightState.r);')
    else:
        surface.inputs['Skin']=surface.node('TextureSample',-1100,-410,texture=texture)
        # RGB vertex masks indicate face, hard surfaces and scaled skin.
        warmth=['1.01,1.07,.97','1.05,1.03,.96','1.10,1.04,.93','1.01,1.04,1.09',
                '1.11,1.03,.97','.94,1.06,1.11','1.14,1.02,.92','1.07,1.06,1.04',
                '1.12,1.04,.92','1.09,1.04,.98'][k-1]
        freq=[4,5,6,6,4,5,5,6,7,6][k-1]
        detail=f'float4 grain=Texture2DSample(Atlas,AtlasSampler,Coord*{freq}.0);'
        surface.output('BASE_COLOR',3,'Skin Pigment Coord Atlas Weather',detail+f"""
float3 p = Skin.rgb*float3({warmth});
float relief=.044+.059*Pigment.b+.02*Pigment.g;
return saturate(p*(1+relief*(grain.a-.5)+.10*Pigment.r-.09*Weather.y));""")
        surface.output('NORMAL',3,'Coord Atlas Pigment',detail+"""
float2 n=(grain.rg*2-1)*(.16+.24*Pigment.b+.07*Pigment.g-.09*Pigment.r);
return float3(n,sqrt(saturate(1-dot(n,n))));""")
        rough=[.76,.73,.79,.76,.78,.68,.69,.74,.67,.76][k-1]
        surface.output('ROUGHNESS',1,'Coord Atlas Pigment Weather',detail+f"""
return clamp({rough}+.18*(grain.b-.5)-.14*Pigment.g-.065*Pigment.b-.20*Weather.y,.3,.91);""")
        # Lift occluded faces and dark hides in overcast light. Leave clear
        # daylight, trim, the terrain and global exposure unchanged.
        surface.output('EMISSIVE_COLOR',3,'Skin Pigment LightState Weather',"""
float3 bounce=lerp(float3(570,730,1020),float3(6100,5870,5560),LightState.r);
float tone=dot(Skin.rgb,float3(.2126,.7152,.0722));
float shadeBias=1-smoothstep(.018,.34,tone);
float3 fill=(1-LightState.r)*float3(1910,2340,2940)
    +LightState.r*Weather.r*float3(2670,3030,3340);
float3 value=bounce*(1+.37*Pigment.r)+fill*(1+.59*Pigment.r+.43*shadeBias);
return value*Skin.rgb;""")
    surface.finish()
    return mat

def install(name):
    k=list(profiles).index(name)+1
    knave=name=='CloverKnave'
    thief=name=='BellThief'
    label='Knave' if knave else name
    folder='/Game/Vale/Knave' if knave else '/Game/Vale/BellThief' if thief else base
    if knave:
        texture=ue.load_asset(base+'/T_CloverKnave')
    else:
        texture,=load(folder,'T_'+name+'.jpg',ue.TextureFactory())
        texture.set_editor_property('srgb',True)
        texture.set_editor_property('max_texture_size',2048)
        assert lib.save_loaded_asset(texture,False)
    animation='A_KnaveMotion' if knave else 'A_'+name
    opts=ue.FbxImportUI()
    for key,value in dict(automated_import_should_detect_type=False, import_as_skeletal=True,
                          mesh_type_to_import=ue.FBXImportType.FBXIT_SKELETAL_MESH,import_mesh=True,
                          import_materials=False,import_textures=False,import_animations=True,
                          create_physics_asset=False,override_animation_name=animation).items():
        opts.set_editor_property(key,value)
    data=opts.get_editor_property('skeletal_mesh_import_data')
    data.set_editor_property('vertex_color_import_option',ue.VertexColorImportOption.REPLACE)
    data.set_editor_property('normal_import_method',ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    opts.get_editor_property('anim_sequence_import_data').set_editor_property('use_default_sample_rate',True)
    objects=load(folder,'SK_'+label+'.fbx',ue.FbxFactory(),opts)
    mesh,=[o for o in objects if isinstance(o,ue.SkeletalMesh)]
    motion=ue.load_asset(folder+'/'+animation)
    assert isinstance(motion,ue.AnimSequence) and abs(motion.get_play_length()-(375 if knave else end)/30)<.005
    skeleton=mesh.get_editor_property('skeleton')
    assert motion.get_editor_property('skeleton')==skeleton
    for channel in ('Bone','Curve'):
        setting=ue.load_asset(f'/Engine/Animation/DefaultAnim{channel}CompressionSettings')
        assert setting
        motion.set_editor_property(channel.lower()+'_compression_settings',setting)
    slots=list(mesh.get_editor_property('materials'))
    assert len(slots)==2
    for slot in slots:
        key=str(slot.get_editor_property('material_slot_name'))
        assert key in ('Hide','Orchard' if thief else 'Enamel')
        trim=key!='Hide'
        matname='M_BellTrim' if thief and trim else ('M_'+label+('Trim' if trim else ''))
        slot.set_editor_property('material_interface',material(folder,matname,texture,trim,k))
    mesh.set_editor_property('materials',slots)
    assert skeletal.regenerate_lod(mesh,3,False,False)
    levels=skeletal.get_lod_count(mesh)
    assert levels==3
    for asset in (skeleton,motion,mesh): assert lib.save_loaded_asset(asset,False)
    ue.log(f'DEN_SAVED {name} {motion.get_play_length()} '+str([(skeletal.get_num_verts(mesh,i),skeletal.get_num_sections(mesh,i)) for i in range(levels)]))
for model in ('ValeWyrm','BellscarOrc','Thornshot','OrchardGuard','BriarWatch','ReedHexer','BrookSeer','ScaleWarden','CloverKnave','BellThief'):
    install(model)
ue.log('DEN_IMPORT_OK')
