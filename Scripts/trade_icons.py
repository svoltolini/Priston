"""Original Sunwell miniatures, rendered to transparent RGBA with Blender Cycles."""
import bpy as b
import sys
from math import cos, sin, tau, pi
from mathutils import Vector
from pathlib import Path

out = Path(sys.argv[sys.argv.index('--') + 1])
out.mkdir(parents=True, exist_ok=True)
b.ops.wm.read_factory_settings(use_empty=True)
scene = b.context.scene
scene.render.engine = 'CYCLES'
scene.cycles.samples = 40
scene.cycles.use_denoising = True
scene.render.resolution_x = scene.render.resolution_y = 384
scene.render.resolution_percentage = 100
scene.render.film_transparent = True
scene.render.image_settings.file_format = 'PNG'
scene.render.image_settings.color_mode = 'RGBA'
scene.view_settings.view_transform = 'AgX'
scene.view_settings.look = 'AgX - Medium High Contrast'
scene.world = b.data.worlds.new('Winter sky')
scene.world.color = (.28, .37, .49)

def aim(obj, target=(0, 0, 1.52)):
    obj.rotation_euler = (Vector(target) - obj.location).to_track_quat('-Z', 'Y').to_euler()

b.ops.object.camera_add(location=(0, -9, 3.46))
scene.camera = b.context.object
scene.camera.data.type = 'ORTHO'
scene.camera.data.ortho_scale = 3.85
aim(scene.camera)
for loc, watt, w, h, tint in [
        ((-3, -4, 6), 510, 1.4, 4, (1, .82, .62)),
        ((3, -2, 3), 220, .48, 3.8, (.6, .86, 1)),
        ((-2, 1, 2), 340, .36, 3, (.65, .82, 1)),
        ((2, 2, 5), 730, 2, 2, (1, .98, .85))]:
    b.ops.object.light_add(type='AREA', location=loc)
    src = b.context.object
    src.data.shape, src.data.size, src.data.size_y = 'RECTANGLE', w, h
    src.data.energy, src.data.color = watt, tint
    aim(src)

def material(name, rgb, metal=0, rough=.33, glow=0, glass=0, grain=0):
    m = b.data.materials.new(name)
    m.use_nodes = True
    p = m.node_tree.nodes.get('Principled BSDF')
    for k, v in [('Base Color', (*rgb, 1)), ('Metallic', metal), ('Roughness', rough),
                 ('Emission Color', (*rgb, 1)), ('Emission Strength', glow),
                 ('Transmission Weight', glass), ('Coat Weight', .42 if rough < .25 else .08)]:
        p.inputs[k].default_value = v
    if grain:
        n = m.node_tree.nodes.new('ShaderNodeTexNoise')
        n.inputs['Scale'].default_value = grain
        bump = m.node_tree.nodes.new('ShaderNodeBump')
        bump.inputs['Strength'].default_value = .34
        bump.inputs['Distance'].default_value = .035
        m.node_tree.links.new(n.outputs['Fac'], bump.inputs['Height'])
        m.node_tree.links.new(bump.outputs['Normal'], p.inputs['Normal'])
    return m

gold = material('Gilding', (.89, .45, .092), .84, .21)
brass = material('Oxidised brass', (.34, .13, .024), .78, .32, grain=19)
silver = material('Pewter', (.6, .68, .73), .87, .24)
cork = material('Cork', (.32, .12, .044), rough=.69, grain=30)
leather = material('Oiled hide', (.195, .052, .019), rough=.41, grain=56)
ink = material('Dark leather', (.044, .014, .009), rough=.49, grain=35)
thread = material('Waxed linen', (.98, .57, .22), rough=.52)
clear = material('Blown glass', (.88, .95, 1), rough=.07, glass=.98)
azure = material('Lake enamel', (.008, .30, .55), .36, .13, .21)
amber = material('Sunstone', (.98, .29, .018), .29, .12, .53, .24)

def finish(o, mat, bevel=0):
    o.data.materials.append(mat)
    if bevel:
        mod = o.modifiers.new('Soft rim', 'BEVEL')
        mod.width, mod.segments = bevel, 4
        o.modifiers.new('Normals', 'WEIGHTED_NORMAL')
    return o

def box(at, size, mat, bevel=.03, angle=0):
    b.ops.mesh.primitive_cube_add(size=1, location=at, rotation=(0, angle, 0))
    o = b.context.object
    o.dimensions = size
    b.ops.object.transform_apply(location=False, rotation=False, scale=True)
    return finish(o, mat, bevel)

def orb(at, scale, mat, facets=False):
    b.ops.mesh.primitive_ico_sphere_add(subdivisions=2 if facets else 4, location=at)
    o = b.context.object
    o.scale = scale
    for p in o.data.polygons:
        p.use_smooth = not facets
    return finish(o, mat)

def hoop(at, r, tube, mat, upright=False):
    b.ops.mesh.primitive_torus_add(major_segments=64, minor_segments=12, major_radius=r,
        minor_radius=tube, location=at, rotation=(pi/2 if upright else 0, 0, 0))
    o = b.context.object
    for p in o.data.polygons:
        p.use_smooth = True
    return finish(o, mat)

def turn(profile, mat, sides=64, smooth=True):
    pts = [(r*cos(i*tau/sides), r*sin(i*tau/sides), z) for r, z in profile for i in range(sides)]
    faces = []
    for k in range(len(profile)-1):
        for i in range(sides):
            a, d = k*sides+i, k*sides+(i+1)%sides
            faces.append((a, d, d+sides, a+sides))
    faces.extend([tuple(reversed(range(sides))), tuple(range(len(pts)-sides, len(pts)))])
    mesh = b.data.meshes.new('Turned profile')
    mesh.from_pydata(pts, [], faces)
    obj = b.data.objects.new('Vessel', mesh)
    scene.collection.objects.link(obj)
    for p in mesh.polygons:
        p.use_smooth = smooth and len(p.vertices)==4
    return finish(obj, mat)

