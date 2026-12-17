"""Windbell Vale. Blender metres, construction dimensions in centimetres.
Run from Blender in a new output directory. No shipping dependency on Python.
"""
import math, sys, random
from pathlib import Path
from math import sin,cos,pi
from mathutils import Vector,Matrix
from mathutils.bvhtree import BVHTree
import bpy,bmesh
sys.path.insert(0,str(Path(__file__).resolve().parent.parent))
import blender_parts as bp
from blender_parts import box,loft,solid,rod,lathe,finish,parts,out

wood=0x985736; inner=0xc58a54; end=0xe0af6d; dark=0x583021; beam=0x743d27
red=0xb64229; jade=0x176464; jade2=0x388975; cream=0xffe5a3; iron=0x423c40
bell=0xc78a41; rim=0xf1be61; green=0x468477; bronze=0x946038; black=0x312529
rock=0xb2a38b; chalk=0xddc8a0; basalt=0x6c6970
OAK,SHINGLE,METAL,STONE,LEAF=range(5)
V=Vector
def group(label,kind=OAK,bevel=1):
    if not bp.verts: return
    finish(label,bevel if level==0 else 0)
    ob=parts[-1]; ob['surface']=kind
    if level==0 and ob.modifiers: ob.modifiers[0].harden_normals=False

def timber(a,b,w,h,col,axis=None):
    a,b=V(a),V(b)
    d=(b-a).normalized()
    side=d.cross(V(axis) if axis else V((0,0,1)) if abs(d.z)<.97 else V((1,0,0))).normalized()
    up=d.cross(side)
    corners=[side*i*w/2+up*j*h/2 for i,j in ((1,1),(-1,1),(-1,-1),(1,-1))]
    loft([a+v for v in corners],[b+v for v in corners],col)

def profile(p,axis,steps,colors,n=24):
    # A closed section, including the inner wall. Keep continuous normals on the turned surfaces.
    d=V(axis).normalized(); a=d.orthogonal().normalized(); b=d.cross(a)
    coords=[V(p)+z*d+r*(a*cos(i*2*pi/n)+b*sin(i*2*pi/n)) for z,r in steps for i in range(n)]
    if type(colors)==int:
        solid(coords,[(j*n+i,j*n+(i+1)%n,((j+1)%len(steps))*n+(i+1)%n,((j+1)%len(steps))*n+i)
             for j in range(len(steps)) for i in range(n)],colors)
    else:
        for j,col in enumerate(colors):
            pts=coords[j*n:(j+1)*n]+coords[((j+1)%len(steps))*n:((j+1)%len(steps)+1)*n]
            solid(pts,[(i,(i+1)%n,n+(i+1)%n,n+i) for i in range(n)],col)

def band(p,d,r,w,t,col,n=24):
    profile(p,d,[(-w/2,r-t),(-w/2,r),(w/2,r),(w/2,r-t)],col,n)

def diamond(x,y,z,w,h,col,side=0):
    a=[V((0,0,h)),V((w,0,0)),V((0,0,-h)),V((-w,0,0))]
    rot=Matrix.Rotation(side,3,'Z')
    loft([V((x,y,z))+rot@v for v in a],[V((x,y,z))+rot@(v+V((0,1.6,0))) for v in a],col)

