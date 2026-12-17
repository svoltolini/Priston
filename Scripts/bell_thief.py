"""Dress and animate the supplied, rigged Tripo goblin. Run with Blender in the background."""
from math import cos, sin, pi, radians
from pathlib import Path
import sys

import bpy
from mathutils import Euler, Vector

source, output = map(Path, sys.argv[sys.argv.index("--")+1:])
output.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(source))
scene = bpy.context.scene
rig, = [o for o in scene.objects if o.type == 'ARMATURE']
body, = [o for o in scene.objects if o.type == 'MESH' and o.find_armature() == rig]
if len(rig.data.bones) != 65 or len(body.data.vertices) != 53852:
    raise ValueError("Expected the original rigged fantasy goblin")
for o in list(scene.objects):
    if o not in (body, rig):
        bpy.data.objects.remove(o, do_unlink=True)
rig.name = "ValeRoot"
body.name = body.data.name = "BellThief"
for bone in rig.data.bones:
    bone.name = bone.name.removeprefix("mixamorig:")
assert body.vertex_groups.get('Hips')
body.data.materials[0].name = 'Hide'
image, = [n.image for n in body.data.materials[0].node_tree.nodes if n.type == 'TEX_IMAGE']
image.save(filepath=str(output / "T_BellThief.jpg"))

# The stolen bell swings separately from the belt and cloth.
bpy.context.view_layer.objects.active = rig
bpy.ops.object.mode_set(mode='EDIT')
bell = rig.data.edit_bones.new('Chime')
bell.head, bell.tail = (.103,-.083,.464), (.103,-.083,.38)
bell.parent = rig.data.edit_bones['Hips']
bpy.ops.object.mode_set(mode='OBJECT')
trim = bpy.data.materials.new("Orchard")
if not trim.node_tree:
    trim.use_nodes = True
nodes = trim.node_tree.nodes
bsdf = nodes.get('Principled BSDF')
bsdf.inputs['Roughness'].default_value = .38
bsdf.inputs['Metallic'].default_value = .34
colour = nodes.new('ShaderNodeVertexColor')
colour.layer_name = "Tint"
trim.node_tree.links.new(colour.outputs['Color'], bsdf.inputs['Base Color'])
body.data.materials.append(trim)
tint = body.data.color_attributes.new(name="Tint", type='BYTE_COLOR', domain='CORNER')
tint.data.foreach_set('color_srgb', [1.] * (4*len(tint.data)))
pieces = []
brass, gilt, shade = 'D79334', 'FFDA78', '703917'
jade, green, mint = '074B50', '119589', '8AD49D'

def paint(name, bone, palette, smooth=True):
    obj = bpy.context.object
    obj.name = name
    mesh = obj.data
    mesh.materials.append(trim)
    group = obj.vertex_groups.new(name=bone)
    group.add(list(range(len(mesh.vertices))), 1., 'REPLACE')
    attr = mesh.color_attributes.new(name="Tint", type='BYTE_COLOR', domain='CORNER')
    for f in mesh.polygons:
        f.use_smooth = smooth
        rgb = bytes.fromhex(palette(f) if callable(palette) else palette)
        for i in f.loop_indices:
            attr.data[i].color_srgb = tuple(v/255 for v in rgb)+(1.,)
    pieces.append(obj)

def bead(bone, pos, size, dye, angle=0):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=12, ring_count=8, location=pos)
    obj = bpy.context.object
    obj.scale = size
    obj.rotation_euler.y = angle
    paint('Inlay', bone, dye)

def cord(bone, start, end, radius, dye):
    a, b = Vector(start), Vector(end)
    bpy.ops.mesh.primitive_cylinder_add(vertices=10, radius=radius, depth=(b-a).length, location=(b+a)*.5)
    obj = bpy.context.object
    obj.rotation_euler = (b-a).to_track_quat('Z', 'Y').to_euler()
    paint('Binding', bone, dye)

# Turn the outer wall, rolled lip and hollow undercut as one profile.
profile = [(0,0,shade),(.013,0,gilt),(.014,-.006,brass),(.023,-.01,gilt),
           (.026,-.015,brass),(.026,-.02,shade),(.028,-.022,gilt),(.028,-.025,brass),
           (.032,-.046,brass),(.034,-.049,jade),(.037,-.056,green),(.039,-.058,gilt),
           (.044,-.062,brass),(.049,-.064,gilt),(.05,-.069,brass),(.046,-.072,shade),
           (.043,-.068,shade),(.024,-.041,shade),(0,-.03,shade)]
