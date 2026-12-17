"""Clover Knave motion for the original 15-bone Windbell rig. Blender 5.3.
Open the .blend produced by vale_rig.py, then pass a new export directory and a directory with the four animation-only Mixamo FBXs after --.
Distances below use centimetres in the one-metre authoring space. Forward is -Y.
"""
from math import cos, sin, radians, pi, sqrt
from pathlib import Path
import sys

import bpy
import numpy as np
from mathutils import Euler, Matrix, Quaternion, Vector

out, motion_dir = map(Path, sys.argv[sys.argv.index('--')+1:])
out.mkdir(parents=True, exist_ok=True)
scene = bpy.context.scene
rig = bpy.data.objects['ValeRoot']
body = bpy.data.objects['CloverKnave']
assert body.find_armature() == rig
assert Path(bpy.data.filepath).resolve() != (out/'CloverKnave.blend').resolve()
scene.render.fps = 30

def capture(stem):
    # X Bot and the Knave both face -Y in Blender. Sample the joint paths in
    # world space to remove pre-rotations, FBX units and differences in hierarchy.
    original=set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=str(motion_dir/(stem+'.fbx')))
    added=set(bpy.data.objects)-original
    source,=[o for o in added if o.type=='ARMATURE']
    assert not any(o.type=='MESH' for o in added), 'Choose Without Skin in Mixamo'
    joints={b.name.split(':')[-1]:b for b in source.pose.bones}
    frames=[]
    for i in range(1,int(source.animation_data.action.frame_range.y)+1):
        scene.frame_set(i)
        frames.append({n:source.matrix_world @ b.head for n,b in joints.items()})
    for o in added: bpy.data.objects.remove(o,do_unlink=True)
    return frames

moves={name:capture(stem) for name,stem in zip(('Rake','Scoop','Patrol','Fall'),
       ('Zombie Attack','Mutant Swiping','Sneaking Forward','Falling Back Death'))}
assert [len(m) for m in moves.values()]==[80,81,51,79], 'Use the complete 30 fps takes'
scene.frame_set(0)

def split_sleeves():
    # The original proximity weights pulled the belt up with the wrist.
    # Isolate both arms below the armpits by walking connected mesh edges.
    vertices=body.data.vertices
    xyz=np.array([v.co[:] for v in vertices])*100
    neighbours=[[] for _ in vertices]
    for edge in body.data.edges:
        a,b=edge.vertices
        if max(xyz[a,2],xyz[b,2])<60:
            neighbours[a].append(b)
            neighbours[b].append(a)
    groups=body.vertex_groups
    for side,label in ((-1,'R'),(1,'L')):
        seed=int(np.argmin(np.linalg.norm(xyz-[25*side,-2,39],axis=1)))
        arm={seed}
        queue=[seed]
        for a in queue:
            for b in neighbours[a]:
                if b not in arm:
                    arm.add(b)
                    queue.append(b)
        assert 650<len(arm)<1100
        for v,(x,y,z) in zip(vertices,xyz):
            if z>64 or side*x<4: continue
            old={groups[g.group].name:g.weight for g in v.groups}
            parts=['Arm'+label,'Fore'+label,'Hand'+label]
            weight=sum(old.get(n,0) for n in parts)
            if v.index in arm:
                elbow=smooth(49,58,z)
                wrist=1-smooth(36,43,z)
                new={parts[0]:elbow,parts[1]:1-elbow-wrist,parts[2]:wrist}
            elif weight>0:
                # Blend into the leather shoulder cap above the seam.
                keep=smooth(59,64,z) if side*x<14 else smooth(59,61,z)
                if z>=60 and side*x>=13 and abs(y)<9: continue
                new={n:w*(keep if n in parts else 1) for n,w in old.items()}
                base='Chest' if z>=53 else 'Hips'
                new[base]=new.get(base,0)+weight*(1-keep)
            else: continue
            for n in old: groups[n].remove([v.index])
            for n,w in new.items():
                if w>.0001: groups[n].add([v.index],w,'REPLACE')

