"""Bind the refined SunwellMage.glb and author the in-place player actions in Blender."""
from pathlib import Path
import sys
import json
import struct

import bpy
import bmesh
sys.path.insert(0,str(Path(__file__).parent))
from mathutils import Vector, Matrix
import numpy as np

src, out = map(Path, sys.argv[sys.argv.index('--')+1:])
out.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(src))
scene = bpy.context.scene
scene.render.fps = 30
objects = [o for o in scene.objects if o.type == 'MESH']
body = bpy.data.objects['Sunwell Mage']
if len(body.data.vertices) != 59047 or len(objects) != 12:
    raise ValueError('Use the refined Sunwell Mage with the separate compass and orrery.')
# Copy the embedded PBR maps directly from their GLB buffer views.
raw = src.read_bytes()
length = struct.unpack_from('<I',raw,12)[0]
doc = json.loads(raw[20:20+length])
for img in doc['images']:
    view = doc['bufferViews'][img['bufferView']]
    offset = 28+length+view.get('byteOffset',0)
    name = {'PristonMage_normal':'T_SunwellMage_N.jpg','PristonMage_rm':'T_SunwellMage_RM.jpg',
            'Traveller • base color':'T_SunwellMage.png'}[img['name']]
    (out/name).write_bytes(raw[offset:offset+view['byteLength']])
for o in objects:
    o.data.transform(o.matrix_world)
    o.parent = None
    o.matrix_world = Matrix.Identity(4)
    o.data.update()
for o in list(scene.objects):
    if o not in objects:
        bpy.data.objects.remove(o,do_unlink=True)

# Measurements use centimetres, +X to the character's left, -Y forward.
def cm(x,y,z):
    return Vector((x*.01,y*.01,z*.01))

bpy.ops.object.armature_add(enter_editmode=True)
rig = bpy.context.object
rig.name = 'Armature'
rig.data.name = 'Sunwell'
edit = rig.data.edit_bones
edit.remove(edit[0])
def bone(name,parent,a,b):
    joint = edit.new(name)
    joint.head, joint.tail = cm(*a),cm(*b)
    if parent:
        joint.parent = edit[parent]

bone('root',None,(0,0,0),(0,0,10))
bone('pelvis','root',(-2,5,96),(-2,4,109))
bone('spine','pelvis',(-2,4,109),(-2,3,127))
bone('chest','spine',(-2,3,127),(-2,2,150))
bone('head','chest',(-2,2,154),(-2,1,182))
bone('cloak','chest',(-3,16,141),(-3,24,94))
bone('hem','cloak',(-3,24,94),(-3,33,51))
for side,sh,elbow,wrist,hand,hip,knee,ankle,toe in [
    ('l',(18,-2,145),(26,-6,116),(34,-29,126),(37,-39,132),
     (8,2,96),(14,-6,52),(16,-6,11),(17,-23,4)),
    ('r',(-22,9,145),(-27,16,116),(-29,11,96),(-29,8,82),
     (-12,8,96),(-12,17,52),(-12,26,11),(-24,14,4))]:
    bone('upperarm_'+side,'chest',sh,elbow)
    bone('lowerarm_'+side,'upperarm_'+side,elbow,wrist)
    bone('hand_'+side,'lowerarm_'+side,wrist,hand)
    bone('thigh_'+side,'pelvis',hip,knee)
    bone('shin_'+side,'thigh_'+side,knee,ankle)
    bone('foot_'+side,'shin_'+side,ankle,toe)
bone('waystone','hand_l',(37.5,-37,152.2),(37.5,-37,160))
bone('meridian','waystone',(37.5,-37,152.2),(43,-37,152.2))
bpy.ops.object.mode_set(mode='OBJECT')
bones = list(rig.data.bones.keys())

def ease(a,b,v):
    f = np.clip((v-a)/(b-a),0,1)
    return f*f*(3-2*f)

