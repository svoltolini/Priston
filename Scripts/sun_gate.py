"""Author Sun Gate in Blender. All dimensions below are in centimetres."""
import math
from pathlib import Path
from random import Random
import sys

import bpy
import bmesh
from mathutils import Vector

bpy.ops.wm.read_factory_settings(use_empty=True)
out = Path(sys.argv[sys.argv.index("--")+1])
out.mkdir(exist_ok=True, parents=True)
rng = Random(2315)
sin, cos, pi = math.sin, math.cos, math.pi
stone, chalk, shadow, slate, gold = 0xab9b86, 0xd6c6aa, 0x524b48, 0x364453, 0xdba752
iron, oak, door, red, green = 0x2e2827, 0x533124, 0x86523a, 0x912f24, 0x185456
verts, faces, tints = [], [], []
parts = []


def solid(points, polys, color, spread=.08):
    start = len(verts)
    verts.extend(tuple(c*.01 for c in p) for p in points)
    faces.extend(tuple(start+i for i in poly) for poly in polys)
    k = rng.uniform(1-spread, 1+spread)
    rgba = tuple(min(1, k*(((color >> shift)&255)/255)**2.2) for shift in (16,8,0)) + (1,)
    tints.extend([rgba]*len(points))


def loft(a, b, color, spread=.08):
    n = len(a)
    sides = [(i, (i+1)%n, (i+1)%n+n, i+n) for i in range(n)]
    solid(a+b, [tuple(reversed(range(n))),tuple(range(n,2*n))]+sides,color,spread)


def slab(poly, y, depth, color):
    loft([(x,y,z) for x,z in poly], [(x,y+depth,z) for x,z in poly],color,.16)


def box(x,y,z,w,d,h,tint):
    slab([(x-w/2,z-h/2),(x+w/2,z-h/2),(x+w/2,z+h/2),(x-w/2,z+h/2)],y-d/2,d,tint)


def lathe(x,y,z,r,top,h,n,tint,angle=0):
    ring = [(cos(angle+2*pi*i/n),sin(angle+2*pi*i/n)) for i in range(n)]
    loft([(x+r*a,y+r*b,z) for a,b in ring],[(x+top*a,y+top*b,z+h) for a,b in ring],tint)


def rod(a,b,r,tint,sides=8):
    axis=(Vector(b)-Vector(a)).normalized()
    u=axis.orthogonal().normalized()*r
    v=axis.cross(u)
    offsets=[u*cos(i*2*pi/sides)+v*sin(i*2*pi/sides) for i in range(sides)]
    loft([Vector(a)+q for q in offsets],[Vector(b)+q for q in offsets],tint)


def arch(x,y,z,r,w,count,tint):
    for i in range(count):
        a,b = pi*(i+.012)/count, pi*(i+.988)/count
        key = i==count//2
        rim=r+w*(1.28 if key else 1)
        slab([(x+q*cos(t),z+q*sin(t)) for q,t in [(r,a),(rim,a),(rim,b),(r,b)]],
             y-(6 if key else 0),w+13,chalk if key else tint)


def finish(name,bevel):
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(verts,[],faces)
    mesh.update()
    attr=mesh.color_attributes.new(name="Pigment",type='FLOAT_COLOR',domain='POINT')
    for i,c in enumerate(tints):
        attr.data[i].color=c
    bm=bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bm.to_mesh(mesh)
    bm.free()
    obj=bpy.data.objects.new(name,mesh)
    bpy.context.collection.objects.link(obj)
    obj.data.materials.append(mat)
    if bevel:
        mod=obj.modifiers.new("Worn arrises",'BEVEL')
        mod.width=bevel*.01
        mod.segments=1
        mod.limit_method='ANGLE'
        mod.angle_limit=.61
        mod.affect='EDGES'
        mod.harden_normals=True
    parts.append(obj)
    verts.clear()
    faces.clear()
    tints.clear()


