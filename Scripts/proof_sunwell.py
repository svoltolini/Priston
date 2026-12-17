"""Open completed masters read-only and render turnarounds in neutral studio light."""
from pathlib import Path
import sys
import math
import bpy
from mathutils import Vector

args=sys.argv[sys.argv.index("--")+1:]
out=Path(args[0])
out.mkdir(parents=True,exist_ok=True)
for filename in args[1:]:
    path=Path(filename)
    bpy.ops.wm.open_mainfile(filepath=str(path),load_ui=False,use_scripts=False)
    scene=bpy.context.scene
    sources=[o for o in scene.objects if o.type=="MESH"]
    for o in sources:
        assert o.data.color_attributes.get("Pigment") and o.location.length < .00001
        assert not o.data.validate(verbose=True), o.name
    corners=[o.matrix_world @ Vector(p) for o in sources for p in o.bound_box]
    near,far=[Vector([fn(p[i] for p in corners) for i in range(3)]) for fn in (min,max)]
    focus=(near+far)*.5
    span=max(far-near)
    print("PROOF",path.name,len(sources),near,far,flush=True)
    scene.render.engine="CYCLES"
    scene.cycles.samples=4
    scene.cycles.max_bounces=3
    scene.cycles.use_denoising=True
    scene.render.resolution_x=700
    scene.render.resolution_y=800
    scene.render.resolution_percentage=100
    scene.world=bpy.data.worlds.new("Porcelain")
    scene.world.color=(.55,.63,.74)
    bpy.ops.object.camera_add()
    eye=scene.camera=bpy.context.object
    eye.data.type='ORTHO'
    eye.data.ortho_scale=span*1.43
    bpy.ops.object.light_add(type="SUN")
    key=bpy.context.object
    key.data.energy=4
    key.data.angle=.17
    key.data.color=(1,.86,.66)
    for i,v in enumerate(((.46,-1,.32),(-.65,1,.55),(-1,-.45,.18),(1,.7,.26))):
        eye.location=focus+Vector(v)*span*2
        eye.rotation_euler=(focus-eye.location).to_track_quat('-Z','Y').to_euler()
        key.rotation_euler=Vector((v[1]*.75-v[0],-v[0]*.68-v[1],-1.4)).to_track_quat('-Z','Y').to_euler()
        scene.render.filepath=str(out/(path.stem+str(i)+".png"))
        bpy.ops.render.render(write_still=True)