def bellbody(x,y,z,k,fallen=False):
    n=(48,28,16)[level] if fallen else (30,18,12)[level]
    f=lambda off:(x,y,z+off*k)
    tilt=[(0,34),(1.8,35),(5,35),(7,32),(12,28),(18,25),(29,22),(43,20),(49,19),(52,16),(54,10),(55,1),(50,1),(49,13),(46,15),(30,17),(18,20),(8,25),(0,29)]
    if level==2: tilt=[(0,34),(6,34),(18,24),(48,19),(54,7),(54,1),(47,1),(46,14),(15,20),(0,28)]
    profile(f(0),(0,0,1),[(h*k,r*k) for h,r in tilt],0x966538 if fallen else bell,n)
    if level<2:
        for i,(h,r,t) in enumerate([(3,35.8,2),(9,31.5,1.3),(20,25.2,1.2),(24,24.3,.9),(44,20.9,1.4),(48,20.5,1)]):
            band(f(h),(0,0,1),r*k,t*k,2*k,green if fallen and i in (1,4) else rim,n)
        for i in range(12):
            angle=i*pi/6
            diamond(x-21*k*sin(angle),y+21*k*cos(angle),z+33*k,3.6*k,6*k,green if i%2==0 or fallen else rim,angle)
            if not level:
                rod((x-22*k*sin(angle),y+22*k*cos(angle),z+27*k),(x-18.8*k*sin(angle),y+18.8*k*cos(angle),z+44*k),.7*k,rim,6)
    rod(f(46),f(-2),3*k,black,9)
    lathe(x,y,z-9*k,5*k,8*k,6*k,9,bronze)
    lathe(x,y,z-3*k,8*k,5*k,6*k,9,rim)
    for s in (-1,1):
        band((x+s*6*k,y,z+57*k),(1,0,0),10*k,4*k,3.5*k,bronze,16)
    group('Lost wax casting • open skirt, raised ribs, clapper',METAL,.26)

def barrel(x,y,z,k=1):
    count=(16,12,9)[level]
    for i in range(count):
        a,b=(i+.024)*2*pi/count,(i+.976)*2*pi/count
        def st(t):return [(x+k*r*cos(t),y+k*r*sin(t),z+k*h) for h,r in [(0,25),(21,30),(43,31),(66,29),(82,25),(82,22),(0,22)]]
        loft(st(a),st(b),inner if i%3 else wood)
    lathe(x,y,z+76*k,24*k,24*k,4*k,count,wood)
    group('Cooper • tapered staves',OAK,.32)
    for h,r in ((7,28),(24,31.8),(61,31),(77,28)):
        band((x,y,z+h*k),(0,0,1),r*k,5*k,2.2*k,iron,count)
    group('Cooper • hammered hoops',METAL,.28)

def crate(x,y,z):
    box(x,y,z+29,72,58,56,wood)
    if level<2:
        for s in (-1,1):
            for k in range(5):box(x+14*k-28,y+s*30,z+29,13,3,54,inner)
            for h in (4,54):
                box(x,y+s*32,z+h,78,6,8,end)
                box(x+36*s,y,z+h,7,60,8,inner)
            timber((x-32,y+s*33,z+8),(x+32,y+s*33,z+51),3,8,cream)
        for i in range(5):box(x-28+i*14,y,z+58,13.5,60,4,inner)
    group('Pegged apple box',OAK,.35)