mat=bpy.data.materials.new("Quarry and copper")
mat.use_nodes=True
nodes=mat.node_tree.nodes
tint=nodes.new("ShaderNodeVertexColor")
tint.layer_name="Pigment"
mat.node_tree.links.new(tint.outputs['Color'],nodes.get("Principled BSDF").inputs['Base Color'])
nodes.get("Principled BSDF").inputs['Roughness'].default_value=.84

# Bridge over a recessed oak gate. A pair of stone ribs returns into the passage.
box(0,0,568,740,249,98,stone)
for i in range(16):
    a,b=pi*i/16,pi*(i+1)/16
    pa,pb=(168*cos(a),287+168*sin(a)),(168*cos(b),287+168*sin(b))
    slab([pa,pb,(pb[0],519),(pa[0],519)],-123,247,stone)
for side in [-1,1]:
    box(side*259,0,259,182,252,518,stone)
    for j in range(9):
        box(side*197,-128,21+42*j,57,68,40,stone)
    for i in range(14):
        x=side*(i+.5)*11.9
        h=287+math.sqrt(169**2-x*x)
        box(x,-71,h/2,11.5,29,h,door if i%3 else oak)
    for h in (43,143,273):
        box(side*88,-90,h,151,11,15,iron)
        for j in range(4):
            rod((side*(26+39*j),-98,h),(side*(26+39*j),-94,h),3.7,gold)
    # Hammered drop rings
    for i in range(12):
        def knot(t):
            return (side*29+13*cos(t*pi/6),-109,121+16*sin(t*pi/6))
        rod(knot(i),knot(i+1),3,gold)
    for i in range(6):
        lathe(side*175,-164,49*i,13,13,48,10,chalk)
    for z,r,h in [(0,27,24),(24,21,14),(267,21,14),(281,28,12)]:
        lathe(side*175,-164,z,r,r,h,10,chalk)
box(0,6,194,340,141,387,iron)
arch(0,-148,287,168,51,19,stone)
arch(0,-170,287,167,16,27,chalk)
arch(0,-159,287,220,12,29,chalk)
for i in range(-7,8):
    rise=math.sqrt(162**2-(21*i)**2)
    box(i*21,-106,292+rise*.5,8,11,rise,iron)
    lathe(i*21,-106,263,1,8,30,5,iron)
for z in (302,356,413):
    box(0,-112,z,2*math.sqrt(160**2-(z-287)**2),13,11,iron)
for h in [540,607]:
    box(0,0,h,700,297,19,chalk)
for x in range(-252,253,63):
    box(x,0,642,39,287,63,stone)
    box(x,0,675,46,298,11,chalk)
    box(x,-141,566,27,37,55,shadow)
finish("Barbican • arch and oak doors",1.05)

# A gold sunburst in a fluted stone roundel, the town's emblem.
for r,y,c in [(75,-174,chalk),(65,-183,oak),(60,-189,gold),(54,-193,green)]:
    rod((0,y,556),(0,y+30,556),r,c,32)
for i in range(16):
    a=pi*i/8
    def polar(r,theta):
        return (r*cos(theta),556+r*sin(theta))
    slab([polar(13,a-.18),polar(51 if i%2==0 else 38,a),polar(13,a+.18)],-198,8,gold)
rod((0,-202,556),(0,-191,556),19,gold,16)
finish("Sunburst cartouche",.45)