scene.timeline_markers.clear()
rig.animation_data_clear()
for action in list(bpy.data.actions):
    bpy.data.actions.remove(action)
names = list(rig.data.bones.keys())
rest = {b.name: b.head_local * 100 for b in rig.data.bones}
axes = {b.name: b.matrix_local.to_quaternion() for b in rig.data.bones}
for bone in rig.pose.bones:
    bone.matrix_basis.identity()
    bone.rotation_mode = 'QUATERNION'

# Inclusive endpoints. Keep these ranges in sync with CloverKnave.cpp.
clips = [('Watch',120), ('Patrol',32), ('Pivot',30), ('Guard',48),
         ('Rake',36), ('Scoop',36), ('Stagger',12), ('Fall',54)]
def smooth(a,b,x):
    u=max(0,min(1,(x-a)/(b-a)))
    return u*u*(3-2*u)

def key(t,*keys):
    """Cubic Hermite interpolation with stationary extrema and no corner overshoot."""
    if t<=keys[0][0]: return keys[0][1]
    if t>=keys[-1][0]: return keys[-1][1]
    def slope(i):
        if i==0 or i==len(keys)-1: return 0.
        a,b,c=keys[i-1:i+2]
        l=(b[1]-a[1])/(b[0]-a[0])
        r=(c[1]-b[1])/(c[0]-b[0])
        return 2*l*r/(l+r) if l*r>0 else 0.
    for i in range(len(keys)-1):
        a,p=keys[i]
        b,q=keys[i+1]
        if t<=b:
            u=(t-a)/(b-a)
            return p+(q-p)*u*u*(3-2*u)+(b-a)*u*(1-u)*((1-u)*slope(i)-u*slope(i+1))

def rot(x=0,y=0,z=0):
    return Euler(tuple(map(radians,(x,y,z)))).to_quaternion()

def reach(a,b,c,goal,pole):
    """Two rigid segments, joint bend in the plane of the pole and the goal."""
    upper,lower=rest[b]-rest[a],rest[c]-rest[b]
    direction=goal.normalized()
    d=max(abs(upper.length-lower.length)+.01,min(upper.length+lower.length-.08,goal.length))
    along=(upper.length_squared-lower.length_squared+d*d)/(2*d)
    bend=(pole-direction*direction.dot(pole)).normalized()
    knee=direction*along + bend*sqrt(max(0,upper.length_squared-along*along))
    return upper.rotation_difference(knee), lower.rotation_difference(direction*d-knee)

def stride(u):
    # Stance covers 56 percent of the cycle. The ground travels 66 cm per cycle.
    if u<=.56: return (u-.28)*66,0,0
    t=(u-.56)/.44
    return (18.48+29.04*t-66*t*t*(3-2*t), 9*sin(pi*t)**2, 21*sin(2*pi*t)*sin(pi*t))

split_sleeves()