def weights(obj):
    # Smooth weights across coincident vertices too, including the UV and material seams.
    mesh = obj.data
    xyz = np.empty(len(mesh.vertices)*3,dtype=np.float32)
    mesh.vertices.foreach_get('co',xyz)
    pts, remap = np.unique(np.round(xyz.reshape(-1,3),5),axis=0,return_inverse=True)
    remap = remap.ravel()
    x,y,z = pts.T*100
    def line(*keys):
        return np.interp(z,*zip(*keys))
    w = np.zeros((len(pts),len(bones)))
    def set_w(name,value):
        w[:,bones.index(name)] = value
    # The bent left sleeve projects beyond the belt. The other arm runs along the cape.
    left_edge = line((108,25),(116,20),(125,18),(136,17),(149,20))
    left = ease(left_edge-1.5,left_edge+2,x)*ease(107,114,z)*ease(155,138,z)*ease(11,3,y)
    left = np.maximum(left,ease(-14,-20,y)*ease(14,25,x)*ease(106,117,z))
    edge = line((79,-24),(96,-23),(117,-21),(138,-18),(147,-21))
    right = ease(edge+1,edge-2,x)*ease(77,86,z)*ease(155,138,z)*ease(25,17,y)
    right = np.where(z<110,((x<-22.8)&(y>2)&(y<20.7)&(z>78)).astype(float),right)
    for side,arm,fore,wrist in [
        ('l',left,ease(-1,-15,y)*ease(140,120,z)+ease(137,124,z)*.45,
         ease(-24,-34,y)),('r',right,ease(124,107,z),ease(100,92,z))]:
        fore = np.maximum(np.minimum(fore,1),wrist)
        set_w('hand_'+side,arm*wrist)
        set_w('lowerarm_'+side,arm*(fore-wrist))
        set_w('upperarm_'+side,arm*(1-fore))
    core = 1-left-right
    head = ease(151,162,z)
    chest = ease(112,137,z)
    waist = ease(98,119,z)
    set_w('head',core*head)
    set_w('chest',core*(1-head)*chest)
    set_w('spine',core*(1-chest)*waist)
    lower = core*(1-waist)
    # The rear fabric shares vertices with the coat. Let the back follow two
    # cloth joints and transfer the split front panels to the nearest thigh.
    back = line((48,26),(63,21),(85,18),(110,16),(138,14))-.010*(x+2)**2
    cape = ease(back-2,back+5,y)*ease(46,52,z)*ease(119,87,z)
    cape = np.maximum(cape,ease(45,50,z)*ease(56,49,z)*ease(8,17,y)*ease(19,26,abs(x)))
    if obj!=body:
        cape = np.ones_like(z)
    if obj==body:
        # The trailing cape overlaps the trousers in projection. Isolate its
        # connected lower panel on the surface instead of cutting at a plane.
        edges = np.empty(2*len(mesh.edges),dtype=np.int32)
        mesh.edges.foreach_get('vertices',edges)
        a,b = remap[edges.reshape(-1,2)].T
        adj = [[] for _ in pts]
        for i,j in zip(a,b):
            adj[i].append(j)
            adj[j].append(i)
        def island(seed,limit):
            chosen = np.zeros(len(pts),dtype=bool)
            queue = [int(seed)]
            chosen[seed] = True
            for i in queue:
                for j in adj[i]:
                    if not chosen[j] and z[j]<limit:
                        queue.append(j)
                        chosen[j] = True
            return chosen
        fabric = island(np.argmin((z-53)**2+(y-35)**2+x*x),84)
        cape = np.where(z<80,fabric.astype(float),cape)
        cape = np.where(fabric,1.,cape)
    hem = ease(103,78,z)
    set_w('cloak',lower*cape*(1-hem))
    set_w('hem',lower*cape*hem)
    trouser = lower*(1-cape)
    legs = ease(98,62,z)
    set_w('pelvis',trouser*(1-legs))
    split = ease(-1.5-ease(48,77,z)*11,2.5+ease(48,77,z)*10,x)
    split = np.where(z<48,(x>2).astype(float),split)
    for hand,s in [('l',split),('r',1-split)]:
        leg = trouser*legs*s
        knee,ankle = ease(59,44,z),ease(18,7,z)
        set_w('thigh_'+hand,leg*(1-knee))
        set_w('shin_'+hand,leg*(knee-ankle))
        set_w('foot_'+hand,leg*ankle)
    if obj==body:
        a,b = np.r_[a,b],np.r_[b,a]
        degree = np.maximum(1,np.bincount(a,minlength=len(pts)))
        for _ in range(15):
            for i in range(w.shape[1]):
                w[:,i] = .38*w[:,i]+.62*np.bincount(a,weights=w[b,i],minlength=len(pts))/degree
    # Keep four normalised influences for the engine's standard skinning path.
    best = np.argsort(-w,axis=1)[:,:4]
    best_w = np.take_along_axis(w,best,axis=1)
    best_w[best_w<.002] = 0
    best_w /= best_w.sum(axis=1,keepdims=True)
    assert np.isfinite(best_w).all()
    groups = [obj.vertex_groups.new(name=n) for n in bones]
    for index,j in enumerate(remap):
        for k,value in zip(best[j],best_w[j]):
            if value>0:
                groups[k].add([index],float(value),'REPLACE')

# Free the fingers and inside of the trailing sleeve from the reconstructed
# coat. Keep the two surfaces in place and weight each side of the seam.
bm = bmesh.new()
bm.from_mesh(body.data)
bmesh.ops.remove_doubles(bm,verts=list(bm.verts),dist=.00001)
def sleeve(point):
    x,y,z = point*100
    return x<-22.8 and 2<y<20.7 and 78<z<115
cut = [e for e in bm.edges if all(v.co.z<1.12 for v in e.verts) and
       sleeve(e.verts[0].co)!=sleeve(e.verts[1].co)]
bmesh.ops.delete(bm,geom=cut,context='EDGES')
# Cap both the sleeve and the inner lining before assigning their weights.
lining = bpy.data.materials.new('Lining')
lining.diffuse_color = (.035,.026,.021,1.)
if not lining.node_tree:
    lining.use_nodes = True
lining.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = lining.diffuse_color
body.data.materials.append(lining)
patched = bmesh.ops.holes_fill(bm,edges=[e for e in bm.edges if e.is_boundary],sides=0)['faces']
for face in patched:
    face.material_index = 4
bmesh.ops.triangulate(bm,faces=list(patched))
bm.to_mesh(body.data)
bm.free()

for o in objects:
    if o==body or o.name.startswith('Starwater'):
        weights(o)
    else:
        group = o.vertex_groups.new(name='waystone' if o.name=='Waystone' else 'meridian')
        group.add(list(range(len(o.data.vertices))),1.,'REPLACE')
    o.parent = rig
    o.modifiers.new('Bind','ARMATURE').object = rig

from player_motion import export_player
export_player('SunwellMage', out, rig, body, objects)
