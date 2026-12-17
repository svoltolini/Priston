"""Bake a chased relief in Blender and layer it over the original Priston atlases.
Run after craft_maps.py and alpine_maps.py, with the same throwaway output path.
Designer renders are linear data. No colour-managed artwork is mixed into masks.
"""
from pathlib import Path
import sys
import bpy
import numpy as np

out,designer=[Path(p).resolve() for p in sys.argv[sys.argv.index("--")+1:]]
bpy.ops.wm.read_factory_settings(use_empty=True)

def data(name):
    raw=(out/(name+".tga")).read_bytes()
    w,h=np.frombuffer(raw[12:16],dtype="<u2")
    assert raw[16:18]==bytes([32,40])
    return np.frombuffer(raw[18:],dtype="u1").reshape(h,w,4)[:,:,[2,1,0,3]].astype(np.float32)/255

def emit(name,pixels,source):
    raw=(out/(source+".tga")).read_bytes()[:18]
    assert np.isfinite(pixels).all()
    (out/(name+".tga")).write_bytes(raw+(pixels[:,:,[2,1,0,3]].clip(0,1)*255+.5).astype(np.uint8).tobytes())

def field(name):
    mask=bpy.data.images.load(str(designer/("SunwellSurface_Quarry_"+name+".png")))
    mask.colorspace_settings.name="Non-Color"
    mask.pack()
    a=np.asarray(mask.pixels[:],np.float32).reshape(1024,1024,4)[::-1,:,0]
    assert a.std()>.002
    return ((a-a.mean())/a.std()).clip(-2.8,2.8)

large,grain,pocks=[field(n) for n in ("Lichen","Scale","Oxide")]
scene=bpy.context.scene
scene.render.engine="CYCLES"
scene.cycles.samples=2
bpy.ops.mesh.primitive_plane_add()
low=bpy.context.object
low.name="Relief • unwrapped receiver"
mat=bpy.data.materials.new("Weathering master")
mat.use_nodes=True
low.data.materials.append(mat)
image=bpy.data.images.new("Planished relief",1024,1024,alpha=False,float_buffer=True)
image.colorspace_settings.name="Non-Color"
target=mat.node_tree.nodes.new('ShaderNodeTexImage')
target.image=image
mat.node_tree.nodes.active=target
bpy.ops.mesh.primitive_grid_add(x_subdivisions=192,y_subdivisions=192,size=2)
high=bpy.context.object
high.name="Dimpled copper • editable hammer bed"
v=high.data.vertices
co=np.zeros(len(v)*3,np.float32)
v.foreach_get('co',co)
x,y=co[::3],co[1::3]
j,i=[np.round((a+1)*512).astype(int)%1024 for a in (x,-y)]
co[2::3]=.021+.0019*grain[i,j]+.00064*pocks[i,j]+.001*large[i,j]
v.foreach_set("co",co)
high.data.update()
for poly in high.data.polygons: poly.use_smooth=True
low.select_set(True)
bpy.context.view_layer.objects.active=low
result=bpy.ops.object.bake(type="NORMAL",normal_space="TANGENT",use_selected_to_active=True,
                           cage_extrusion=.075,max_ray_distance=.12,margin=0)
assert "FINISHED" in result
normal=np.asarray(image.pixels[:],np.float32).reshape(1024,1024,4)[::-1,:,:2]-.5
normal[:,:,1]*=-1 # Blender +V up to the project's top-down derivative
assert .003<normal.std()<.25
print("BAKE tangent deviation",normal.std(),flush=True)
image.pack()
bpy.ops.wm.save_as_mainfile(filepath=str(out/"Planished.blend"))

def layer(a,slopes,value,rough):
    a[:,:,:2]+=slopes
    a[:,:,2]+=value
    a[:,:,3]+=rough

atlas=data("T_CraftDetail")
# Preserve each quadrant's gutter, mips and directional grain.
oak=atlas[:1024,:1024]
stone=atlas[:1024,1024:]
chalk=atlas[1024:,:1024]
roof=atlas[1024:,1024:]
groove=np.maximum(0,.47-oak[:,:,2])
layer(oak,normal*.12,.018*large+.009*pocks-.14*groove,.065*grain)
layer(stone,normal*.43,.018*grain+.025*large-.035*np.maximum(pocks-1,0),.03*pocks)
layer(chalk,normal*.24,.021*grain+.019*large+.009*pocks,.021*large)
layer(roof,normal*.63,.033*grain+.024*large,.05*pocks+.033*large)
emit("T_BellJoinery",atlas,"T_CraftDetail")
lime=data("T_Limewash")
layer(lime,normal*.46,.031*grain+.017*pocks,.031*large)
emit("T_BellRender",lime,"T_Limewash")
sett=data("T_Sett")
layer(sett,normal*.59,.023*grain+.045*large+.015*pocks,.038*large)
emit("T_BellPaving",sett,"T_Sett")
pool=data("T_Current")
pool[:,:,:2]=.5+.91*(pool[:,:,:2]-.5)
pool[:,:,2]+=.028*grain
pool[:,:,3]+=.029*large
emit("T_BellWater",pool,"T_Current")
for key in ("Joinery","Render","Paving","Water"):
    a=data("T_Bell"+key)
    print("MAP",key,a.shape,np.mean(a,axis=(0,1)),np.std(a,axis=(0,1)),flush=True)