def retarget(clip,k,rotations,hips):
    if clip not in moves: return hips
    walk=clip=='Patrol'
    death=clip=='Fall'
    if walk:
        frame=(44+50*k/32)%50
        weight=1.
    elif death:
        frame=key(k,(0,4),(4,11),(14,23),(24,32),(32,43),(42,55),(54,76))
        weight=smooth(0,6,k)
    else:
        # The two swipes have very different preparation and recovery times.
        # Preserve the wrist crossing at frame 18 while fitting the hit clock.
        if clip=='Rake':
            frame=key(k,(0,2),(8,17),(14,26),(18,32),(23,39),(36,61))
        else:
            frame=key(k,(0,3),(8,23),(14,33),(18,39.5),(23,47),(36,72))
        weight=smooth(0,6,k)*(1-smooth(24,36,k))
    source=moves[clip]
    a,b=source[int(frame):int(frame)+2]
    def point(n):
        return a[n].lerp(b[n],frame-int(frame))
    def basis(line,up):
        z=up.normalized()
        y=z.cross(line).normalized()
        return Matrix((y.cross(z),y,z)).transposed().to_quaternion()
    spine=point('Neck')-point('Hips')
    horizontal=point('LeftArm')-point('RightArm')
    torso=basis(horizontal,spine)
    def mix(n,q,amount):
        rotations[n]=rotations[n].slerp(q,amount*weight)
    mix('Chest',torso,.42 if walk else .62 if death else .39)
    mix('Head',basis(horizontal,point('HeadTop_End')-point('Head')),.26 if walk else .39)
    if death:
        hips.x+=weight*(point('Hips').x*25-hips.x*.78)
        hips.y+=weight*(point('Hips').y*36-hips.y*.78)
    elif not walk:
        hips.x+=weight*point('Hips').x*12
    for label,side in [('R','Right'),('L','Left')]:
        def segment(bone,child,n1,n2):
            direction=point(side+n2)-point(side+n1)
            # Align from the bent elbow, keeping the authored twist. A swing
            # from the bind pose can flip at the top of an underhand swipe.
            q=rotations[bone+label]
            axis=q @ (rest[child+label]-rest[bone+label])
            return axis.rotation_difference(direction) @ q
        upper=segment('Arm','Fore','Arm','ForeArm')
        fore=segment('Fore','Hand','ForeArm','Hand')
        active=(label=='R')==(clip=='Rake')
        contact=smooth(10,17,k)*(1-smooth(19,26,k))
        blend=.56 if walk else .70 if death else (.55-.45*contact if active else .53)
        mix('Arm'+label,upper,blend)
        mix('Fore'+label,fore,blend)
        mix('Hand'+label,fore,blend*.85)
    # The taller capture rig folds an arm across the face. Let each
    # forearm settle on its own side, with the head rolled off centre.
    if death:
        relax=smooth(22,36,k)
        mix('Hips',rot(-76,-3,9),relax)
        mix('Chest',rot(-106,3,14),relax)
        mix('Head',rot(-102,-15,34),relax)
        for suffix,s in [('R',-1),('L',1)]:
            def aim(label,child,goal,amount):
                n=label+suffix
                q=(rest[child+suffix]-rest[n]).rotation_difference(Vector(goal))
                mix(n,q,amount)
                return q
            loose=smooth(23 if s==1 else 26,38 if s==1 else 42,k)
            aim('Arm','Fore',(s*13,-8 if s==1 else -11,-6),loose)
            palm=aim('Fore','Hand',(s*8,-13,-1),loose)
            mix('Hand'+suffix,palm @ rot(5,-10*s,0),loose)
            settle=smooth(32 if s<0 else 29,43 if s<0 else 39,k)
            aim('Thigh','Shin',(s*6,-18,2 if s>0 else 5),settle)
            aim('Shin','Foot',(s*4,-12,-12 if s>0 else -15),settle)
            mix('Foot'+suffix,rot(-65,18*s,11*s),settle)
    return hips

