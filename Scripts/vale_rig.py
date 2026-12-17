"""Build the Windbell monsters in Blender from vale_reduce.py output.
Arguments: directory with numbered npz/jpg pairs, output directory, source number.
The coordinate tables are measured in hundredths of each original Tripo export.
"""
import sys
from pathlib import Path
from math import sin, cos, pi, radians
import bpy
import numpy as np
from mathutils import Euler, Vector

inputs, output, number = sys.argv[sys.argv.index('--')+1:]
i = int(number)
output = Path(output)
output.mkdir(parents=True,exist_ok=True)
src = np.load(Path(inputs)/f'{i}.npz')
names = ['OrchardGuard','Thornshot','BriarWatch','BellscarOrc','ReedHexer',
         'ValeWyrm','BrookSeer','ScaleWarden','CloverKnave']
name = names[i-1]
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.fps = 30
# Positive X points to the viewer's right. Each profile has a separate stance.
# yaw, hips, neck, shoulder / elbow / wrist / knee / heel on either side.
profiles = {
1:(0,(5,1,48),(5,-1,73),[(-8,1,69),(-15,8,56),(-21,8,42),(-5,-1,24),(-11,0,7)],
   [(18,2,69),(25,5,56),(28,-3,45),(15,-1,24),(21,0,7)]),
2:(0,(3,-3,48),(3,-6,74),[(-9,2,69),(-16,0,54),(-22,-5,42),(-6,-2,24),(-11,0,7)],
   [(16,-6,69),(23,-7,55),(27,-11,41),(13,-8,24),(19,-10,7)]),
3:(0,(2,0,42),(2,-1,64),[(-9,0,61),(-17,0,50),(-22,-8,51),(-6,-2,21),(-11,0,6)],
   [(13,1,61),(21,0,48),(24,-4,35),(11,-2,21),(16,0,6)]),
4:(0,(0,1,49),(0,-4,78),[(-18,1,75),(-25,0,58),(-29,-3,42),(-10,-1,24),(-14,0,7)],
   [(18,1,75),(26,0,58),(29,-3,42),(10,-1,24),(14,0,7)]),
5:(0,(0,0,32),(0,-1,46),[(-11,0,46),(-16,0,37),(-21,-1,31),(-7,-1,15),(-10,0,4)],
   [(11,0,46),(16,0,37),(21,-1,31),(7,-1,15),(10,0,4)]),
7:(30,(1,-9,48),(-1,-15,75),[(-12,-12,72),(-19,-18,58),(-21,-32,61),(-13,-17,25),(-15,-10,7)],
   [(14,-11,72),(21,-14,59),(17,-29,65),(13,-14,24),(15,-3,7)]),
8:(-26,(-7,-8,46),(-5,-14,72),[(-15,-6,66),(-19,2,52),(-26,-3,44),(-17,2,24),(-14,4,6)],
   [(4,-14,67),(11,-10,53),(11,-22,44),(0,-16,25),(6,-15,6)]),
9:(0,(0,0,46),(0,-2,72),[(-12,0,67),(-20,1,54),(-25,-2,39),(-10,-2,23),(-14,0,6)],
   [(12,0,67),(20,1,54),(25,-2,39),(10,-2,23),(14,0,6)])}
dragon = i == 6
if dragon:
    yaw,hip,neck = 25,(-3,13,36),(-3,-21,55)
else:
    yaw,hip,neck,right,left = profiles[i]