def render(name):
    scene.render.filepath = str(out / ('T_' + name + '.png'))
    b.ops.render.render(write_still=True)
    for o in list(scene.objects):
        if o.type == 'MESH':
            b.data.objects.remove(o, do_unlink=True)

for name, colour, profile, sides in [
    ('Life', (.86, .002, .018), [(.52,.09),(.75,.18),(.95,.38),(1.12,.75),(1.15,1.1),(1.07,1.48),(.89,1.77),(.53,2.04)], 64),
    ('Mana', (.003, .117, .96), [(.68,.09),(.88,.15),(1.05,.39),(1.04,.82),(.95,1.13),(.74,1.54),(.53,1.92),(.43,2.13)], 12),
    ('Endurance', (.006, .69, .16), [(.62,.09),(.79,.17),(.93,.55),(.93,1.45),(.88,1.69),(.60,1.93),(.43,2.12)], 8)]:
    neck = profile + [(.39,2.22),(.37,2.39),(.38,2.59),(.48,2.64),(.48,2.78),(.43,2.84)]
    turn(neck+[(.31,2.85)]+[(r-.076,z+.035) for r,z in reversed(neck[:-2])],clear,sides,sides>16)
    elixir = material(name,colour,rough=.135,glow=.36,glass=.27)
    turn([(r-.10,z+.07) for r,z in profile[:-2]], elixir, sides, sides>16)
    turn([(.28,2.59),(.35,3.14),(.32,3.19)],cork)
    for z,r,w,m in [(2.44,.39,.094,brass),(2.37,.42,.035,gold),(2.52,.42,.035,gold),
                    (2.75,.48,.047,gold),(.13,profile[0][0]+.11,.044,brass)]:
        hoop((0,0,z),r,w,m)
    for i in range(22):
        a=tau*i/22
        orb((.49*cos(a),.49*sin(a),2.445),(.023,.023,.027),gold)
    y = -profile[3][0]-.08
    for sign in (-1,1):
        box((.23*sign,(y-.39)/2,1.93),(.048,.055,1.44),brass,.019,sign*.21).rotation_euler.x=-.55
    orb((0,y,1.33),(.30,.105,.30),brass)
    hoop((0,y-.074,1.33),.24,.036,gold,True)
    if name=='Life':
        box((0,y-.13,1.33),(.29,.06,.09),thread)
        box((0,y-.13,1.33),(.09,.06,.29),thread)
    elif name=='Mana':
        box((0,y-.14,1.33),(.21,.065,.21),azure,.02,pi/4)
    else:
        orb((0,y-.14,1.33),(.086,.06,.18),thread).rotation_euler.y=.52
    render(name)

for fancy in (False, True):
    trim = gold if fancy else silver
    hoop((0,0,1.52),1.07,.14,brass,True)
    hoop((0,-.13,1.52),1.07,.057,trim,True)
    if fancy:
        for i in range(12):
            a=i*tau/12
            box((1.23*sin(a),0,1.52+1.23*cos(a)),(.18,.2,.71 if i%3==0 else .45),gold,.065,a)
        orb((0,0,1.52),(1,.28,1),azure)
        hoop((0,-.25,1.52),.65,.091,gold,True)
        orb((0,-.28,1.52),(.57,.24,.57),amber,True)
    else:
        box((0,-.21,1.52),(.14,.16,2.52),silver,.055,.65)
        orb((-.66,-.26,.62),(.31,.22,.31),gold)
    render('SunClasp' if fancy else 'Clasp')
orb((0,0,1.52),(1.17,1,1.36),amber,True)
render('Sunstone')
box((0,0,1.52),(3.29,.44,.91),leather,.13)
for i in range(16):
    for side in (-1,1):
        box((-1.49+i*.2,-.225,1.52+side*.31),(.123,.028,.027),thread,.01)
for s in (-1,1):
    box((s*.72,-.30,1.52),(.155,.24,1.26),gold,.07)
    box((0,-.30,1.52+s*.55),(1.47,.24,.155),gold,.07)
box((0,-.46,1.52),(1.63,.12,.11),brass,.045)
for i in (-1,1):
    orb((i*1.18,-.22,1.52),(.10,.04,.10),gold)
render('Belt')
box((0,0,.35),(2.52,1.18,.37),ink,.17)
box((-.08,0,.77),(2.34,1.12,.80),leather,.34)
box((.46,0,1.76),(1.32,1.22,2.24),leather,.31)
box((.46,0,2.74),(1.56,1.41,.47),cork,.13)
for i in (1.29,2.21):
    box((.44,0,i),(1.46,1.36,.22),ink,.07)
    box((.65,-.69,i),(.43,.13,.38),gold,.05)
    box((.65,-.76,i),(.27,.03,.17),ink,.02)
for i in range(7):
    box((.11,-.615,1.36+i*.175),(.054,.033,.108),thread,.01)
render('Boots')
orb((0,0,1.47),(1.55,1,1.0),material('Crust',(.61,.197,.028),rough=.7,grain=31))
for i in (-1,0,1):
    orb((i*.69,-.57,2.19-.11*abs(i)),(.13,.34,.43),thread).rotation_euler.y=.42
render('Bread')