def shelter():
    for x in (-270,270):
        for y in (-216,216):
            box(x,y,5,63,61,40,basalt)
            box(x,y,34,51,49,20,rock)
            box(x,y,46,56,54,9,chalk)
    group('Mortared padstones and stepped plinths',STONE,2.3)
    for x in (-270,270):
        for y in (-216,216):
            box(x,y,179,29,30,271,wood)
            box(x,y,286,38,40,29,beam)
            for s in (-1,1):
                box(x+s*13.5,y,162,4,19,211,inner)
                box(x,y+s*14,169,17,4,201,inner)
            if level<2:
                for h in (57,77,273,299):
                    box(x,y,h,35,36,7,jade)
                    box(x,y,h+4.1,36,37,2,end)
                for s in (-1,1):diamond(x,y+s*16.6,228,8,15,jade2)
            timber((x,y,200),(x*.62,y,306),18,20,wood)
            timber((x,y,201),(x,y*.60,306),18,20,beam)
    group('Drawbored posts and opposing knee braces',OAK,1.4)
    for s in (-1,1):
        box(0,s*216,311,708,30,28,beam)
        box(0,s*216,300,704,33,5,inner)
        box(s*270,0,324,31,562,22,wood)
        box(s*270,0,409,27,27,159,beam)
        box(s*270,0,362,44,44,12,jade)
        for side in (-1,1):
            timber((s*270,side*125,331),(s*270,side*16,418),16,16,inner)
        if level<2:
            for y in (-216,216):
                for dx in (0,80):
                    rod((s*(270-dx),y-21,303),(s*(270-dx),y+21,303),3.4,end,8)
    box(0,0,478,748,26,30,wood)
    for x in range(-330,331,55 if level<2 else 110):
        for s in (-1,1):
            timber((x,0,490),(x,305*s,298),13,19,inner)
    group('Tie beams, king posts, pegged trusses and outriggers',OAK,1.05)
    for s in (-1,1):
        # The underside is its own lined soffit. Each tile course sheds over the one below.
        for k in range(10):
            y=(k+.5)*30
            timber((-348,y*s,502-.63*y),(348,y*s,502-.63*y),34.9,6,dark if k%4 else beam,(0,.63,s))
        for x in (-350,350):
            timber((x,0,488),(x,313*s,291),18,29,jade)
            timber((x*1.018,0,481),(x*1.018,309*s,286),10,5,end)
        box(0,s*302,293,730,16,18,jade)
        box(0,s*311,289,716,5,4,end)
    group('Pitch pine lining and jade verge boards',OAK,.74)
    colors=[0x983725,0x963522,0xb24426,0xb54c33,0xc95b39,0xaa432a]
    for s in (-1,1):
        # A deep shadow course under each lifted tail.
        rows=(11,9,6)[level]
        for j in range(rows):
            step=313/rows; y=j*step
            count=(26+j%2,9,1)[level]
            for i in range(count):
                width=730/count
                x=(i-(count-1)*.5)*width
                z=514-.63*y
                a=[(x-width*.492,s*y,z),(x+width*.492,s*y,z),
                   (x+width*.486,s*(y+step+3),z-.63*(step+3)+4),
                   (x+width*.37,s*(y+step+6),z-.63*(step+6)+4),
                   (x-width*.37,s*(y+step+6),z-.63*(step+6)+4),
                   (x-width*.486,s*(y+step+3),z-.63*(step+3)+4)]
                loft([(u,v,w-8) for u,v,w in a],a,R.choice(colors) if level==0 else red)
            if not level:
                for i in range(count):
                    x=(i-(count-1)*.5)*width
                    timber((x-width*.47,y*s,z+2),(x-width*.47,(y+step+1)*s,z-.63*step+5),3.1,4.3,0xd06341)
    for i in range(-10,11):
        rod((i*35-18,0,517),(i*35+18,0,517),16.5,0xae4024,10)
    group('Scalloped clay tiles and round ridge courses',SHINGLE,.62)
    for s in (-1,1):
        x=s*354
        lathe(x,0,507,22,13,34,8,jade)
        lathe(x,0,541,16,9,11,8,rim)
        lathe(x,0,552,9,1,18,8,jade)
        # Small sunburst in each open gable.
        band((s*329,0,393),(1,0,0),43,12,7,jade2,24)
        band((s*332,0,393),(1,0,0),47,6,4,bell)
        for i in range(8):
            t=i*pi/4
            rod((s*329,0,393),(s*329,40*cos(t),393+40*sin(t)),3.4,rim)
        rod((s*319,0,393),(s*341,0,393),12,rim,10)
        timber((s*329,0,435),(s*329,0,486),11,11,bronze)
    group('Copper suns and ridge buttons',METAL,.6)
    # Bench on the back sill with chamfered feet and apron.
    for x in (-80,88):
        box(x,182,20,18,37,49,beam)
    for y in (170,190):box(0,y,46,222,19,8,inner)
    box(0,176,34,195,9,18,wood)
    group('Waiting bench',OAK,1.2)
    barrel(-166,92,0,1.12);crate(168,106,0)
    if level<2:crate(174,43,0)

