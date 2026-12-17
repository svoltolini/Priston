"""Independent, read-only reload. A shader or missing package error still fails the cook."""
import unreal as ue
db=ue.get_editor_subsystem(ue.EditorAssetSubsystem)
for folder,names in [('Art','River Spray Rain Snow Sky Cobbles Starwater'),('Vale/Scenery','Spate Cinder Headland')]:
    for name in names.split():
        mat=db.load_asset('/Game/'+folder+'/M_'+name)
        assert mat and db.get_metadata_tag(mat,'PristonFX')==('Spindrift-3' if name in ('Rain','Snow') else 'Spindrift-2' if name=='River' else 'Spindrift-1'),name
        assert ue.MaterialEditingLibrary.get_num_material_expressions(mat)>2
        if name=='Spray':
            assert any(t.get_name()=='T_Spindrift' for t in ue.MaterialEditingLibrary.get_used_textures(mat))
        ue.log('FX_RELOADED '+mat.get_path_name())
ue.log('PRISTON_FX_VERIFIED 10')
