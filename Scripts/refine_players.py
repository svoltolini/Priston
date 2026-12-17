"""Blender background export from the private original rigged masters. Never save in place."""
import json
from pathlib import Path
import sys
import bpy

sys.path.insert(0,str(Path(__file__).resolve().parent))
from player_motion import export_player


def textures(glb,out,hero):
    with glb.open('rb') as f:
        size = int.from_bytes(f.read(20)[12:16],'little')
        doc = json.loads(f.read(size))
        mat = next(m for m in doc['materials'] if 'normalTexture' in m)
        pbr = mat['pbrMetallicRoughness']
        for key,t in [('',pbr['baseColorTexture']),('_N',mat['normalTexture']),('_RM',pbr['metallicRoughnessTexture'])]:
            image = doc['images'][doc['textures'][t['index']]['source']]
            view = doc['bufferViews'][image['bufferView']]
            ext = {'image/png':'.png','image/jpeg':'.jpg'}[image['mimeType']]
            f.seek(28+size+view.get('byteOffset',0))
            (out/('T_'+hero+key+ext)).write_bytes(f.read(view['byteLength']))


src,stage,*looks = sys.argv[sys.argv.index('--')+1:]
for hero in looks:
    master, = Path(src).resolve().rglob(hero+'_Rigged.blend')
    out = Path(stage).resolve()/hero
    out.mkdir(parents=True,exist_ok=False)
    textures(master.with_suffix('.glb'),out,hero)
    bpy.ops.wm.open_mainfile(filepath=str(master),load_ui=False,use_scripts=False)
    scene = bpy.context.scene
    rig, = [o for o in scene.objects if o.type=='ARMATURE']
    assert not rig.get('priston_strip') and len(rig.data.bones)==21
    objects = [o for o in scene.objects if o.type=='MESH']
    body = max(objects,key=lambda o:len(o.data.vertices))
    rig.animation_data_clear()
    for act in list(bpy.data.actions):
        bpy.data.actions.remove(act)
    for b in rig.pose.bones:
        b.matrix_basis.identity()
    bpy.context.view_layer.update()
    export_player(hero,out,rig,body,objects)
    print('PLAYER_EXPORTED',hero)
