"""Fit the six supplied models to the same animation and gameplay conventions."""
from pathlib import Path
from math import pi, cos, sin
import sys, json, struct
import bpy
import numpy as np
from mathutils import Vector, Matrix
sys.path.insert(0,str(Path(__file__).parent))
from player_motion import export_player

src, out = map(Path,sys.argv[sys.argv.index('--')+1:])
out.mkdir(parents=True,exist_ok=True)
# Height in metres and joint landmarks measured in percent of the source height.
# Columns after height are the pelvis centre, shoulders, elbows, wrists and ankles.
profiles = {
    'Mage':('CourtMage',1.84,(0,0,52),[(11,0,79),(16,-1,63),(19,-4,52),(10,0,6)],
           [(-11,0,79),(-16,-1,63),(-19,-4,52),(-10,0,6)]),
    'Clerico':('Cleric',1.81,(0,1,53),[(10,0,78),(15,0,63),(16,-3,51),(8,0,6)],
           [(-10,1,78),(-15,0,63),(-16,-5,51),(-8,0,6)]),
    'knight':('Knight',1.88,(-2,1,52),[(10,-2,78),(17,-4,62),(15,-9,51),(10,-9,6)],
           [(-13,2,78),(-20,-3,62),(-21,-12,58),(-12,7,6)]),
    'archer':('Archer',1.79,(-2,2,52),[(8,-3,75),(14,-6,61),(19,-13,47),(9,-1,6)],
           [(-13,4,75),(-17,4,61),(-18,-1,49),(-11,11,6)]),
    'Orco':('Orc',1.97,(0,-3,51),[(15,-3,75),(22,-2,59),(26,-7,47),(11,-4,6)],
           [(-15,-3,75),(-22,-2,59),(-26,-7,47),(-11,-4,6)]),
    'Terroncito,':('Berserker',1.94,(3,6,52),[(17,6,76),(23,7,61),(25,3,49),(15,6,6)],
           [(-11,6,76),(-16,3,61),(-18,-8,64),(-9,9,6)])
}
hero,height,centre,left,right = profiles[src.stem]
scene = bpy.context.scene
body = max((o for o in scene.objects if o.type=='MESH'),key=lambda o:len(o.data.vertices))
body.name = hero
body.vertex_groups.clear()
body.data.transform(Matrix.Scale(height/body.dimensions.z,4))
body.data.update()
bpy.context.view_layer.update()
objects = [body]
# Retain the submitted texture data without a second lossy encoding.
with src.open('rb') as f:
    n = struct.unpack('<I',f.read(20)[12:16])[0]
    doc = json.loads(f.read(n))
    for im in doc['images']:
        v = doc['bufferViews'][im['bufferView']]
        label = '_N' if 'normal' in im['name'] else '_RM' if '_rm.' in im['name'] else ''
        ext = '.png' if im['mimeType']=='image/png' else '.jpg'
        f.seek(28+n+v.get('byteOffset',0))
        (out/('T_'+hero+label+ext)).write_bytes(f.read(v['byteLength']))

def pt(coords):
    return Vector(coords)*(height/100)

bpy.ops.object.armature_add(enter_editmode=True)
rig = bpy.context.object
rig.name = 'Armature'
rig.data.name = hero
edit = rig.data.edit_bones
edit.remove(edit[0])
def bone(label,parent,h,t):
    b = edit.new(label)
    b.head,b.tail = pt(h),pt(t)
    if parent:
        b.parent=edit[parent]
cx,cy,cz = centre
bone('root',None,(0,0,0),(0,0,6))
bone('pelvis','root',centre,(cx,cy,60))
bone('spine','pelvis',(cx,cy,60),(cx,cy,70))
bone('chest','spine',(cx,cy,70),(cx,cy,83))
bone('head','chest',(cx,cy,83),(cx,cy,98))
bone('cloak','chest',(cx,cy+7,76),(cx,cy+10,50))
bone('hem','cloak',(cx,cy+10,50),(cx,cy+13,23))
for side,sign,(sh,el,wr,ankle) in [('l',1,left),('r',-1,right)]:
    hip = (cx+sign*5.4,cy,cz)
    knee = ((hip[0]+ankle[0])/2,(cy+ankle[1])/2-2,28)
    bone('upperarm_'+side,'chest',sh,el)
    bone('lowerarm_'+side,'upperarm_'+side,el,wr)
    bone('hand_'+side,'lowerarm_'+side,wr,(wr[0],wr[1]-1,wr[2]-5))
    bone('thigh_'+side,'pelvis',hip,knee)
    bone('shin_'+side,'thigh_'+side,knee,ankle)
    bone('foot_'+side,'shin_'+side,ankle,(ankle[0],ankle[1]-8,2))
wx,wy,wz = left[2]
bone('waystone','hand_l',(wx,wy-2,wz-4),(wx,wy-2,wz-1))
bone('meridian','waystone',(wx,wy-2,wz-4),(wx+3,wy-2,wz-4))
bpy.ops.object.mode_set(mode='OBJECT')