origin = np.array([*hip[:2],0.],dtype=float)
if dragon: origin[1]=0
pts = src['points'][:,[0,2,1]].astype(float)*[100,-100,100]
c,s=cos(radians(yaw)),sin(radians(yaw))
rot = np.array([[c,s,0],[-s,c,0],[0,0,1]])
pts=pts@rot
pts[:,2]-=pts[:,2].min()
unique,first,reverse = np.unique(np.round(pts,5),axis=0,return_index=True,return_inverse=True)
pts=pts[first]
faces=reverse.ravel()[src['faces']]
# A UV seam can collapse to a single edge. Remove collapsed or duplicate
# triangles before Blender computes normals, preserving the original loop UVs.
sorted_faces=np.sort(faces,axis=1)
keep=np.flatnonzero((np.diff(sorted_faces,axis=1)>0).all(axis=1))
_,group=np.unique(sorted_faces[keep],axis=0,return_index=True)
keep=keep[np.sort(group)]
used,remapped=np.unique(faces[keep].ravel(),return_inverse=True)
pts=pts[used]
first=first[used]
faces=remapped.reshape(-1,3)
x,y,z=pts.T
cx,cy,cz=hip
# Skeleton. A head, a short neck, a moving chest and independently planted feet.
bpy.ops.object.armature_add(enter_editmode=True)
rig=bpy.context.object
rig.name='ValeRoot'
rig.data.name=name+'Rig'
edit=rig.data.edit_bones
edit.remove(edit[0])
def V(p): return Vector((np.asarray(p)-origin)*.01)
def joint(label,parent,a,b):
    bone=edit.new(label)
    bone.head,bone.tail=V(a),V(b)
    if parent: bone.parent=edit[parent]
joint('Hips',None,hip,(cx,cy,cz+6))
if dragon:
    joint('Chest','Hips',(-3,7,39),(-3,-12,46))
    joint('Neck','Chest',(-3,-14,46),neck)
    joint('Head','Neck',neck,(-3,-38,65))
    for label,sign in [('R',-1),('L',1)]:
        for part,base,h,k,ank in [
            ('Front','Chest',(-3+sign*10,-14,41),(-3+sign*11,-13,24),(-3+sign*13,-26,6)),
            ('Hind','Hips',(-3+sign*10,16,35),(-3+sign*11,25,15),(-3+sign*12,19,6))]:
            joint(part+label,base,h,k)
            joint(part+'Shin'+label,part+label,k,ank)
            joint(part+'Foot'+label,part+'Shin'+label,ank,(ank[0],ank[1]-8,2))
        joint('Wing'+label,'Chest',(-3+sign*11,-8,45),(-3+sign*27,-10,53))
        joint('Tip'+label,'Wing'+label,(-3+sign*27,-10,53),(-3+sign*45,-6,37))
    path=[(-3,21,33),(9,38,16),(30,45,6),(33,24,3),(25,-8,2)]
else:
    joint('Chest','Hips',(cx,cy,cz+4),neck)
    joint('Head','Chest',neck,(neck[0],neck[1],92))
    for label,sign,(sh,el,wr,k,ank) in [('R',-1,right),('L',1,left)]:
        joint('Arm'+label,'Chest',sh,el)
        joint('Fore'+label,'Arm'+label,el,wr)
        joint('Hand'+label,'Fore'+label,wr,(wr[0],wr[1]-2,wr[2]-6))
        joint('Thigh'+label,'Hips',(cx+sign*6,cy,cz-2),k)
        joint('Shin'+label,'Thigh'+label,k,ank)
        joint('Foot'+label,'Shin'+label,ank,(ank[0],ank[1]-8,2))
    path={7:[(1,0,38),(8,17,26),(15,37,18),(22,56,10)],
          8:[(-7,1,38),(8,14,20),(25,23,10),(47,26,10)]}.get(i,[])
for j,(p,q) in enumerate(zip(path,path[1:])):
    joint('Tail'+str(j),'Hips' if not j else 'Tail'+str(j-1),p,q)
bpy.ops.object.mode_set(mode='OBJECT')
bones=list(rig.data.bones.keys())
# Distance fields on the welded surface, smoothed across neighbouring edges.
weights=np.zeros((len(pts),len(bones)),dtype=float)
def set_w(label,value): weights[:,bones.index(label)]=value
def fade(a,b,v):
    t=np.clip((v-a)/(b-a),0,1)
    return t*t*(3-2*t)
def segment(a,b):
    v=np.array(b)-np.array(a)
    d=pts-np.array(a)
    t=np.clip((d*v).sum(1)/(v*v).sum(),0,1)
    return np.linalg.norm(d-v*t[:,None],axis=1),t
def section(label,a,b,c,base):
    da,ta=segment(a,b)
    db,tb=segment(b,c)
    lower=fade(-3,3,da-db+4*(ta+tb-1))
    lower=lower*base
    set_w(label[0],base-lower)
    set_w(label[1],lower)