def post():
    for h,w,c in [(-8,74,basalt),(12,62,rock),(32,67,chalk)]:
        box(0,0,h,w,w,21,c)
    group('Survey stone',STONE,2)
    box(0,0,165,30,31,262,wood)
    box(34,0,269,154,22,18,beam)
    timber((6,0,192),(69,0,264),15,17,inner)
    box(0,0,248,37,40,12,jade)
    for z in (48,60,242,275):
        box(0,0,z,36,36,6,iron if z<80 else end)
    for s in (-1,1):
        diamond(0,16*s,169,11,22,jade2)
        diamond(0,17*s,169,5,13,cream)
    group('Bell gallows • stopped chamfer and scarf',OAK,.8)
    for z,r,t,h,c in [(276,48,49,9,jade),(285,53,13,36,jade2),(321,16,16,6,bell),(327,11,1,20,rim)]:
        lathe(0,0,z,r,t,h,4 if z<320 else 8,c,pi/4)
    box(77,0,254,29,24,8,iron)
    for x in (66,88):box(x,0,259,5,28,41,bronze)
    rod((59,0,241),(95,0,241),4,iron)
    for h in (215,267):rod((0,-20,h),(0,20,h),3,rim)
    group('Cap, keeper and pivot',METAL,.56)
    bellbody(77,0,183,1.)

def cart():
    for s in (-1,1):
        timber((-83,50*s,57),(257,50*s,18),12,12,wood)
        for x in (-92,12,92):box(x,66*s,96,13,13,88,beam)
        for i in range(3):
            box(0,71*s,79+i*19,212,6,17,inner if i!=1 else wood)
            box(104*s,0,79+i*19,7,136,17,inner)
        box(0,71*s,131,219,10,7,jade)
        if level<2:
            for x in (-92,12,92):
                for z in (78,114,131):rod((x,73*s,z),(x,78*s,z),2.55,iron,7)
    for i in range(7):box(0,20*i-60,62,214,19.6,9,wood)
    rod((-16,-105,55),(-16,105,55),9,beam)
    group('Ash shafts • drop tail • pinned side boards',OAK,.8)
    for s in (-1,1):
        c=V((-16,86*s,55))
        band(c,(0,1,0),53,12,9,wood,(32,20,12)[level])
        band(c,(0,1,0),55,13,3,iron,(32,20,12)[level])
        rod(c-V((0,16,0)),c+V((0,16,0)),14,beam,10)
        rod(c,c+V((0,20*s,0)),8,bell,10)
        for j in range(12):
            angle=j*pi/6
            rod(c,c+V((46*sin(angle),0,46*cos(angle))),3.4,inner,6)
            if level==0:
                v=c+V((49*sin(angle),0,49*cos(angle)))
                rod(v,v+V((0,s*8,0)),2,rim)
    group('Riveted iron tyres and twelve-spoke wheels',OAK,.46)
    crate(37,9,67); barrel(-57,-22,67,1.03)
    if level<2:
        for i in range(3):
            rod((-68,32,135+13*i),(58,32,135+13*i),12,[jade,cream,jade2][i],12)
            for x in (-53,43):band((x,32,135+13*i),(1,0,0),13,4,2,bronze)
        group('Bundled wool blankets',OAK,.32)