# Fit each sleeve along its measured centre line. Connected UV islands share
# weights, including across the high-contrast seams in the travelling clothes.
mesh = body.data
xyz = np.empty(len(mesh.vertices)*3,dtype=np.float32)
mesh.vertices.foreach_get('co',xyz)
pts,remap = np.unique(np.round(xyz.reshape(-1,3),5),axis=0,return_inverse=True)
remap = remap.ravel()
x,y,z = pts.T*100/height
def fade(a,b,x):
    v = np.clip((x-a)/(b-a),0,1)
    return v*v*(3-2*v)
names = list(rig.data.bones.keys())
w = np.zeros((len(pts),len(names)))
def use(label,value):
    w[:,names.index(label)] = value
trunk = np.ones(len(pts))
edges = np.empty(2*len(mesh.edges),dtype=np.int32)
mesh.edges.foreach_get('vertices',edges)
a,b = remap[edges.reshape(-1,2)].T
a,b = np.r_[a,b],np.r_[b,a]
adj = [[] for _ in pts]
for i,j in zip(a,b):
    adj[i].append(j)
# Find hanging clothing by surface continuity below the belt. The two
# boots overlap the outer robe in a front projection.
fabric = np.zeros(len(pts),dtype=bool)
guard = np.zeros(len(pts),dtype=bool)
if hero in ('Archer','CourtMage','Knight'):
    unseen = set(np.flatnonzero(z<44))
    while unseen:
        region = [unseen.pop()]
        for i in region:
            for j in adj[i]:
                if j in unseen:
                    unseen.remove(j)
                    region.append(j)
        level = z[region].min()
        if hero=='Knight' and level>19 and y[region].min()<-16 and x[region].max()>14:
            guard[region] = True
        elif level>4.5 and (y[region].max()>16 or hero=='CourtMage' and level>10 and abs(x[region]).max()>16):
            fabric[region] = True
for side,s,(sh,el,wr,ankle) in [('l',1,left),('r',-1,right)]:
    xx = np.interp(z,[wr[2],el[2],sh[2]],[wr[0],el[0],sh[0]])
    yy = np.interp(z,[wr[2],el[2],sh[2]],[wr[1],el[1],sh[1]])
    arm = fade(-6,-2,s*(x-xx))*fade(10,6,abs(y-yy))*fade(wr[2]-10,wr[2]-6,z)*fade(sh[2]+5,sh[2]-5,z)
    rigid = np.zeros(len(pts),dtype=bool)
    if side=='r':
        if hero=='Knight': rigid=(x<-16)&(y<-8)&(z<57)
        if hero=='Berserker': rigid=(x<-14)&(y<-5)&(z>27)
        if hero=='Cleric': rigid=(x<-13)&(y<-3)&(z<48)&(z>27)
    elif hero=='Knight':
        rigid=guard | ((x>6)&(y<-7)&(z>42)&(z<59)) | ((x>14)&(y<-4)&(z>23)&(z<48))
    elif hero=='Archer':
        rigid=(x>11)&(y<-10)&(z>13)
    arm = np.where(rigid,1.,arm)
    wrist = np.where(rigid,1.,fade(wr[2]+3,wr[2]-1,z))
    fore = np.maximum(fade(el[2]+5,el[2]-4,z),wrist)
    use('upperarm_'+side,arm*(1-fore))
    use('lowerarm_'+side,arm*(fore-wrist))
    use('hand_'+side,arm*wrist)
    trunk -= arm
head = fade(81,89,z)*fade(14,9,abs(x-cx))
chest = fade(59,72,z)
waist = fade(51,62,z)
use('head',trunk*head)
use('chest',trunk*(1-head)*chest)
use('spine',trunk*(1-chest)*waist)
lower = trunk*(1-waist)
cape = fade(6,11,y-cy)*fade(12,27,z)
# Separate hems which fall past the knee from the individual boots.
if hero in ('CourtMage','Archer','Orc','Knight','Cleric'):
    flare = fade(12,16,abs(x-cx))*fade(56,36,z)
    if hero=='Knight': flare *= fade(-3,3,y)
    if hero=='Cleric': flare *= fade(9,19,z)
    cape = np.maximum(cape,flare)
    if hero=='Archer': cape=np.maximum(cape,fade(12,19,y)*fade(4,15,z))
if hero=='Berserker': cape*=.25
if hero in ('CourtMage','Knight','Archer'):
    cape = np.where(z<44,fabric.astype(float),cape)
if hero=='Orc':
    cape = fade(3,7,y)*fade(12,23,z)
if hero=='Cleric':
    cape *= fade(12,25,z)
trail = fade(55,38,z)
use('cloak',lower*cape*(1-trail))
use('hem',lower*cape*trail)
lower *= 1-cape
legs = fade(53,34,z)
use('pelvis',lower*(1-legs))
width = 1+fade(18,42,z)*(10 if hero=='Cleric' else 4)
split = fade(-width,width,x-cx)
for side,frac in [('l',split),('r',1-split)]:
    limb = lower*legs*frac
    shin = fade(33,23,z)
    foot = fade(11,4,z)
    use('thigh_'+side,limb*(1-shin))
    use('shin_'+side,limb*(shin-foot))
    use('foot_'+side,limb*foot)