def rigid(label,mask):
    weights[mask,:]=0
    weights[mask,bones.index(label)]=1
def region(mask,start):
    # Follow the surface, so a nearby toe cannot borrow weights from the hand.
    edges=np.vstack([faces[:,[0,1]],faces[:,[1,2]],faces[:,[2,0]]])
    adj=[[] for _ in x]
    for a,b in edges[mask[edges].all(axis=1)]:
        adj[a].append(b); adj[b].append(a)
    active=np.zeros(len(pts),bool)
    queue=[np.argmin(np.linalg.norm(pts-start,axis=1))]
    active[queue[0]]=True
    for a in queue:
        for b in adj[a]:
            if not active[b]:
                active[b]=True
                queue.append(b)
    return active
if not dragon:
    head=fade(neck[2]-3,neck[2]+5,z)
    if i==5: head=np.maximum(head,fade(-2,-6,y)*fade(31,38,z)*fade(16,10,abs(x)))
    chest=fade(cz+1,neck[2]-5,z)
    legs=fade(cz-3,cz-17,z)
    if i==5: legs=fade(22,12,z)
    if i==7: legs*=fade(6,13,abs(x-cx))+fade(23,16,z)*fade(13,6,abs(x-cx))
    tail=np.zeros(len(x))
    if path:
        tail=fade(cy+8,cy+18,y)*fade(cz+1,cz-9,z)
        if i==8: tail*=fade(4,14,x)
        t=fade(4,24,y) if i==7 else fade(-2,16,x)
        e=fade(23,46,y) if i==7 else fade(16,35,x)
        set_w('Tail0',tail*(1-t))
        set_w('Tail1',tail*t*(1-e))
        set_w('Tail2',tail*e)
    arm_total=0
    fixed={}
    for label,sign,(sh,el,wr,k,ank) in [('R',-1,right),('L',1,left)]:
        d1,t1=segment(sh,el)
        d2,t2=segment(el,wr)
        nearest=np.minimum(d1,d2)
        side=sign*(x-cx)
        arm=fade(5,11,side)*fade(13,6,nearest)*fade(sh[2]+7,sh[2]-3,z)
        hand=fade(11,5,np.linalg.norm(pts-wr,axis=1))*fade(8,14,side)
        if i==4: arm=fade(12,19,side)*fade(15,9,nearest)*fade(83,73,z)
        if i==5: arm*=fade(14,19,side)
        fixed[label]=np.zeros(len(x),bool)
        if sign<0:
            if i==1: fixed[label]=(x<-18)&(z<43)&(z>10)
            if i==2:
                arc=region(((x<-14)|(y>10))&(z<70)&(z>16),(-30,-30,64))
                fixed[label]=arc&((z<42)|(y<-9)|(y>9)|(x<-25))
            if i==3: fixed[label]=((abs(x+19.6+.056*z)<3.)&(abs(y+4.5+.063*z)<3.5)&(z>=7))|((x<-19)&(z>42)&(y<-2))
            if i==7: fixed[label]=region((x<-12)&(z>11),(-26,-34,70))&(y<-21)
            if i==8: fixed[label]=region((x<-18)&(z>10),(-40,-8,75))&((x<-24)|(z<45))
        else:
            if i==1: fixed[label]=region(x>17,(34,-10,40))&((z<47)|(y<-1)|(x>32))
            if i==8: fixed[label]=(x>-3)&(y<-17)&(z>24)&(z<54)
        fixed[label] |= (side>abs(wr[0]-cx)-3.2)&(z<wr[2]-1)&(z>wr[2]-12)&(abs(y-wr[1])<8)
        grip=fade(.61,1,t2)*fade(13,6,d2)
        arm=np.maximum(hand,arm)*(1-tail)
        arm_total+=arm
        section(('Arm'+label,'Fore'+label),sh,el,wr,arm*(1-grip))
        set_w('Hand'+label,arm*grip)
    trunk=np.clip(1-tail-arm_total,0,1)
    set_w('Head',head*trunk)
    set_w('Chest',chest*(1-head)*trunk)
    set_w('Hips',(1-chest)*(1-head)*(1-legs)*trunk)
    for label,sign,(sh,el,wr,k,ank) in [('R',-1,right),('L',1,left)]:
        side=fade(-2,2,(x-cx)*sign)
        if i==8: side=fade(-2,2,(x-cx-.35*(y-cy))*sign)
        leg=trunk*legs*side
        foot=fade(ank[2]+3,ank[2]-2,z)
        shin=fade(k[2]+5,k[2]-5,z)
        set_w('Thigh'+label,leg*(1-shin))
        set_w('Shin'+label,leg*shin*(1-foot))
        set_w('Foot'+label,leg*foot)
        rigid('Hand'+label,fixed[label])