def pose(clip,k):
    walk=clip=='Patrol'
    idle=clip=='Watch'
    pivot=clip=='Pivot'
    dying=clip=='Fall'
    strike=clip in ('Rake','Scoop')
    fight=not (idle or walk or pivot)
    mirror=-1 if clip=='Scoop' else 1
    t=k if strike else -1
    h=k if dying else -1
    w=k*2*pi/32 if walk else 0
    shift=sin(w+.08) if walk else 0
    gait=cos(w-.16) if walk else 0
    breath=sin(k*pi/24) if clip=='Guard' else sin(k*pi/30) if idle else 0
    sniff=key(k,(0,0),(13,0),(21,.6),(25,.3),(34,1),(56,0),(120,0)) if idle else 0
    glance=key(k,(0,0),(14,0),(21,23),(39,18),(59,-4),(74,-7),(80,-26),(100,-19),(115,0)) if idle else 0
    watch=sin(k*pi/60) if idle else 0
    lean=key(k,(0,0),(8,-1),(15,.45),(21,1),(30,0)) if pivot else 0
    turn=180*smooth(0,30,k) if pivot else 0
    flinch=key(k,(0,0),(2,1),(4,.83),(9,-.12),(12,0)) if clip=='Stagger' else 0
    wind=key(t,(0,0),(6,.85),(9,1),(13,.67),(18,0))
    drive=key(t,(9,0),(14,.38),(18,1),(21,.91),(25,.33),(33,0))
    follow=key(t,(17,0),(21,1),(24,.74),(29,0))
    land=key(t,(18,0),(21,1),(24,.32),(26,0),(32,0),(34,.45),(36,0))
    spring=key(t,(21,0),(25,1),(29,.32),(34,0))
    air=0.
    for start,end in ((9,19),(25,33)):
        if start<t<end: air=490*((t-start)/30)*((end-t)/30)
    # A stagger goes through the sternum first. The knees fold, then the
    # seat hits, the shoulder rolls back, and finally the head and boots settle.
    jolt=key(h,(0,0),(3,1),(8,.38),(13,0))
    fold=key(h,(3,0),(10,1),(16,.72),(23,0))
    topple=key(h,(9,0),(14,.19),(19,.54),(24,1),(27,.95),(32,1))
    roll=key(h,(8,0),(18,.27),(24,.56),(29,1),(34,.73),(43,.85),(54,.85))
    phase=sin(k*pi/24) if clip=='Guard' else 0
    hip_center=Vector((1.4*watch-2.6*shift+3.5*lean+mirror*(-3.4*wind+2.5*drive)+7*roll,
        (1.5 if fight else .45)+.7*breath+2.2*flinch+3.5*wind-5*drive+3*spring+3*jolt+7*fold+30*topple,
        (40.7 if fight else 43.2)+.42*breath-1.4*sniff-1.4*abs(lean)
        - (1.6+1.23*cos(2*w-.5) if walk else 0)-1.9*flinch-6.5*wind+2.5*drive-8*land-3*spring-10*fold))
    pelvis=rot(2+4*wind-7*flinch-54*topple, -2*shift+2*watch+7*roll,
               -5*gait+mirror*(-13*wind+19*drive+6*follow)+9*roll)
    chest=rot((17 if fight else 10)+2*breath+6*sniff-2*shift-23*flinch+11*wind+
              12*drive+10*follow-8*spring-37*jolt+11*fold-108*topple,
              2*watch+4*shift-8*flinch+mirror*(-14*wind+7*drive+8*follow)+6*roll,
              8*gait+.28*glance+8*flinch+mirror*(-36*wind+32*drive+14*follow)+27*roll+phase*4)
    head=rot(3-1.6*breath+7*sniff-3*flinch-4*wind+6*drive+11*follow-12*jolt+10*fold-89*topple+
             key(h,(18,0),(22,16),(25,-6),(28,5),(34,0)), 3*watch+3*shift-9*flinch-7*mirror*wind-17*roll,
             glance+2*gait+mirror*(-8*wind+6*drive)+7*flinch+46*roll+32*lean)
    pose_q={'Hips':pelvis,'Chest':chest,'Head':head}
    for suffix,s in [('R',-1),('L',1)]:
        thigh,shin,boot=(part+suffix for part in ('Thigh','Shin','Foot'))
        hip=hip_center + pelvis @ (rest[thigh]-rest['Hips'])
        travel,lift,pitch=stride((k/32+(.5 if s==1 else 0))%1) if walk else (0,0,0)
        toe=0
        if pivot:
            # Two successive 90 degree changes of heading per foot.
            angle=90*(smooth(1,10,k) + smooth(15,24,k)) if s==1 else 90*(smooth(7,16,k)+smooth(21,30,k))
            toe=angle-turn
            lift=7*sin(radians(angle*2))**2
        lead=s*mirror
        if strike:
            lift+=key(t,(9,0),(14,7 if lead==1 else 11),(19,0),(25,0),(29,6),(33,0))
            travel+=key(t,(8,0),(15,-lead*8),(19,-lead*6),(25,-lead*6),(33,0))
            pitch+=key(t,(8,0),(13,13),(18,-7 if lead==1 else 9),(20,0),(24,0),(29,12),(33,0))
        foot=rot(z=toe) @ Vector((s*(12 if walk else 14),travel-(s*5 if fight else 0),6+lift))
        a,b=reach(thigh,shin,boot,foot-hip,Vector((s*.32,-1,.05)))
        f=rot(pitch,0,toe)
        if dying:
            # Heel drag and different leg timings avoid a simultaneous rigid fall.
            r=smooth(9,17,h)
            bend=key(h,(9,0),(17,1),(23,.49),(28,.32),(38,.17))
            kick=key(h,(17,0),(23 if s==1 else 25,1),(31,0),(35,.16),(41,0))
            a=a.slerp(rot(-84-41*bend-9*kick,-s*(14+4*kick),s*8),r)
            b=b.slerp(rot(-81+72*bend-9*kick,-s*4,s*5),r)
            f=f.slerp(rot(-59+48*bend-19*kick,s*23,s*15),r)
        pose_q.update({thigh:a,shin:b,boot:f})

        arm,fore,hand=(part+suffix for part in ('Arm','Fore','Hand'))
        # A bent elbow and a loose wrist, with opposite arm and pelvis swings.
        shoulder=hip_center + pelvis @ (rest['Chest']-rest['Hips']) + chest @ (rest[arm]-rest['Chest'])
        goal=Vector((s*(22+1.6*breath+1.8*sniff),-10-12*int(fight)-s*(11*gait+2*phase),
                     36+10*int(fight)+2*breath+4*sniff+1.7*abs(gait)))
        if strike:
            if lead<0:
                # The hand opens outside the shoulder, cuts through the centre
                # line, and decelerates across the opposite side of the chest.
                across=key(t,(0,22),(8,38),(13,43),(16,26),(18,1),(21,-15),(24,1),(31,26),(36,22))
                forward=key(t,(0,22),(9,-14),(13,-5),(16,31),(18,64),(20,49),(24,27),(31,14),(36,22))
                if clip=='Rake':
                    high=key(t,(0,46),(8,59),(13,85),(16,82),(18,65),(21,37),(25,34),(30,52),(36,46))
                else:
                    high=key(t,(0,46),(9,32),(14,35),(17,48),(18,61),(21,83),(25,62),(33,42),(36,46))
                goal=Vector((s*across,-forward,high))
            else:
                goal+=Vector((s*(7*wind+11*drive),-9*wind+39*drive+11*follow,7*wind-3*drive+8*spring))
        goal+=Vector((s*9*flinch,12*flinch,-5*flinch))
        a,b=reach(arm,fore,hand,goal-shoulder+hip_center-Vector((0,0,40.7 if fight else 43.2)),Vector((s*.7,.8,-.75)))
        curl=rot(-8-5*breath-14*wind-15*drive+25*follow,4*s,s*(7*wind-9*drive))
        if dying:
            r=smooth(0,8,h)
            settle=key(h,(12,0),(19,.28),(25,1),(29,.87),(36,1))
            a=a.slerp(rot(11-75*settle+14*jolt,-s*(30+19*roll),s*(8+14*roll)),r)
            b=b.slerp(rot(-55-26*settle-26*jolt,-s*(10+5*roll),s*(14+17*roll)),r)
            curl=rot(-12+28*roll,14*s,0)
        pose_q.update({arm:a,fore:b,hand:b@curl})
    return pose_q,retarget(clip,k,pose_q,hip_center),air