def crossing(which):
    # Bank faces are 12 m apart. The 14.4 m deck overlaps them on both sides.
    main=which==0; north=which==1
    w=348 if main else 240
    stain=[jade,0x476848,0x854030][which]
    for side in (-1,1):
        x=side*579
        for j in range(3):
            count=[7,5,6][which]+(j%2)
            step=(2*w+120)/count
            for i in range(count):
                y=(i-(count-1)*.5)*step
                box(x,y,-117+39*j,111+R.random()*8,step-1,38,R.choice([basalt,rock,0x897b6b]) if j<2 else rock)
        box(x,0,-12,115,2*w+107,15,chalk)
        for s in (-1,1):
            for i in range(3):
                box(x+side*i*47,s*(w+38),-33,47,50,132-i*21,rock)
    group('Staggered stone abutments, coping and returns',STONE,2.6)
    for i in range(-2,3):
        box(0,i*(w-15)/2,-26,1274,29,43,beam)
    for i in (-2,-1,0,1,2):
        x=i*229
        box(x,0,-53,42,2*w+78,22,wood)
        for side in (-1,1):
            if i in (-1,1):
                box(x,side*(w-20),-107,27,33,109,dark)
                timber((x,side*(w-20),-81),(x-148,side*(w-20),-36),20,19,wood)
                timber((x,side*(w-20),-81),(x+148,side*(w-20),-36),20,19,wood)
    group('Trestles, bed beams, overhanging joists',OAK,1.1)
    count=[45,39,43][which]
    step=1440/count
    for i in range(count):
        x=i*step-720+step*.5
        box(x,0,.74+R.random()*.35,step-.82,w*2+31+R.random()*14,15,
            R.choice([wood,0xa86643,0xb97746,0xa76941,0xb97949,0x995538]))
        if not level:
            for t in (-1,1):
                if main:
                    # Pale scuffing on the two wheel lines.
                    box(x,t*(102+6*sin(x/80)),8.67,step*.91,R.uniform(16,31),.63,0xc18853)
                for j in range(2):
                    lathe(x,t*(w-33-13*j),8,2.1,1.9,1.6,7,iron)
            if i%6==0:
                timber((x+5,-w,8.7),(x+7,-w+54,8.7),1,1,dark)
    group('Worn deck with trenails and split checks',OAK,.54)
    for s in (-1,1):
        y=s*w
        box(0,y,17,1436,24,17,beam)
        for i in range(-3,4):
            x=i*230
            high=126+(17 if abs(i)==3 else 0)
            box(x,y,(high-73)*.5,26,26,high+73,wood)
            box(x,y,high-15,31,31,29,beam)
            box(x,y,high-3,36,36,7,stain)
            lathe(x,y,high,27,7,14,4,stain,pi/4)
            if abs(i)==3:
                lathe(x,y,high+14,8,3,12,8,rim)
                for k in (-1,1):diamond(x,y+k*14,70,11,21,stain if main else end)
            if level<2:
                for h in (-11,29,95,high-11):
                    box(x,y,h,28,28,5,iron)
                    rod((x,y-17,h),(x,y+17,h),3.6,rim,8)
        for z in [41,102] if not north else [30,97]:
            box(0,y,z,1410,16,14,wood)
        box(0,y,110 if not north else 105,1418,22,6,stain)
        box(0,y,105 if not north else 100,1418,19,2,end)
        for i in range(6):
            x=(i-3)*230
            if main:
                for k in (0,1):
                    timber((x+11,y+5*k,41+56*k),(x+219,y+5*k,97-56*k),9,9,inner)
                if level!=2:
                    band((x+115,y,69),(0,1,0),22,17,5,bronze,16)
                    rod((x+115,y-11,69),(x+115,y+11,69),6,rim)
            elif north:
                timber((x+14,y,93),(x+115,y,32),11,11,inner)
                timber((x+115,y,32),(x+216,y,93),11,11,inner)
            else:
                for j in (-1,1):
                    timber((x+115+53*j,y,41),(x+115,y,95),10,10,beam)
                    timber((x+115+53*j,y,95),(x+115,y,41),10,10,inner)
    group('Capped parapet, pegged braces, rubbed rails',OAK,.86)