vertices, faces = [], []
for j, (r,z,_) in enumerate(profile):
    for k in range(32):
        a = k*pi/16
        vertices.append((max(.0001,r)*cos(a),max(.0001,r)*sin(a),z))
        if j:
            u,v = (j-1)*32+k,(j-1)*32+(k+1)%32
            faces.append((u,u+32,v+32,v))
mesh = bpy.data.meshes.new('Lost bell')
mesh.from_pydata(vertices, [], faces)
obj = bpy.data.objects.new(mesh.name,mesh)
scene.collection.objects.link(obj)
obj.location = (.103,-.083,.451)
bpy.context.view_layer.objects.active = obj
paint("Lost bell", "Chime", lambda f:profile[f.index//32][2])
cord('Chime',(.103,-.083,.436),(.103,-.083,.376),.004,shade)
bead('Chime',(.103,-.083,.376),(.011,.011,.013),gilt)
for i in range(10):
    t = i*pi/5
    bead("Chime",(.103+.030*cos(t),-.083+.030*sin(t),.415),(.003,.003,.004),gilt)
bpy.ops.mesh.primitive_torus_add(major_segments=20,minor_segments=8,major_radius=.012,
    minor_radius=.0037,location=(.103,-.083,.461),rotation=(pi/2,0,0))
paint('Loop','Chime',brass)
for x in (.073,.094):
    cord('Hips',(x,-.025,.512),(.102,-.083,.471),.009,jade)
    cord('Hips',(x,-.033,.51),(.102,-.091,.471),.0022,mint)
bead('Hips',(.101,-.089,.473),(.015,.009,.013),green)
bead('Hips',(.101,-.098,.473),(.006,.003,.006),gilt)

# An asymmetric sprig from Pear Rows is tucked through the hood seam.
cord('Head',(.049,-.078,.871),(.118,-.093,.955),.0045,shade)
for x,y,z,angle,leaf in [(.091,-.093,.941,.11,jade),(.121,-.094,.938,.87,green),
                         (.117,-.091,.903,1.34,jade),(.066,-.099,.925,-.43,green)]:
    bead('Head',(x,y,z),(.013,.006,.034),leaf,angle)
    stem = Vector((sin(angle),0,cos(angle)))*.025
    centre = Vector((x,y-.005,z))
    cord('Head',centre-stem,centre+stem,.0014,mint)
for x,y,z,s in [(.088,-.107,.904,1.),(.119,-.105,.921,.65)]:
    for i in range(5):
        a = 2*pi*i/5+.22
        bead('Head',(x+s*.014*sin(a),y,z+s*.014*cos(a)),Vector((.009,.005,.012))*s,
             'FFF7DC' if i%2 else 'FFD9C4',a)
    bead('Head',(x,y-.006,z),Vector((.008,.006,.008))*s,'FFAA24')
bpy.ops.object.select_all(action='DESELECT')
for o in [body,*pieces]:
    o.select_set(True)
bpy.context.view_layer.objects.active = body
bpy.ops.object.join()
assert len(body.data.materials)==2
bpy.ops.object.select_all(action='DESELECT')
body.select_set(True)
rig.select_set(True)
bpy.context.view_layer.objects.active = rig

# Local keys expressed in model axes. Keep the armature origin fixed at the feet.
scene.render.fps = 30
clips = [('Listen',120), ('Prowl',24), ('Swipe',36), ('Recoil',9), ('Fall',27)]

def pose(name, rx=0, ry=0, rz=0, offset=(0,0,0)):
    p = rig.pose.bones[name]
    axes = p.bone.matrix_local.to_quaternion()
    p.rotation_quaternion = axes.inverted() @ Euler(tuple(map(radians,(rx,ry,rz)))).to_quaternion() @ axes
    p.location = axes.inverted() @ Vector(offset)
    p.keyframe_insert(data_path='rotation_quaternion')
    if name == 'Hips':
        p.keyframe_insert(data_path='location')

def ease(t):
    t = max(0,min(1,t))
    return t*t*(3-2*t)

# Compute the lowest weighted point on each sole or knee after posing.
# Correct the pelvis height once per sample so the stance foot stays grounded.
groups = {g.index: g.name for g in body.vertex_groups}
support = [[(groups[w.group], w.weight) for w in v.groups] + [v.co.copy()]
           for v in body.data.vertices if v.co.z < .05 or .21 < v.co.z < .3]
inverse = {p.name: p.bone.matrix_local.inverted() for p in rig.pose.bones}
floor_offsets = {}

def ground(clip, t):
    hips = rig.pose.bones["Hips"]
    key = (clip,t)
    if key not in floor_offsets:
        bpy.context.view_layer.update()
        rows = {p.name: (p.matrix @ inverse[p.name]).row[2].copy() for p in rig.pose.bones}
        floor_offsets[key] = min(sum(w*rows[n].dot(point.to_4d()) for n,w in weights)
                                 for *weights,point in support if weights)
    hips.location -= inverse["Hips"].to_3x3() @ Vector((0,0,floor_offsets[key]))
    hips.keyframe_insert(data_path='location')

def animate(clip, t):
    idle = clip == 'Listen'
    walk = clip == 'Prowl'
    phase = 2*pi*t
    step = sin(phase) if walk else 0
    breath = sin(phase*2) if idle else 0
    glance = (ease((t-.12)*7)-ease((t-.36)*8)-.66*ease((t-.63)*9)+.66*ease((t-.79)*9)) if idle else 0
    def peak(start, high, end):
        if clip != 'Swipe': return 0
        return ease((t-start)/(high-start))-ease((t-high)/(end-high))
    draw = peak(.04,.37,.54)
    swipe = peak(.37,.56,.94)
    follow = peak(.5,.66,1)
    hit = sin(pi*t)**1.4 if clip=='Recoil' else 0
    knees = ease((t-.1)/.53) if clip=='Fall' else 0
    slump = ease((t-.39)/.57) if clip=='Fall' else 0
    bob = .012*(1-cos(2*phase)) if walk else 0
    pose("Hips",0,2*step,6*step+8*draw-8*swipe,
         (.012*step-.033*slump,.026*draw-.033*swipe+.023*hit-.095*knees,-.003-bob-.027*draw-.012*swipe-.259*knees-.031*slump))
    pose('Spine',4+1.8*breath-4*draw+9*swipe-12*hit+34*slump,3-6*draw+10*follow,-9*step-4*glance+16*draw-23*swipe)
    pose('Spine1',2+5*draw+5*swipe-7*hit+27*slump,2*breath-8*slump,10*draw-18*follow)
    pose('Spine2',1+breath,-4*follow,3*step-6*glance)
    pose('Head',-10+2*breath-7*swipe-12*hit+16*slump,6*glance-3*breath,-22*glance-24*draw+25*swipe)
    pose('Chime',-14+6*breath-22*abs(step)+9*draw-25*swipe+12*follow-29*knees,9*step-12*hit,10*glance)
    for side, s in [('Left',1),('Right',-1)]:
        lift = max(0,s*cos(phase)) if walk else 0
        pose(side+'UpLeg',-5-24*s*step-20*lift-13*draw-8*swipe-13*knees, s*2,0)
        pose(side+'Leg',9+39*lift+21*draw+12*swipe+98*knees)
        pose(side+'Foot',-4+17*s*step-16*lift-8*draw-4*swipe-39*knees)
        if s==-1:
            pose(side+'Arm',-12-20*step+40*draw-62*swipe+17*follow+17*hit-13*knees, -5+34*draw+9*swipe-35*follow, -22*draw+49*follow)
            pose(side+'ForeArm',-24+2*breath-39*draw+18*swipe-12*follow-26*hit+22*knees, -17+17*swipe,9*follow)
        else:
            pose(side+'Arm',-16+20*step-26*draw+41*swipe+7*hit-5*knees, -1-15*draw-17*swipe,6*step)
            pose(side+'ForeArm',-28+3*breath-12*draw+16*swipe-18*hit+28*knees,13,-6*step)
    ground(clip, t)

scene.frame_start = 0
scene.frame_end = sum(length+1 for _,length in clips)-1
frame = 0
for name, length in clips:
    scene.timeline_markers.new(name, frame=frame)
    for i in range(length+1):
        scene.frame_set(frame)
        animate(name,i/length)
        frame += 1
scene.frame_set(0)
rig.animation_data.action.name = 'BellThief'
bpy.ops.wm.save_as_mainfile(filepath=str(output/'BellThief.blend'))
bpy.ops.export_scene.fbx(filepath=str(output/"SK_BellThief.fbx"), use_selection=True,
    object_types={'ARMATURE','MESH'}, add_leaf_bones=False, mesh_smooth_type='FACE',
    bake_anim_use_nla_strips=False, bake_anim_use_all_actions=False, bake_anim_simplify_factor=0,
    axis_forward='-Y',axis_up='Z',path_mode='STRIP')

# Separate named actions for reviewing the model outside the game.
bpy.data.actions.remove(rig.animation_data.action)
for index, (name, length) in enumerate(clips,1):
    rig.animation_data.action = None
    for i in range(length+1):
        scene.frame_set(i)
        animate(name,i/length)
    action = rig.animation_data.action
    action.name, action.use_fake_user = f"{index:02} {name}", True
scene.frame_set(0)
bpy.ops.export_scene.gltf(filepath=str(output/'BellThief.glb'), use_selection=True,
    export_format='GLB', export_animation_mode='ACTIONS', export_rest_position_armature=True)
