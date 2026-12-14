"""Shared primitives for Priston landmarks in Blender. All dimensions below are in centimetres."""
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


def export_model(name, unwrap=None, editable=True):
    # Keep the grouped, editable parts and modifiers in the source file.
    bpy.context.view_layer.objects.active=parts[0]
    for part in parts:
        part.select_set(True)
    if editable:
        bpy.ops.wm.save_as_mainfile(filepath=str(out/(name+".blend")))
    # Export evaluated bevels with planar UVs in the same units as the town.
    for part in parts:
        bpy.context.view_layer.objects.active=part
        for mod in list(part.modifiers):
            if name=="Cathedral" or unwrap:
                mod.harden_normals=False
            bpy.ops.object.modifier_apply(modifier=mod.name)
        mesh=part.data
        # Bevels on tapered details can leave zero-area slivers. Collapse
        # short edges on the export copy before projecting each triangle.
        if name=="Cathedral" or unwrap:
            bm=bmesh.new()
            bm.from_mesh(mesh)
            bmesh.ops.dissolve_degenerate(bm,dist=.0015,edges=list(bm.edges))
            if not unwrap:
                bmesh.ops.triangulate(bm,faces=list(bm.faces))
            bm.to_mesh(mesh)
            bm.free()
            mesh.update()
        if unwrap:
            unwrap(part)
            continue
        layer=mesh.uv_layers.new(name="Stone")
        mesh.update()
        for poly in mesh.polygons:
            axis=max(range(3),key=lambda k:abs(poly.normal[k]))
            # Small islands keep fine tracery distinct in half-precision UVs.
            origin=Vector(tuple(round(c) for c in poly.center)) if name=="Cathedral" else Vector((0,0,0))
            for index in poly.loop_indices:
                p=mesh.vertices[mesh.loops[index].vertex_index].co-origin
                layer.data[index].uv=(p[(axis+1)%3]*100,p[(axis+2)%3]*100)
    bpy.ops.export_scene.fbx(filepath=str(out/("SM_"+name+".fbx")), use_selection=True,
        apply_scale_options='FBX_SCALE_NONE', bake_anim=False, add_leaf_bones=False,
        use_mesh_modifiers=True, mesh_smooth_type='FACE', colors_type='LINEAR', use_triangles=True)
    print(name,"EXPORTED",len(parts))
