"""Local, original Sunwell character workshop. Dimensions in cm, facing -Y.
Blender --background --factory-startup --python resident_models.py -- DIRECTORY [NAMES...]
"""
import bpy
import sys
import random
from math import pi, sin, cos, exp
from mathutils import Vector, Quaternion
from pathlib import Path

out,*selected=sys.argv[sys.argv.index('--')+1:]
out=Path(out)
out.mkdir(parents=True,exist_ok=True)
# Coat, trim, hair, skin, stature and headwear
designs = {
    'Mira': ('872643','ebad47','52212a','e4a179',1.00,'plume'),
    'Rowan': ('c1a477','8a5129','71371b','c98251',1.04,'straw'),
    'Elsbet': ('175554','b34e31','77351e','d18d69',.976,'kerchief'),
    'Oswin': ('396959','884127','402523','b8754c',.99,'coif'),
    'Aldren': ('802c3d','1f5680','493635','c28963',1.06,'circlet'),
    'Tobin': ('234d42','978159','644333','ba794d',1.01,'felt'),
    'Anselm': ('283d7f','ae3840','c9b89a','d6a174',1.02,'scholar'),
    'Silvan': ('652137','272338','332129','a56745',1.01,'beret'),
    'Reto': ('90512b','c79b49','884621','d29869',1.03,'cap'),
    'Lukas': ('452f32','744331','352325','955937',1.07,'band'),
    'Ulrich': ('846c47','e7d5b2','74543a','ce9065',1.02,'flour'),
    'Matthias': ('283e5a','878577','703a25','d09a7c',1.05,'hood')
}
gold,flax,ink,hide='e5aa50','f5e2c0','261b22','542f26'

def lin(c):
    return tuple((int(c[i:i+2],16)/255)**2.2 for i in (0,2,4))