degree = np.maximum(1,np.bincount(a,minlength=len(pts)))
for _ in range(12):
    for i in range(len(names)):
        w[:,i] = .4*w[:,i]+.6*np.bincount(a,weights=w[b,i],minlength=len(pts))/degree
# Give the leather soles a rigid contact patch.
for side,sign in [('l',1),('r',-1)]:
    patch = (z<5.4)&((x-cx)*sign>0)&~fabric
    if hero=='Knight':
        patch &= (y>-10)|(x>0)
    w[patch]=0
    w[patch,names.index('foot_'+side)]=1.
best = np.argsort(-w,axis=1)[:,:4]
values = np.take_along_axis(w,best,axis=1)
values[values<.002] = 0
values /= values.sum(axis=1,keepdims=True)
assert np.isfinite(values).all()
groups = [body.vertex_groups.new(name=n) for n in names]
for index,j in enumerate(remap):
    for k,value in zip(best[j],values[j]):
        if value>0:
            groups[k].add([index],float(value),'REPLACE')
body.parent = rig
body.modifiers.new('Bind','ARMATURE').object = rig

# Fit original Sunwell livery to the actual surface. The folds and the clasp
# are part of the character, so their UV-independent colours survive the FBX.
from math import atan2
palette = {'CourtMage':(.015,.095,.118),'Cleric':(.125,.038,.080),
           'Knight':(.028,.066,.145),'Archer':(.041,.113,.067),
           'Orc':(.114,.062,.026),'Berserker':(.19,.029,.023)}
def fabric(name,colour,metal=0):
    m = bpy.data.materials.new(name)
    if not m.node_tree:
        m.use_nodes=True
    bs = m.node_tree.nodes['Principled BSDF']
    bs.inputs['Base Color'].default_value = (*colour,1)
    bs.inputs['Roughness'].default_value = .76-.41*metal
    bs.inputs['Metallic'].default_value = metal
    return m
cloth = fabric('House colours',palette[hero])
edge = fabric('Hammered brass',(.59,.32,.10),.72)
piping = fabric('Border',(.30,.141,.044),.34)
bpy.context.view_layer.update()
def skin(obj,mat):
    obj.data.transform(obj.matrix_world)
    obj.matrix_world = Matrix.Identity(4)
    obj.data.materials.append(mat)
    obj.vertex_groups.new(name='chest').add(list(range(len(obj.data.vertices))),1,'REPLACE')
    obj.parent = rig
    obj.modifiers.new('Bind','ARMATURE').object = rig
    objects.append(obj)

def face(x,z):
    hit,p,*_ = body.ray_cast(pt((x,-50,z)),Vector((0,1,0)))
    return p.y if hit else pt((0,cy-10,0)).y

# A curved folded wool band with a bound hem, supported by a sun brooch.
verts,faces = [],[]
span = {'Orc':12,'Knight':9,'Cleric':8,'Berserker':11,'CourtMage':10,'Archer':8}[hero]
cols,rows = 48,16
for i in range(cols+1):
    u = 2*i/cols-1
    x0 = cx+span*u
    for j in range(rows+1):
        v = j/rows
        z0 = 76+3.7*u*u-(5.8-3*u*u)*v
        p = pt((x0,0,z0))
        p.y = face(x0,z0)-.010-.006*cos(v*3*pi+.8*u)
        verts.append(list(p))
        if i and j:
            k = len(verts)-1
            faces.append((k-rows-2,k-1,k,k-rows-1))
# Smooth out projecting fastenings while preserving the curve of the chest.
grid = np.array(verts).reshape((cols+1,rows+1,3))
depth = grid[:,:,1]
for _ in range(5):
    depth[1:-1,1:-1] = np.minimum(depth[1:-1,1:-1],.25*(depth[2:,1:-1]+depth[:-2,1:-1]+depth[1:-1,2:]+depth[1:-1,:-2]))
g = bpy.data.meshes.new('Mantle fold')
g.from_pydata(grid.reshape((-1,3)).tolist(),[],faces)
panel = bpy.data.objects.new('Travelling collar',g)
scene.collection.objects.link(panel)
skin(panel,cloth)
panel.data.materials.append(piping)
for f in g.polygons:
    f.use_smooth = True
    f.material_index = int(f.index%rows in (1,rows-2))
pin = Vector(grid[cols//2+9,rows//2])
pin.y -= .008
def disc(radius,distance,material):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=24,ring_count=10,location=pin+Vector((0,-distance,0)))
    piece=bpy.context.object
    piece.scale=(radius,.008,radius)
    bpy.context.view_layer.update()
    skin(piece,material)
disc(.036,0,edge)
disc(.031,.004,cloth)
disc(.010,.012,edge)
for i in range(8):
    a=i*pi/4
    direction=Vector((cos(a),0,sin(a)))
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=1,location=pin+Vector((0,-.013,0))+.016*direction)
    spoke=bpy.context.object
    spoke.scale=(.015 if i%2==0 else .010,.0028,.004)
    spoke.rotation_euler.y=-a
    bpy.context.view_layer.update()
    skin(spoke,edge)
export_player(hero,out,rig,body,objects)
