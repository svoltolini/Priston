"""Render fixed HUD portraits from the bound characters, independent of streaming and speed."""
from pathlib import Path
from math import sin, cos, radians
import sys

import bpy
from mathutils import Vector

# Head centre, width of the square and viewing angle for the circular HUD frame.
profiles = {
    'SunwellMage':(-.052,.01,1.663,.44,19),
    'CourtMage':(0,-.02,1.627,.49,18),
    'Knight':(-.052,-.025,1.646,.54,-6),
    'Archer':(-.04,-.04,1.551,.53,18),
    'Cleric':(0,0,1.601,.49,22),
    'Orc':(-.056,-.09,1.710,.62,25),
    'Berserker':(.11,.01,1.736,.53,20)
}


def render(file):
    name = file.stem.removesuffix('_Rigged')
    bpy.ops.wm.open_mainfile(filepath=str(file),load_ui=False,use_scripts=False)
    scene = bpy.context.scene
    scene.frame_set(17)
    scene.render.engine = 'CYCLES'
    scene.cycles.samples = 24
    scene.cycles.use_denoising = True
    scene.cycles.max_bounces = 3
    scene.world = bpy.data.worlds.new('Sunwell')
    scene.world.color = (.042,.094,.122)
    scene.render.resolution_x = scene.render.resolution_y = 512
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = 'PNG'
    x,y,z,span,angle = profiles[name]
    aim = Vector((x,y,z))

    def point(obj):
        obj.rotation_euler = (aim-obj.location).to_track_quat('-Z','Y').to_euler()

    bpy.ops.object.camera_add()
    lens = scene.camera = bpy.context.object
    lens.data.type = 'ORTHO'
    lens.data.ortho_scale = span
    lens.location = aim+Vector((2*sin(radians(angle)),-2*cos(radians(angle)),.095))
    point(lens)
    for where,colour,power,size in [
            ((-.8,-1.3,.87),(1.,.89,.75),78,1.05),
            ((1.2,-.95,.38),(.72,.84,1.),28,1.18),
            ((.7,1.1,.67),(.60,.84,1.),124,.66),
            ((-.9,.82,.54),(1.,.65,.32),100,.78)]:
        bpy.ops.object.light_add(type='AREA',location=aim+Vector(where))
        lamp = bpy.context.object
        lamp.data.energy = power
        lamp.data.color = colour
        lamp.data.size = size
        point(lamp)
    scene.render.filepath = str(file.with_name('T_'+name+'_Portrait.png'))
    bpy.ops.render.render(write_still=True)


for arg in sys.argv[sys.argv.index('--')+1:]:
    render(Path(arg).resolve())