else:
    # Separate the folded inner wing from the foreleg and the low curled tail.
    d=abs(x-cx)
    wing=fade(11,19,d)*fade(11,22,z)*fade(21,9,y)
    tail=np.maximum(fade(21,33,y)*fade(35,20,z),fade(16,21,x)*fade(18,7,z))
    tail=np.maximum(tail,fade(9,5,z)*fade(15,23,x))
    for j,val in enumerate((1-fade(30,42,y),fade(30,42,y)*fade(33,15,x),fade(17,31,x)*fade(19,38,y),fade(35,17,y)*fade(11,23,x))):
        set_w('Tail'+str(j),val*tail)
    wing*=1-tail
    torso=(1-wing)*(1-tail)
    front=fade(5,-5,y)
    leg=fade(39,24,z)*fade(3,9,d)*torso
    for label,sign in [('R',-1),('L',1)]:
        side=fade(-2,2,sign*(x-cx))
        tip=fade(21,33,d)
        set_w('Wing'+label,side*wing*(1-tip))
        set_w('Tip'+label,side*wing*tip)
        for part,t,level in [('Front',front,22),('Hind',1-front,15)]:
            shin=fade(level+6,level-3,z)
            ankle=fade(10,4,z)
            set_w(part+label,leg*side*t*(1-shin))
            set_w(part+'Shin'+label,leg*side*t*shin*(1-ankle))
            set_w(part+'Foot'+label,leg*side*t*ankle)
    torso-=leg
    snout=fade(51,63,z)*fade(-8,-25,y)
    throat=fade(40,53,z)*fade(-4,-18,y)
    set_w('Head',torso*snout)
    set_w('Neck',torso*throat*(1-snout))
    set_w('Chest',torso*(1-throat)*(1-snout)*front)
    set_w('Hips',torso*(1-throat)*(1-snout)*(1-front))
edges=np.vstack([faces[:,[0,1]],faces[:,[1,2]],faces[:,[2,0]]])
a,b=np.concatenate([edges,edges[:,::-1]]).T
degree=np.maximum(np.bincount(a,minlength=len(pts)),1)
for iteration in range(4):
    weights=.48*weights+.52*np.stack([np.bincount(a,weights[b,j],minlength=len(pts))/degree for j in range(len(bones))],axis=1)
if not dragon:
    for label in ('R','L'): rigid('Hand'+label,fixed[label])
    if i==3:
        # The upright trim touches the boot in the source. Release its tip
        # from the foot at ground level by keeping the full shaft on the palm.
        seam=(x<-17.5)&(z<7)&(abs(y+4.4+.05*z)<1.85)
        rigid('HandR',seam)
        cut=(seam[faces].any(1))&(z[faces].max(1)<8)&(~seam[faces].all(1))&((x[faces].max(1)>-17.5)|(y[faces].min(1)<-6.25))
        faces=faces[~cut]
        keep=keep[~cut]
    if i==5: rigid('Head',(abs(x)<13)&(y<-7)&(z>35))
top=np.argsort(-weights,axis=1)[:,:4]
influence=np.take_along_axis(weights,top,axis=1)
influence[influence<.01]=0
assert np.all(influence.sum(1)>0)
influence/=influence.sum(1,keepdims=True)
# Place an enamel wind rose against the front of the chest. The raised brass
# rim and four petal inlays share one flat-colour material slot.
accent=[(0.1,.63,.34),(.89,.29,.058),(.44,.24,.72),(.83,.13,.045),
        (.03,.74,.68),(.17,.81,1),(.02,.59,.92),(.88,.23,.056),(.26,.68,.07)][i-1]