def marker():
    for i in range(4):
        lathe(0,0,-10+27*i,74-7*i,67-7*i,27,8,[basalt,rock,chalk,rock][i])
    group('The limestone foot',STONE,1.5)
    lathe(0,0,92,38,27,324,9,chalk)
    for i in (-1,1):
        a,b,c=(0,0,359),(86*i,47*i,553),(111*i,65*i,688)
        timber(a,b,43,43,cream)
        timber(b,c,41,40,chalk)
        lathe(*c,36,7,47,6,jade)
        lathe(c[0],c[1],719,12,2,38,7,rim)
        for j in (.16,.24,.79,.92):
            p=V(b).lerp(V(c),j)
            band(p,V(c)-V(b),30,9,4,jade if j<.25 else bell,8)
        diamond(0,36*i,304,20,63,jade)
    group('Twin pale waymarks',STONE,.76)
    for z,r in ((105,43),(131,41),(328,34),(370,39)):
        band((0,0,z),(0,0,1),r,13,9,bronze,9)
    # An open sun cradled between the prongs.
    axis=V((-.5,.86,0)); p=V((0,0,551))
    band(p,axis,90,14,11,bell,32)
    band(p,axis,76,17,7,green,32)
    rod(p-axis*13,p+axis*13,23,rim,16)
    for i in range(12):
        t=i*pi/6
        rod(p,p+V((.86*cos(t),.5*cos(t),sin(t)))*79,4,rim)
    group('The last sun on Bell Road',METAL,.52)

def relic():
    k=6.58
    bellbody(0,0,0,k,True)
    for i in range(12):
        t=i*pi/6; q=V((-sin(t),cos(t),0)); u=V((cos(t),sin(t),0)); z=V((0,0,1))
        for side in (-1,1):
            a=q*147+z*208
            b=q*138+u*side*27+z*232
            c=q*132+z*276
            rod(a,b,4.5,bronze,7); rod(b,c,4,bronze,7)
            if not level:
                rod(q*189+z*77+u*side*19,q*190+z*77+u*side*19,6,green)
        if level<2:
            for j in (-1,0,1):
                p=q*166+u*j*19+z*115
                rod(p,p+q*8,4.5,rim)
    band((0,0,19),(0,0,1),197,21,11,green,40)
    band((0,0,374),(0,1,0),64,23,14,bronze,28)
    band((0,0,410),(1,0,0),44,24,14,green,24)
    group('Relief • wreath of twelve winds, split crown and patinated inner lip',METAL,.69)
    # An old repair on the shoulder. Buckled skirt and weathering in the buried edge.
    for i in range(3):
        z=176+i*34; y=-148+i*4
        box(0,y,z,73,8,14,green)
        for s in (-1,1): rod((s*27,y,z),(s*27,y-10,z),5,rim)
    group('Three riveted repair straps',METAL,.85)
    rot=V((.84,.41,.36)).normalized().to_track_quat('Z','Y')
    for ob in parts:
        m=ob.data
        for v in m.vertices:
            p=v.co
            d=max(0,1-(p-V((0,-2.25,.12))).length/.79)
            p.y+=.26*d; p.z+=.13*d
            v.co=rot@p+V((-1.42,-.57,1.84))
            if v.co.z<.42:
                col=m.color_attributes["Pigment"].data[v.index].color
                col[0]*=.34; col[1]*=.65; col[2]*=.82
        m.update()

def unwrap(ob):
    m=ob.data
    tex=m.uv_layers.active or m.uv_layers.new(name="Fibre")
    for f in m.polygons:
        points=[m.vertices[k].co for k in f.vertices]
        u=max((p-points[i-1] for i,p in enumerate(points)), key=lambda v:v.length).normalized()
        v=f.normal.cross(u).normalized()
        # The integer U tile identifies the surface. Keep grain parallel to the plank.
        origin=f.center
        scale=min(.24,.43/max(.001,max(abs((p-origin).dot(u)) for p in points)))
        for i,p in zip(f.loop_indices,points):
            tex.data[i].uv=(ob['surface']+.5+(p-origin).dot(u)*scale,.5+(p-origin).dot(v)*scale)

