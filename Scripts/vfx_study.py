"""Rebuild the original fountain / mill contact study in Blender 5.3, at metre scale.
The analytic curves are the construction lines used by MarketWeather.cpp.
Run in a factory-startup background Blender process with -- /new/Study.blend.
"""
from math import pi, sin, cos, acos, degrees
from pathlib import Path
import sys
import bpy

dest=Path(sys.argv[sys.argv.index('--')+1]).resolve()
if dest.exists(): raise FileExistsError(dest)
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
sc.unit_settings.system='METRIC'
sc.render.fps=60
sc.frame_end=600
def mat(name,color):
    m=bpy.data.materials.new(name)
    m.diffuse_color=(*color,1)
    return m
jade=mat('Spindrift • waterline',(.045,.38,.46))
brass=mat('Sunwell • old brass',(.76,.38,.065))
sky=mat('Jet • fresnel edge',(.41,.85,.93))
umber=mat('Sun Mill • timber',(.31,.087,.037))
def line(name,pts,radius,tint,closed=False):
    data=bpy.data.curves.new(name,'CURVE')
    data.dimensions='3D'
    data.bevel_depth=radius
    data.bevel_resolution=3
    spline=data.splines.new('POLY')
    spline.points.add(len(pts)-1)
    for point,p in zip(spline.points,pts):
        point.co=(*p[:3],1.)
        if len(p)>3:point.radius=p[3]
    spline.use_cyclic_u=closed
    ob=bpy.data.objects.new(name,data)
    sc.collection.objects.link(ob)
    data.materials.append(tint)
    return ob
def ring(name,x,y,z,r,w,col):
    return line(name,[(x+r*cos(i*pi/64),y+r*sin(i*pi/64),z) for i in range(128)],w,col,True)
ring('Coping',0,0,.77,1.98,.07,brass)
ring('Landing radius',0,0,.77,1.53,.009,jade)
ring('Shell',0,0,2.11,1.01,.022,brass)
for i in range(8):
    a=i*pi/4
    pts=[]
    for j in range(26):
        t=j/25
        r=1.01+.52*t
        pts.append((r*cos(a),r*sin(a),2.11+.23*t-1.57*t*t,1/(1+1.57*t)))
    assert abs(pts[-1][2]-.77)<.00001
    line('Jet %02d'%(i+1),pts,.078,sky)
    for j in range(3):
        ring('Landing %02d'%(i+1),*pts[-1][:3],.05+.11*j,.018-.004*j,sky)
bpy.ops.object.empty_add(type='PLAIN_AXES',location=(5,0,2.05))
wheel=bpy.context.object
wheel.name='Mill • 11.5 degrees per second'
wheel.rotation_mode='XYZ'
wheel.driver_add('rotation_euler',0).driver.expression='-(frame-1)*0.20071286398/60'
for s in (-1,1):
    rim=line('Wheel rim',[(s*.76,2.11*cos(i*pi/12),2.11*sin(i*pi/12)) for i in range(24)],.074,brass,True)
    rim.parent=wheel
for i in range(24):
    a=i*pi/12
    blade=line('Paddle %02d'%(i+1),[(s*.88,2.17*cos(a),2.17*sin(a)) for s in (-1,1)],.053,umber)
    blade.parent=wheel
line('Water level',[(5,-3,0),(5,3,0)],.014,jade)
for i in range(9):
    a=acos(2.05/2.17)+i*.31*pi/180
    vx=.4355*cos(a)
    vz=.4355*sin(a)+.21+i*.06
    pts=[]
    for j in range(40):
        t=j*.01
        z=2.05-2.17*cos(a)+vz*t-4.9*t*t
        if z<-.0001:break
        pts.append((4.25+.17*i,-2.17*sin(a)-vx*t,z))
    line('Blade runoff',pts,.013,sky)
print('PRISTON_STUDY jets=8 blades=24 exit_degrees=',degrees(acos(2.05/2.17)))
bpy.ops.wm.save_as_mainfile(filepath=str(dest))