def soften(samples,k):
    # Smooth the arm arc in world space before converting to local joints.
    # Keep the catch and release frames identical and leave planted feet alone.
    poses,hips,air=samples[k]
    last=len(samples)-1
    influence=smooth(0,3,min(k,last-k))
    result=poses.copy()
    for name,mid in poses.items():
        if not name.startswith(('Arm','Fore','Hand')): continue
        blend=np.zeros(4)
        for offset,w in enumerate((1,3,6,7,6,3,1),-3):
            q=samples[max(0,min(last,k+offset))][0][name]
            blend+=np.array(q)*(w if q.dot(mid)>=0 else -w)
        result[name]=mid.slerp(Quaternion(blend).normalized(),influence)
    return result,hips,air

# Bake quaternion keys on the original rest axes, keeping the same hemisphere
# between samples. Measure the skinned sole / shoulder rather than guessing a floor.
scene.frame_start=0
scene.frame_end=sum(n+1 for _,n in clips)-1
frames=[]
k0=0
for clip,last in clips:
    scene.timeline_markers.new(clip,frame=k0)
    if clip in ('Rake','Scoop'): scene.timeline_markers.new(clip+' contact',frame=k0+18)
    previous={}
    samples=[pose(clip,k) for k in range(last+1)]
    for k in range(last+1):
        scene.frame_set(k0+k)
        rotations,hips,air=soften(samples,k) if clip in ('Rake','Scoop','Fall') else samples[k]
        data={}
        for bone in rig.pose.bones:
            n=bone.name
            q=rotations[n]
            if bone.parent: q=rotations[bone.parent.name].inverted() @ q
            q=axes[n].inverted() @ q @ axes[n]
            if n in previous: q.make_compatible(previous[n])
            previous[n]=q.copy()
            bone.rotation_quaternion=q
            data[n]=q
        root=rig.pose.bones['Hips']
        root.location=axes['Hips'].inverted() @ ((hips-rest['Hips'])*.01)
        bpy.context.view_layer.update()
        mesh=body.evaluated_get(bpy.context.evaluated_depsgraph_get()).data
        coords=np.empty(len(mesh.vertices)*3,dtype='f')
        mesh.vertices.foreach_get('co',coords)
        floor=coords[2::3].min()
        root.location+=axes['Hips'].inverted() @ Vector((0,0,air*.01-floor))
        frames.append((data,root.location.copy()))
    k0+=last+1

