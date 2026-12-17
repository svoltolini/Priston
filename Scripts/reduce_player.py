"""Prepare the dense supplied GLBs for rigging in a separate Blender process."""
from pathlib import Path
import sys

import bpy

source, output = map(Path, sys.argv[sys.argv.index('--')+1:])
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(source))
body = max((o for o in bpy.context.scene.objects if o.type=='MESH'),key=lambda o:len(o.data.vertices))
bpy.context.view_layer.objects.active = body
bpy.ops.object.select_all(action='DESELECT')
body.select_set(True)
if source.stem=='archer':
    # Bake the supplied archer's existing pose before replacing the old skeleton.
    bpy.ops.object.convert(target='MESH')
else:
    decimate = body.modifiers.new(name='Field',type='DECIMATE')
    decimate.ratio = min(1,78000/len(body.data.polygons))
    decimate.use_collapse_triangulate = True
    bpy.ops.object.modifier_apply(modifier=decimate.name)
    for polygon in body.data.polygons:
        polygon.use_smooth = True
world = body.matrix_world.copy()
body.parent = None
body.matrix_world = world
for obj in list(bpy.context.scene.objects):
    if obj!=body:
        bpy.data.objects.remove(obj,do_unlink=True)
bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
body.name = source.stem
bpy.ops.wm.save_as_mainfile(filepath=str(output))