badge_bone='Head' if i==5 else 'Chest'
bx,bz={1:(5,59),2:(3,60),3:(2,54),4:(0,64),5:(0,69),6:(-3,41),7:(1,60),8:(-7,58),9:(0,58)}[i]
near=((x-bx)**2+(z-bz)**2<3.2**2)
by=np.min(y[near])-.35
scale=2.3 if i==5 else 3.5 if dragon else 3.05
verts=((pts-origin)*.01).tolist()
tri=faces.tolist()
rims=[]
def bead(center,r,angle,tint,sides=12):
    start=len(verts)
    for j in range(7):
        for k in range(sides):
            v=pi*j/6; u=2*pi*k/sides
            dx,dy,dz=r[0]*cos(u)*sin(v),r[1]*sin(u)*sin(v),r[2]*cos(v)
            p=V(np.array([bx,by,bz])+scale*(np.array(center)+[dx*cos(angle)-dz*sin(angle),dy,dx*sin(angle)+dz*cos(angle)]))
            verts.append(tuple(p))
    for j in range(6):
        for k in range(sides):
            a=start+j*sides+k; b=start+j*sides+(k+1)%sides
            if j: tri.append((a,a+sides,b)); rims.append(tint)
            if j!=5: tri.append((b,a+sides,b+sides)); rims.append(tint)
gold=(.98,.54,.105)
bead((0,.18,0),(1,.41,1),0,gold,20)
bead((0,-.032,0),(.86,.28,.86),0,(.012,.046,.06),20)
for side in range(4):
    u=side*pi*.5+.23
    bead((.45*cos(u),-.30,.45*sin(u)),(.32,.13,.133),u,accent)
bead((0,-.41,0),(.212,.13,.212),0,(1,.91,.58))
mesh=bpy.data.meshes.new(name)
mesh.from_pydata(verts,[],tri)
assert not mesh.validate(verbose=True)
mesh.update()
body=bpy.data.objects.new(name,mesh)
scene.collection.objects.link(body)
for label in bones: body.vertex_groups.new(name=label)
for k,row in enumerate(top):
    for j,g in enumerate(row):
        if influence[k,j]: body.vertex_groups[int(g)].add([k],float(influence[k,j]),'REPLACE')
body.vertex_groups[badge_bone].add(list(range(len(pts),len(verts))),1,'REPLACE')
body.parent=rig
mod=body.modifiers.new('Vale motion','ARMATURE')
mod.object=rig
# Preserve the original UV per corner across the weld.
uv=mesh.uv_layers.new(name='UVMap')
coords=np.zeros((len(tri)*3,2),'f')
coords[:len(faces)*3]=src['uv'][src['faces'][keep].ravel()]
coords[:,1]=1-coords[:,1]
uv.uv.foreach_set('vector',coords.ravel())
def material(title):
    mat=bpy.data.materials.new(title)
    if not mat.node_tree: mat.use_nodes=True
    mesh.materials.append(mat)
    return mat.node_tree,mat.node_tree.nodes.get('Principled BSDF')
tree,bs=material('Hide')
tex=tree.nodes.new('ShaderNodeTexImage')
image=bpy.data.images.load(str(Path(inputs)/f'{i}.jpg'))
image.name='T_'+name
image.pack()
(output/('T_'+name+'.jpg')).write_bytes((Path(inputs)/f'{i}.jpg').read_bytes())
tex.image=image
tree.links.new(tex.outputs['Color'],bs.inputs['Base Color'])
bs.inputs['Roughness'].default_value=.79
tree,bs=material('Enamel')
attr=mesh.color_attributes.new(name='Dye',type='BYTE_COLOR',domain='CORNER')
rgba=np.ones((len(tri)*3,4),'f')
rgba[len(faces)*3:,:3]=np.repeat(rims,3,axis=0)
attr.data.foreach_set('color',rgba.ravel())
dye=tree.nodes.new('ShaderNodeVertexColor')
dye.layer_name='Dye'
tree.links.new(dye.outputs['Color'],bs.inputs['Base Color'])
bs.inputs['Roughness'].default_value=.32
for p in mesh.polygons:
    p.use_smooth=True
    if p.index>=len(faces): p.material_index=1