def finish_surface():
    points=[]; faces=[]
    for ob in parts:
        mesh=ob.data; start=len(points)
        points.extend(p.co[:] for p in mesh.vertices)
        faces.extend(tuple(start+k for k in f.vertices) for f in mesh.polygons)
    tree=BVHTree.FromPolygons(points,faces)
    for ob in parts:
        m=ob.data; cols=m.color_attributes["Pigment"]
        contact=m.attributes.new('Contact bake','FLOAT','POINT')
        weather=m.attributes.new('Rising damp','FLOAT','POINT')
        for i,p in enumerate(m.vertices):
            n=p.normal; start=p.co+n*.002
            if n.length_squared<.5:continue
            tangent=n.orthogonal().normalized(); other=n.cross(tangent)
            hits=[tree.ray_cast(start,q,.24)[3] for q in (n,n+tangent,n-tangent,n+other,n-other)]
            ao=1-.092*sum(1-t/.24 for t in hits if t!=None)
            stain=max(0,min(1,1-p.co.z*3.1)) if ob["surface"] in (0,3) else 0
            contact.data[i].value=ao; weather.data[i].value=stain
            color=cols.data[i].color
            for j,k in enumerate((.38,.27,.31)):color[j]*=ao*(1-k*stain)
        unwrap(ob)

def preview(name):
    scene=bpy.context.scene; scene.render.engine='BLENDER_WORKBENCH'
    scene.render.resolution_percentage=100
    scene.render.resolution_x=720; scene.render.resolution_y=600
    shade=scene.display.shading
    shade.color_type='VERTEX'; shade.light='STUDIO'; shade.show_cavity=True
    shade.cavity_type='BOTH'; shade.show_specular_highlight=False
    scene.world=bpy.data.worlds.new('Mist'); scene.world.color=(.18,.23,.26)
    scene.view_settings.view_transform='Standard'
    pts=[V(p) for ob in parts for p in ob.bound_box]
    cen=sum((V(tuple(fn(p[i] for p in pts) for i in range(3))) for fn in [min,max]),V())*.5
    lens=bpy.data.cameras.new('Joinery study'); lens.type='ORTHO'
    c=bpy.data.objects.new('Joinery study',lens); scene.collection.objects.link(c); scene.camera=c
    for k,d in enumerate((V((.64,-.93,.52)),V((-.92,.66,.055)))):
        c.location=cen+18*d; rotation=(-d).to_track_quat('-Z','Y')
        c.rotation_euler=rotation.to_euler()
        local=[rotation.inverted()@(p-cen) for p in pts]
        lens.ortho_scale=2.18*max(max(abs(p.x),abs(p.y)*1.2) for p in local)
        scene.render.filepath=str(out/(name+str(k)+'.png'))
        bpy.ops.render.render(write_still=True)
    bpy.data.objects.remove(c,do_unlink=True)

MODELS={'Refuge':shelter,'Waybell':post,'Haycart':cart,
        'Cartspan':lambda:crossing(0),'Hazelspan':lambda:crossing(1),
        'Rushspan':lambda:crossing(2),'PaleFork':marker,'GreatBell':relic}
args=sys.argv[sys.argv.index('--')+2:]
if not args or args[0] not in ('model','export') or len(args)<2:
    raise SystemExit('Use an output directory, model or export, then one or more model names.')
for key in args[1:]:
    if key not in MODELS:raise ValueError(key)
    if args[0]=='model' and any((out/(key+s+'.blend')).exists() for s in ('','_LOD1','_LOD2')):
        raise FileExistsError('Use a new version folder. Preserved '+key)
for target in args[1:]:
    for level in range(3):
        name=target+('' if level==0 else '_LOD'+str(level))
        parts.clear(); bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete(use_global=False)
        if args[0]=='model':
            R=random.Random(64021); bp.rng.seed(467)
            MODELS[target]()
            finish_surface()
            bpy.context.view_layer.update()
            bpy.ops.wm.save_as_mainfile(filepath=str(out/(name+'.blend')))
            if level==0:preview(name)
        else:
            bpy.ops.wm.open_mainfile(filepath=str(out/(name+'.blend')))
            parts.extend(o for o in bpy.context.scene.objects if o.type=='MESH')
            assert parts and all('surface' in p and p.data.uv_layers.active and p.data.attributes.get("Contact bake") for p in parts)
            assert not bpy.utils.blend_paths(absolute=True)
            bp.export_model(name,unwrap,editable=False)