def build(name,coat,edge,hair,skin,scale,hat):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.render.fps=30
    scene.frame_start=0
    scene.frame_end=120
    vertices,faces,colors,weights,uv=[],[],[],{},[]
    rng=random.Random(name)
    woman=name in ('Elsbet','Mira')
    broad=name in ('Ulrich','Lukas','Elsbet','Oswin')
    w=1.12 if broad else .95 if woman else 1.02
    def point(coords,tone,joint,gain=1):
        k=len(vertices)
        vertices.append(Vector(coords)*(.01*scale))
        colors.append((*[min(1,x*gain) for x in lin(tone)],1))
        if isinstance(joint,str): joint={joint:1.}
        for j,weight in joint.items():
            weights.setdefault((j,weight),[]).append(k)
        return k

    def grid(rows,n,fn,closed=True):
        start=len(vertices)
        step=n if closed else n+1
        for r in range(rows):
            for i in range(step): fn(r,i)
        for r in range(rows-1):
            for i in range(n):
                a=start+r*step+i
                b=start+r*step+(i+1)%step
                faces.append((a,b,b+step,a+step))
                uv.extend([(i/n,r/(rows-1)),((i+1)/n,r/(rows-1)),((i+1)/n,(r+1)/(rows-1)),(i/n,(r+1)/(rows-1))])

    def loft(joint,tone,sections,n=28,fold=0,arc=pi,offset=0,shape=None):
        # sections are height, width, depth, horizontal and depth offsets
        def place(k,i):
            z,a,b,x,y=(tuple(sections[k])+(0,0))[:5]
            t=(i*2/n-1)*arc+offset
            dr=fold*(.72*sin(14*t+z*.03)+.26*sin(21*t))
            p=(x+(a+dr)*sin(t),y-(b+dr)*cos(t),z)
            gain=1+.08*dr
            if shape: p,gain=shape(p,t)
            point(p,tone,joint(z) if callable(joint) else joint,gain)
        grid(len(sections),n,place,arc==pi)

    def bead(joint,tone,p,size,n=12,axis=None):
        m=n//2
        def place(k,i):
            t=i*2*pi/n
            a=(k/m-.5)*3.132
            v=Vector((size[0]*cos(a)*sin(t),-size[1]*cos(a)*cos(t),size[2]*sin(a)))
            if axis: v=axis@v
            point(Vector(p)+v,tone,joint,.91+.09*sin(a))
        grid(m+1,n,place)

    def cord(joint,tone,points,radii,n=8):
        # Tapered tube following a continuous tangent frame.
        v=list(map(Vector,points))
        last=None
        for k,p in enumerate(v):
            d=(v[min(k+1,len(v)-1)]-v[max(0,k-1)]).normalized()
            u=d.orthogonal().normalized() if last is None else (last-last.dot(d)*d).normalized()
            last=u
            q=d.cross(u)
            radius=radii[k] if isinstance(radii,list) else radii
            for i in range(n):
                a=i*2*pi/n
                point(p+(u*cos(a)+q*sin(a))*radius,tone,joint)
        start=len(vertices)-n*len(v)
        for j in range(len(v)-1):
            for i in range(n):
                a=start+j*n+i
                b=start+j*n+(i+1)%n
                faces.append((a,b,b+n,a+n))
                uv.extend([(i/n,j*.2),((i+1)/n,j*.2),((i+1)/n,(j+1)*.2),(i/n,(j+1)*.2)])

    bones={}
    def bone(key,parent,p,q):
        bones[key]=(parent,Vector(p)*(.01*scale),Vector(q)*(.01*scale))
    bone('pelvis',None,(0,0,91),(0,0,109))
    bone('spine','pelvis',(0,0,109),(0,0,142))
    bone('neck_01','spine',(0,0,142),(0,-1,151))
    bone('head','neck_01',(0,-1,151),(0,-1,175))
    for j,z in [('jaw',152),('brow',164),('gaze',160),('lid',161),('lip',154)]:
        bone(j,'head',(0,-9,z),(0,-10,z))
    for s,suffix in [(1,'_l'),(-1,'_r')]:
        a,b,c,d=[k+suffix for k in ('upperarm','lowerarm','hand','middle_01')]
        x=18*w*s
        shoulder=(x,0,137)
        elbow=(x+s*5,1,107)
        wrist=(x+5*s,-6,82)
        palm=(x+5*s,-8,74)
        bone(a,'spine',shoulder,elbow)
        bone(b,a,elbow,wrist)
        bone(c,b,wrist,palm)
        bone(d,c,palm,(palm[0],-9,67))
        bead(a,coat,shoulder,(7.7,9,8),18)
        loft(a,flax if name!='Aldren' else coat,[(105,5.1,5.3,x+s*5,1),(109,7,7,x+s*4.8,1),(119,7.4,7.8,x+s*3),(132,7.2,7,x),(138,5,5,x)],24,.34)
        bead(b,skin,(wrist[0],-2,95),(4.8,5.4,15),16,Quaternion((1,0,0),-.26))
        for k in range(3):
            loft(b,flax,[(99+k*2,5.6,6,wrist[0],-.7),(100+k*2,6.6,6.8,wrist[0],-.7),(102+k*2,5.8,6,wrist[0],-.3)],22,.21)
        loft(b,edge,[(82,3.7,4,wrist[0],-6),(85,4.5,5,wrist[0],-5),(91,4.4,5,wrist[0],-4)],20)
        loft(b,gold,[(84,4.4,4.9,wrist[0],-5.4),(85,4.6,5.1,wrist[0],-5.3)],20)
        bead(c,skin,(palm[0],-7,78),(2.9,4.5,6),16)
        for i,length in enumerate([6.9,7.4,6.9,5.7]):
            px=palm[0]
            y=-11+i*1.85
            finger=['index_01','middle_01','ring_01','pinky_01'][i]+suffix
            if i!=1: bone(finger,c,(px,y,75),(px-.6*s,y,69))
            cord(finger,skin,[(px,y,76),(px,y,73),(px-s*.35,y,75-length*.66),(px-s*1.5,y,75-length),(px-s*1.8,y,74.6-length)],[1,1,.88,.81,.27])
        cord(c,skin,[(palm[0],-9,80),(palm[0]-1*s,-12,78),(palm[0]-3*s,-13,74),(palm[0]-3*s,-13,73.5)],[1.9,1.5,1.2,.3])
        t,k,f=[j+suffix for j in ('thigh','calf','foot')]
        x=10*s
        bone(t,'pelvis',(x,0,92),(x,-2,49))
        bone(k,t,(x,-2,49),(x,0,9))
        bone(f,k,(x,0,9),(x,-14,5))
        loft(t,'332934',[(45,6,7,x,-2),(58,8,9,x),(85,10,11,x),(95,9,9,x)])
        loft(k,hide,[(6,6,7,x),(20,6,6,x),(36,7.2,8,x),(49,6.5,7.5,x,-2)])
        for z in [17,29,35,39]:
            loft(k,'955332',[(z,7.5,8.5,x),(z+2,7.5,8.5,x)])
        loft(f,hide,[(1,7,14,x,-6),(4,7.6,14.6,x,-6),(8,7,13,x,-6),(13,6,7,x),(14,1,1,x)])
        loft(f,ink,[(0,.1,.1,x,-5),(.1,7.4,14.8,x,-6),(2.7,7.5,14.9,x,-6)])
    def waist(z):
        mix=min(1,max(0,(z-100)/16))
        return {'pelvis':1-mix,'spine':mix}
    bottom=48 if woman or name in ('Aldren','Anselm','Matthias') else 74
    radius=(27 if bottom==48 else 23)*w
    loft(waist,coat,[(bottom,radius,20),(bottom+4,radius,20),(83,22*w,16),(103,15*w,12),(113,16*w,12),(127,19*w,15,0,-1),(136,21*w,12),(141,17*w,9),(145,7,6)],56,.61)
    for z in [bottom+1,bottom+4]:
        loft('pelvis',edge,[(z,radius+.35,20.4),(z+1.2,radius+.2,20.3)],56,.62)
    if name in ('Elsbet','Ulrich','Oswin','Lukas','Reto'):
        apron=flax if name in ('Elsbet','Ulrich') else edge
        loft(waist,apron,[(bottom-1,radius+1,22),(bottom+3,radius+1,22),(84,24*w,18),(104,17*w,13.5),(126,21*w,17,0,-1),(134,22*w,15,0,-1)],36,.44,.73)
        for s in (-1,1):
            cord('spine',apron,[(s*10,-14,130),(s*13,-11,139),(s*12,-5,144),(s*11,8,142)],1.85)
        for z in [bottom+2,bottom+5]:
            loft('pelvis',coat,[(z,radius+1.3,22.3),(z+.7,radius+1.3,22.3)],36,.44,.73)
        for i in range(36):
            bead('pelvis','ffefcf',(rng.uniform(-7,6),-18.3,rng.uniform(81,85)),(.27,.23,.3),6)
    else:
        for i in range(6):
            bead('spine',gold,(0,-16+.29*abs(i*5-18),110+i*5),(.66,.82,.81))
        for s in [-1,1]:
            cord('spine',edge,[(s*15,2,141),(s*12,-9,141),(s*7,-14,133),(0,-16,121)],[1.76,1.86,1.46,.97])
    if hat=='plume':
        for j in range(-3,4):
            bead('head',gold,(j*1.08,-13.86+.11*abs(j),170+1.26*cos(j*pi*.5)),(.38,.4,.41))
    if hat=='kerchief':
        for s in (-1,1):
            cord('spine','90412d',[(s*10,-15,133),(s*11,-15,130),(s*12,-14.75,127),(s*12.4,-13.44,122)],.54)
            for j in range(6):
                bead('spine',gold,(s*(10+j*.38),-15.8,131-j),(.29,.36,.41),8)
    loft('pelvis',hide,[(98,18.8*w,15),(104,17.3*w,14)],40)
    bead('pelvis',gold,(0,-14.9,101),(4,1.2,3.6))
    bead('pelvis',coat,(0,-16,101),(2.3,.65,2.3))
    loft('neck_01',skin,[(139,6.7,6.8),(153,5.7,6)])
    loft('spine',edge,[(137,16,14),(141,14,12),(145,10,9),(146,6.5,6.8)],36,.28)
    loft('spine',gold,[(137,16.3,14.38),(137.65,16.21,14.25)],36,.21)
    bead('spine',gold,(0,-12,141),(2.7,1.5,2.9))
    bead('spine','23877e',(0,-13.45,141),(1.52,.69,1.71))
    # Contoured face, recessed eye sockets and a continuous chin.
    width=1.08 if broad else 1 if woman else 1.04
    def sculpt(p,t):
        x,y,z=p
        front=max(0,cos(t))**2
        def gaussian(a,b,u,v):
            return exp(-((abs(x)-a)/u)**2-((z-b)/v)**2)*front
        cheek=gaussian(5,157,3,2.5)
        socket=gaussian(4,160.3,2.4,1.6)
        y+=.64*socket-.95*cheek-.66*gaussian(0,154,3,2)
        return (x*width,y,z),.95-.19*socket+.065*cheek
    loft('head',skin,[(148,.6,1,0,-5),(148.6,3.5,4,0,-4),(150.5,6.3,6.4,0,-2.3),(153,8.3,8.1,0,-1.4),
        (155,9.4,9.6,0,-.4),(157,10,10.4),(159,10.4,10.7),(160.5,10.6,10.7),(162,10.7,10.8),
        (164,10.8,10.9),(167,10.6,10.7),(171,9.3,9.6),(174,5.5,6),(175,.2,.2)],48,shape=sculpt)
    loft('head',skin,[(155.2,.4,.5,0,-11),(155.8,1.37,1.55,0,-11.45),(156.7,1.26,1.72,0,-11.55),(158,1,1.4,0,-10.6),(162,.75,.75,0,-10.4)],20)
    for s in [-1,1]:
        bead('head',skin,(s*10.3,0,157.5),(1.81,1.77,3.15),16)
        bead('head',gold,(s*10.9,-1,154.8),(.64,.65,1.05))
        bead('head',skin,(s*1.06,-11.36,155.96),(.81,1.04,.68))
        bead('head','764037',(s*.94,-12.16,155.72),(.44,.33,.21))
        x=s*4.13
        # Almond outline, limbal ring, iris, pupil and pin light
        bead('head','552632',(x,-9.61,160.12),(2.69,1.16,1.59),24)
        bead('head','fff0db',(x,-9.9,160.04),(2.47,1.11,1.33),24)
        for y,r,tint in [(-10.95,1.28,ink),(-11.06,1.06,'397568' if name=='Mira' else '90512c'),(-11.21,.68,ink)]:
            bead('gaze',tint,(x,y,160.04),(r,.18,r),16)
        bead('gaze','fff8df',(x-.37,-11.4,160.56),(.28,.11,.28))
        bead('lid',skin,(x,-7.15,160.04),(2.84,1.26,1.63),20)
        cord('head',hair,[(s*1.7,-10.38,160.2),(s*2.9,-11.12,161.26),(x,-11.32,161.5),(s*5.62,-10.86,161.27),(s*6.94,-10,160.52)],[.07,.16,.24,.24,.05])
        cord('brow',hair,[(s*1.8,-11.12,162.68),(s*3.8,-10.87,163.42),(s*5.3,-10.31,163.71),(s*7.34,-8.68,162.89)],[.24,.46,.39,.07])
        for i in range(6):
            xx=rng.uniform(3.8,6.3)
            bead('head','ae6045',(s*xx,-10.47+.37*(xx-4),rng.uniform(156.8,158)),(.13,.16,.12),6)
        if not woman and name in ('Anselm','Ulrich','Tobin','Lukas','Oswin'):
            cord('head',hair,[(s*9,-4,156),(s*7,-6,152),(s*4,-8,149),(0,-8.8,145 if name=='Anselm' else 148)],[1.3,2.5,2.67,2.4],14)
            cord('head',hair,[(0,-11,155),(s*2.5,-10.6,154.5),(s*4,-9.5,153)],[.68,1.06,.43])
    bead('head','46202a',(0,-10.77,153.17),(2.8,.43,.46),20)
    cord('lip','ae4d47',[(-3.1,-10.27,153.97),(-1.1,-11.2,153.79),(0,-11.26,153.67),(1.1,-11.2,153.79),(3.1,-10.27,153.97)],[.09,.4,.29,.4,.09])
    cord('jaw','c8685c',[(-3,-10.28,153.93),(-1.64,-11.05,153.24),(0,-11.34,153.12),(1.64,-11.05,153.24),(3,-10.28,153.93)],[.09,.38,.51,.38,.09])
    bead('head',hair,(0,3.9,165),(11.87,10.35,12.86),24)
    for s in [-1,1]:
        cap=hat in ('kerchief','coif','flour','hood')
        for i in range(6):
            u=i/5
            cord('head',hair if i%3 else ('a25736' if hat=='kerchief' else '58332b'),
                [(s*(2+u),-3 if cap else -6,174.5),(s*(4+4*u),(-5 if cap else -9)+4*u,170.6),(s*(8.5+2*u),(-5 if cap else -7)+5*u,166),(s*(9.7+1.5*u),-4+3*u,154+u*6)],
                [1.7,2.5,1.9,.27],10)
        if cap:
            for j in range(4):
                cord('head',hair if j%2 else '8a492a',
                     [(s*(6+j),-8+j*.6,165.5),(s*(8+j*.75),-7.8+j*.9,164),(s*(10+j*.52),-6.1+j,161.5),
                      (s*(11+j*.3),-5.6+j,158),(s*(10.6+j*.47),-6+j,155+j*.42)],
                     [1.4,1.45,1.22,1.05,.17],10)
        if name=='Mira':
            for j in range(11):
                bead('head',hair if j%2 else '71322e',(s*(10+1.33*sin(j*3)),2-j*.27,158-j*1.61),(2.24,3.32,2.54))
            bead('head',gold,(s*10,-1,141),(2.1,2.7,1))
    if hat in ('plume','straw','felt'):
        straw=hat=='straw'
        r=23 if straw else 19
        base='cc974b' if straw else coat
        loft('head',base,[(166,11,11),(167,r,r),(167.9,r+.1,r+.1),(168.6,14,14),(170,13.5,13.5),(178,11,11),(180,9,9),(180.4,.1,.1)],48)
        loft('head',edge,[(167,r+.3,r+.3),(167.65,r+.42,r+.42),(168,r+.24,r+.24)],48)
        loft('head',edge,[(168.5,14.26,14.26),(172,13.44,13.44)],48)
        if straw:
            for j in range(9):
                loft('head','90632e',[(168+.07*j,r-j,r-j),(168.1+.07*j,r-j-.24,r-j-.24)],48)
        if hat=='plume':
            for j in range(24):
                f=j/23
                a=12+6*f*f
                z=171+22*f
                for k in (-1,1):
                    w=sin(f*pi)**.7*4.9
                    cord('head',flax if j%3 else 'f1cf8a',[(a,-8+6*f,z),(a+k*.44*w,-8+6*f+k*w*.5,z+1.1),(a+k*.85*w,-8+6*f+k*w,z+2.4)],[.48,.59,.035])
            cord('head',gold,[(12,-8.4,170),(13.5,-5.5,182),(18,-2.5,194)],[.51,.32,.1])
            bead('head',gold,(12,-8.3,170),(2.9,1.66,2.8))
    elif hat in ('kerchief','coif','flour','hood'):
        textile=coat if hat=='hood' else flax
        bead('head',hair,(0,13,163),(9.2,8.7,8.5),24)
        loft('head',textile,[(165,12.5,13.6,0,2),(168,13.55,14.5,0,2),(173,14,14.9,0,3),(178,12.5,14.5,0,4),(181,8.9,10.3,0,5),(182,.1,.1,0,6)],48,.28)
        loft('head',edge,[(165,13.68,14.43,0,2),(167,14.01,14.83,0,2)],48)
        for i in range(-10,11):
            a=i*.12
            bead('head',flax if hat=='kerchief' else gold,(14.11*sin(a),2-14.89*cos(a),165.87),(.22,.22,.22),8)
        for s in (-1,1):
            cord('head',textile,[(s*3,15,169),(s*6,17,163),(s*8,16,148)],[2.4,3.1,.48])
    elif hat in ('circlet','band'):
        loft('head',gold if hat=='circlet' else edge,[(165.5,12.4,12.4),(168,12.7,12.7)],36)
    else:
        bead('head',edge,(-2,1,171),(15.1,14.6,7.7 if hat!='scholar' else 11.5),28)
        loft('head',ink,[(165.8,12.4,12.4),(168.4,13.6,13.6)],36)
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(vertices,[],faces)
    mesh.update()
    assert len(uv)==len(mesh.loops)
    for p in mesh.polygons: p.use_smooth=True
    mesh.uv_layers.new(name='Loom').data.foreach_set('uv',[v for pair in uv for v in pair])
    attr=mesh.color_attributes.new(name='Pigment',type='BYTE_COLOR',domain='POINT')
    attr.data.foreach_set('color',[v for col in colors for v in col])
    ob=bpy.data.objects.new(name,mesh)
    scene.collection.objects.link(ob)
    mat=bpy.data.materials.new('Wool')
    mat.use_nodes=True
    node=mat.node_tree.nodes.new('ShaderNodeVertexColor')
    node.layer_name='Pigment'
    mat.node_tree.links.new(node.outputs[0],mat.node_tree.nodes.get('Principled BSDF').inputs[0])
    mesh.materials.append(mat)
    rig=bpy.data.objects.new('ResidentRoot',bpy.data.armatures.new('Resident'))
    scene.collection.objects.link(rig)
    bpy.context.view_layer.objects.active=rig
    rig.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT')
    for key,(parent,h,t) in bones.items():
        b=rig.data.edit_bones.new(key)
        b.head,b.tail=h,t
        if parent: b.parent=rig.data.edit_bones[parent]
    bpy.ops.object.mode_set(mode='OBJECT')
    for (key,value),ids in weights.items():
        if value>0:
            group=ob.vertex_groups.get(key) or ob.vertex_groups.new(name=key)
            group.add(ids,value,'REPLACE')
    ob.modifiers.new('Tailoring','ARMATURE').object=rig
    ob.parent=rig
    ob.select_set(True)
    for i in range(0,121,4):
        t=i*pi/60
        for j,angle in [('spine',.018*sin(t)),('neck_01',-.016*sin(t)),('head',.026*cos(t))]:
            b=rig.pose.bones[j]
            b.rotation_quaternion=Quaternion((1,0,0),angle)
            b.keyframe_insert('rotation_quaternion',frame=i)
    scene.frame_set(0)
    rig.animation_data.action.name='A_'+name
    bpy.ops.wm.save_as_mainfile(filepath=str(out/(name+'.blend')))
    bpy.ops.export_scene.fbx(filepath=str(out/('SK_'+name+'.fbx')),use_selection=True,
        object_types={'ARMATURE','MESH'},add_leaf_bones=False,mesh_smooth_type='FACE',
        bake_anim_use_nla_strips=False,bake_anim_use_all_actions=False,bake_anim_simplify_factor=0,
        axis_forward='-Y',axis_up='Z',path_mode='STRIP')
    print('RESIDENT',name,len(vertices),len(faces)*2,len(bones),flush=True)

for person in selected or designs:
    build(person,*designs[person])