mesh.update()
normals=src['normals'][:,[0,2,1]]*[1,-1,1]@rot
mesh.normals_split_custom_set_from_vertices(list(normals[first])+[(0,0,0)]*(len(verts)-len(pts)))
# Six sampled actions share a 30 Hz timeline with Priston.
clips=[('Watch',90),('Patrol',24),('Strike',36),('Cast',36),('Stagger',12),('Fall',30)]
inv={b.name:b.matrix_local.inverted() for b in rig.data.bones}
axes={b.name:b.matrix_local.to_quaternion() for b in rig.data.bones}
def pose(label,x=0,y=0,z=0,shift=None):
    p=rig.pose.bones[label]
    q=axes[label]
    p.rotation_quaternion=q.inverted()@Euler(tuple(map(radians,(x,y,z)))).to_quaternion()@q
    p.keyframe_insert(data_path='rotation_quaternion')
    if shift is not None: p.location=q.inverted()@Vector(shift)
def ease(t):
    t=max(0,min(1,t))
    return t*t*(3-2*t)
# Correct height from the actual deformed mesh, including long tails.
homog=np.column_stack(((pts-origin)*.01,np.ones(len(pts))))
floor={}
def contact(clip,t):
    hips=rig.pose.bones['Hips']
    if (clip,t) not in floor:
        bpy.context.view_layer.update()
        rows=np.array([(rig.pose.bones[n].matrix@inv[n]).row[2][:] for n in bones])
        h=np.einsum('ijk,ij,ik->i',rows[top],influence,homog)
        floor[clip,t]=float(np.min(h))
    hips.location-=axes['Hips'].inverted()@Vector((0,0,floor[clip,t]))
    hips.keyframe_insert(data_path='location')