def bake(start,length,title):
    rig.animation_data.action=None
    for j,(rotations,location) in enumerate(frames[start:start+length]):
        for label,q in rotations.items():
            bone=rig.pose.bones[label]
            bone.rotation_quaternion=q
            bone.keyframe_insert('rotation_quaternion',frame=j,group=label)
        root=rig.pose.bones['Hips']
        root.location=location
        root.keyframe_insert('location',frame=j,group='Hips')
    action=rig.animation_data.action
    action.name=title
    action.use_fake_user=True
    scene.frame_set(0)
    return action

bpy.ops.object.select_all(action='DESELECT')
body.select_set(True)
rig.select_set(True)
bpy.context.view_layer.objects.active=rig
rig.animation_data_create()
timeline=bake(0,len(frames),'Clover Knave')
bpy.ops.wm.save_as_mainfile(filepath=str(out/'CloverKnave.blend'))
bpy.ops.export_scene.fbx(filepath=str(out/'SK_Knave.fbx'),use_selection=True,
    object_types={'ARMATURE','MESH'},add_leaf_bones=False,mesh_smooth_type='FACE',
    bake_anim_use_nla_strips=False,bake_anim_use_all_actions=False,bake_anim_simplify_factor=0,
    axis_forward='-Y',axis_up='Z',path_mode='STRIP')
bpy.data.actions.remove(timeline)
offset=0
for j,(clip,last) in enumerate(clips,1):
    bake(offset,last+1,f'{j:02} {clip}')
    offset+=last+1
bpy.ops.export_scene.gltf(filepath=str(out/'CloverKnave.glb'),use_selection=True,
    export_format='GLB',export_animation_mode='ACTIONS',export_rest_position_armature=True)
print('KNAVE_MOTION',len(frames),[(m.name,m.frame) for m in scene.timeline_markers])