for s in [-1,1]:
    x=s*405
    # Staggered ashlar wraps all the way around each drum.
    lathe(x,0,0,184,171,645,24,shadow)
    for row in range(19):
        z=row*34
        r=188-row*.63
        for i in range(20):
            a=(i+(row%2)*.5)*pi/10
            plan=[(x+q*cos(t),q*sin(t)) for q,t in [(r-17,a),(r,a),(r,a+.308),(r-17,a+.308)]]
            loft([(u,v,z) for u,v in plan],[(u,v,z+33) for u,v in plan],stone,.22)
    for z,r,t,h,c in [(0,212,207,23,shadow),(23,206,191,49,stone),(77,195,190,13,chalk),
                      (296,190,187,12,chalk),(310,187,182,9,shadow),(601,184,182,15,chalk),
                      (640,183,212,37,shadow),(673,217,217,15,chalk),(687,205,202,111,stone),
                      (795,218,219,20,oak)]:
        lathe(x,0,z,r,t,h,20,c)
    for j in range(16):
        t=j*pi/8
        dx,dy=cos(t),sin(t)
        rod((x+dx*171,dy*171,593),(x+dx*207,dy*207,668),14,stone,5)
        rod((x+dx*203,dy*203,692),(x+dx*201,dy*201,791),13,oak,5)
        rod((x+dx*200,dy*200,713),(x+dx*200,dy*200,771),10,iron,6)
    # Tapered cloth with two tails, contrasting selvedges and a gold diamond.
    for w,y,c in [(66,-202,gold),(60,-205,green)]:
        slab([(x-w,539),(x-w,306),(x,249),(x+w,306),(x+w,539)],y,7,c)
    for w,h,y,c in [(41,81,-211,gold),(27,57,-214,green),(12,26,-216,gold)]:
        slab([(x-w,410),(x,410-h),(x+w,410),(x,410+h)],y,5,c)
    rod((x-88,-201,542),(x+88,-201,542),7,gold)
    finish(("West" if s<0 else "East")+" • ashlar watchtower",.85)

    # Flared slate shingle courses and gilt pennant pole.
    for j in range(16):
        z=809+j*23
        r=14+224*(1-j/16)**1.42
        radius=14+224*(1-(j+1)/16)**1.42
        lathe(x,0,z,r+8,radius,25,16,slate)
    for j in range(8):
        a=j*pi/4
        for k in range(4):
            def rib(f):
                r=24+224*(1-f)**1.42
                return x+r*cos(a),r*sin(a),809+f*368
            rod(rib(k/4),rib((k+1)/4),4,0x7b745b)
    lathe(x,0,1176,25,12,19,10,gold)
    lathe(x,0,1195,6,4,138,10,oak)
    lathe(x,0,1325,12,1,32,8,gold)
    for k in range(8):
        u,v=k/8,(k+1)/8
        def flag(t):
            return x+165*t,16*sin(t*7),1312-12*t+11*sin(6*t)
        a,b=flag(u),flag(v)
        loft([a,(a[0],a[1]+2,a[2]),(a[0],a[1]+2,a[2]-65+58*u),(a[0],a[1],a[2]-65+58*u)],
             [b,(b[0],b[1]+2,b[2]),(b[0],b[1]+2,b[2]-65+58*v),(b[0],b[1],b[2]-65+58*v)],red)
    finish(("West" if s<0 else "East")+" • copper and slate",.35)

# Keep the grouped, editable parts and modifiers in the source file.
bpy.context.view_layer.objects.active=parts[0]
for part in parts:
    part.select_set(True)
bpy.ops.wm.save_as_mainfile(filepath=str(out/"SunGate.blend"))
# Export evaluated bevels with planar UVs in the same units as the town.
for part in parts:
    bpy.context.view_layer.objects.active=part
    for mod in list(part.modifiers):
        bpy.ops.object.modifier_apply(modifier=mod.name)
    mesh=part.data
    layer=mesh.uv_layers.new(name="Stone")
    mesh.update()
    for poly in mesh.polygons:
        axis=max(range(3),key=lambda k:abs(poly.normal[k]))
        for index in poly.loop_indices:
            p=mesh.vertices[mesh.loops[index].vertex_index].co
            layer.data[index].uv=(p[(axis+1)%3]*100,p[(axis+2)%3]*100)
bpy.ops.export_scene.fbx(filepath=str(out/"SM_SunGate.fbx"), use_selection=True,
    apply_scale_options='FBX_SCALE_NONE', bake_anim=False, add_leaf_bones=False,
    use_mesh_modifiers=True, mesh_smooth_type='FACE', colors_type='LINEAR', use_triangles=True)
print("SUN_GATE_EXPORTED",len(parts))