def animate(clip,t):
    phase=2*pi*t
    def peak(start,high,end):
        return ease((t-start)/(high-start))-ease((t-high)/(end-high))
    wait=clip=='Watch'; walk=clip=='Patrol'
    breath=sin(2*phase) if wait else 0
    look=(peak(.06,.24,.47)-.69*peak(.50,.71,.94)) if wait else 0
    step=sin(phase) if walk else 0
    bob=(1-cos(phase*2)) if walk else 0
    wind=peak(.01,.35,.56) if clip=='Strike' else 0
    hit=peak(.34,.56,.98) if clip=='Strike' else 0
    cast=peak(0,.42,.69) if clip=='Cast' else 0
    fire=peak(.37,.56,1) if clip=='Cast' else 0
    hurt=peak(0,.34,1) if clip=='Stagger' else 0
    fall=ease((t-.08)/.57) if clip=='Fall' else 0
    sink=ease((t-.36)/.60) if clip=='Fall' else 0
    if dragon:
        pose('Hips',5*wind-6*hit+8*fall,2*step,3*step,(.014*step,.02*wind-.042*hit,0))
        pose('Chest',1.5*breath+4*wind+8*hit-10*cast+7*fire-8*hurt+19*fall,2*step,3*look+4*wind-6*hit)
        pose('Neck',3*breath-18*wind+16*hit-19*cast+10*fire+10*hurt+22*sink,3*look,-10*look)
        pose('Head',-3*breath+7*wind-6*hit+11*cast-9*fire-14*hurt+13*sink,-4*look,-11*look)
        for label,side in [('R',-1),('L',1)]:
            pose('Wing'+label,6*wind+8*fall,side*(4*breath+3*step-19*cast-24*wind+8*fire+9*hurt+14*sink),side*(4*look+11*hit))
            pose('Tip'+label,0,side*(5*breath-14*wind+13*hit-9*cast+10*sink),side*10*fall)
            for part,sg in [('Front',side),('Hind',-side)]:
                lift=max(0,sg*cos(phase)) if walk else 0
                pose(part+label,-15*sg*step-13*lift-15*fall)
                pose(part+'Shin'+label,25*lift+37*fall)
                pose(part+'Foot'+label,8*sg*step-10*lift-16*fall)
    else:
        force={1:1.,2:.69,3:.7,4:1.12,5:.58,7:.48,8:.72,9:1.05}[i]
        pose('Hips',0,1.8*step,4*step+6*wind-7*hit,
             (.012*step,.021*wind-.03*hit+.022*hurt-.07*fall,-.006*bob))
        pose('Chest',1.9*breath-9*wind+16*hit-7*cast+11*fire-14*hurt+47*sink,
             -5*wind+6*hit+7*fall, -9*step-3*look-16*wind+21*hit+8*cast-13*fire)
        pose('Head',-2*breath+3*wind-7*hit-7*cast+4*fire-9*hurt+23*sink,4*look-5*sink,
             -17*look+12*wind-14*hit+4*step)
        for label,side in [('R',-1),('L',1)]:
            lift=max(0,side*cos(phase)) if walk else 0
            stride=18 if i==7 else 23
            pose('Thigh'+label,-stride*side*step-16*lift-9*wind-5*hit-8*cast-12*fall,side*2*hit)
            pose('Shin'+label,33*lift+17*wind+9*hit+14*cast+91*fall)
            pose('Foot'+label,15*side*step-12*lift-8*wind-5*hit-7*cast-42*fall)
            if side<0:
                sweep=28*wind-61*hit
                pose('Arm'+label,force*(side*18*step+sweep)+11*hurt-8*fall-(38 if i==2 else 25)*cast-47*fire,
                     16*wind-9*hit+10*cast,12*wind-23*hit+8*cast-17*fire)
                pose('Fore'+label,force*(-3*breath-22*wind+13*hit)-12*hurt-15*cast+6*fire+14*fall,3*step)
                pose('Hand'+label,-4*wind+11*hit+7*fire)
            else:
                pose('Arm'+label,force*(side*18*step-21*wind+16*hit)-35*cast-26*fire+7*hurt-6*fall,
                     -6*wind-13*cast,-5*wind+14*hit-10*cast)
                pose('Fore'+label,force*(2*breath-9*wind+7*hit)-16*cast+8*fire-12*hurt+10*fall)
                pose('Hand'+label,-7*cast+9*fire)
    for j in range(len(path)-1):
        sway=sin(phase-j*.52) if walk or wait else sin(-j*.52)
        pose('Tail'+str(j),.9*breath+1.5*step+2*fire,1.5*step, (3 if dragon else 6)*sway+5*wind-8*hit-6*sink)
    contact(clip,t)
bpy.ops.object.select_all(action='DESELECT')
body.select_set(True); rig.select_set(True)
bpy.context.view_layer.objects.active=rig
scene.frame_start=0
scene.frame_end=sum(n+1 for _,n in clips)-1
frame=0
for clip,length in clips:
    scene.timeline_markers.new(clip,frame=frame)
    for k in range(length+1):
        scene.frame_set(frame)
        animate(clip,k/length)
        frame+=1
scene.frame_set(0)
rig.animation_data.action.name=name
bpy.ops.wm.save_as_mainfile(filepath=str(output/(name+'.blend')))
bpy.ops.export_scene.fbx(filepath=str(output/('SK_'+name+'.fbx')),use_selection=True,
    object_types={'ARMATURE','MESH'},add_leaf_bones=False,mesh_smooth_type='FACE',
    bake_anim_use_nla_strips=False,bake_anim_use_all_actions=False,bake_anim_simplify_factor=0,
    axis_forward='-Y',axis_up='Z',path_mode='STRIP')
bpy.data.actions.remove(rig.animation_data.action)
for j,(clip,length) in enumerate(clips,1):
    rig.animation_data.action=None
    for k in range(length+1):
        scene.frame_set(k)
        animate(clip,k/length)
    action=rig.animation_data.action
    action.name=f'{j:02} {clip}'
    action.use_fake_user=True
scene.frame_set(0)
bpy.ops.export_scene.gltf(filepath=str(output/(name+'.glb')),use_selection=True,
    export_format='GLB',export_animation_mode='ACTIONS',export_rest_position_armature=True)
print('VALE_EXPORT',name,len(verts),len(tri),len(bones),frame,'badge',by,flush=True)
