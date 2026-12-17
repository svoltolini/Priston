"""Recompile only owned effects in a checkpointed, isolated UE project."""
from pathlib import Path
import sys
import unreal as ue

project=Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
sys.path.insert(0,str(project/'Scripts'))
import weather_art as art
from Windbell import import_vale as vale

assets=art.assets
edit=art.edit
def load(key):
    obj=assets.load_asset(key)
    assert obj,key
    return obj

def texture(name):
    return load('/Game/Art/'+name)

def refresh(mat,atlas,paint):
    assert isinstance(mat,ue.Material)
    edit.delete_all_material_expressions(mat)
    graph=art.Surface(mat,atlas)
    paint(graph)
    graph.finish()
    count=edit.get_num_material_expressions(mat)
    assert count>2
    assets.set_metadata_tag(mat,"PristonFX","Spindrift-3" if mat.get_name() in ("M_Rain","M_Snow") else "Spindrift-2" if mat.get_name()=="M_River" else "Spindrift-1")
    assert assets.save_loaded_asset(mat,False)
    ue.log(f'FX_GRAPH {mat.get_path_name()} nodes={count} outputs={graph.count} atlas={atlas.get_name() if atlas else "-"}')

def run():
    if '-VFXRoofOnly' in ue.SystemLibrary.get_command_line():
        refresh(texture('M_Rain'),None,art.shower)
        refresh(texture('M_Snow'),None,art.snow)
        ue.log('PRISTON_FX_SAVED precipitation revision 3')
        return
    if '-VFXRiverOnly' in ue.SystemLibrary.get_command_line():
        atlas=texture('T_BellWater' if assets.does_asset_exist('/Game/Art/T_BellWater') else 'T_Current')
        refresh(texture('M_River'),atlas,art.river)
        ue.log('PRISTON_FX_SAVED river revision 2')
        return
    source=project/'Saved'/'VFXSource'/'T_Spindrift.tga'
    assert source.is_file()
    job=ue.AssetImportTask()
    for k,v in dict(filename=str(source),automated=True,replace_existing=True,
                    destination_path='/Game/Art',destination_name='T_Spindrift',factory=ue.TextureFactory()).items():
        job.set_editor_property(k,v)
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([job])
    spray=texture("T_Spindrift")
    assert isinstance(spray,ue.Texture2D)
    spray.set_editor_property('compression_settings',ue.TextureCompressionSettings.TC_MASKS)
    spray.set_editor_property('srgb',False)
    assert assets.save_loaded_asset(spray,False)
    current=texture("T_Current")
    def optional(name,fallback):
        return texture(name) if assets.does_asset_exist('/Game/Art/'+name) else texture(fallback)
    for name,atlas,paint in (
        ("River",optional("T_BellWater","T_Current"),art.river),
        ("Spray",spray,art.spray),("Sky",current,art.sky),
        ("Rain",None,art.shower),("Snow",None,art.snow),
        ("Cobbles",optional("T_BellPaving","T_Sett"),art.cobbles)):
        refresh(texture('M_'+name),atlas,paint)
    seal=art.starwater(lambda path,name,*_:load(path+'/'+name),texture,True)
    assets.set_metadata_tag(seal,"PristonFX","Spindrift-1")
    assert assets.save_loaded_asset(seal,False)
    ue.log('FX_GRAPH '+seal.get_path_name()+' nodes='+str(edit.get_num_material_expressions(seal)))
    # Explicit refresh of existing Vale graphs. Never execute the bulk mesh importer.
    wood=load('/Game/Vale/Scenery/T_Bellwood')
    for name,paint in (('M_Spate',vale.brook),('M_Cinder',vale.flame),('M_Headland',vale.grassland)):
        refresh(load('/Game/Vale/Scenery/'+name),wood,paint)
    ue.log('PRISTON_FX_SAVED 10')
run()
