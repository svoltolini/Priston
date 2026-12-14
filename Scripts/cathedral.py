"""The Cathedral of the Tides. Editable limestone, stained glass and copper in cm."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from blender_parts import *

copper, ink, wall, honey = 0x29555c, 0x192634, 0xbfae95, 0xe1b873
glass = (0x297686, 0x17516e, 0xb75642, 0x467c90)


def lancet(x,y,z,r,h,paint):
    # Two intersecting arcs, with their compass points on the spring line.
    rim = [(x-r,z),(x+r,z)]
    for s in (1,-1):
        pts = [(x+s*r*(2*cos(i*pi/30)-1),z+h+r*2*sin(i*pi/30)) for i in range(11)]
        rim += pts if s==1 else list(reversed(pts[:-1]))
        for i, (a,b) in enumerate(zip(pts,pts[1:])):
            rod((a[0],y-9,a[1]), (b[0],y-9,b[1]), r*.14, chalk, 6)
        box(x+s*r,y-6,z+h*.5,r*.25,24,h+6,chalk)
    slab(rim,y,21,paint)
    box(x,y-9,z+h*.5,r*.11,12,h,ink)
    for k in [1,2,3,4]:
        box(x,y-7,z+h*.25*k,r*1.9,9,6,ink)
    box(x,y-5,z,2.6*r,38,15,stone)


def pinnacle(x,y,z,r):
    box(x,y,z+r,r*1.56,r*1.56,r*2,chalk)
    lathe(x,y,z+r*1.85,r*1.38,2,r*4,4,copper,pi/4)
    lathe(x,y,z+r*5.65,6,1,r,8,gold)


# Steep ridge, stepped eaves and a sequence of lower aisle roofs.
box(0,830,479,826,1620,958,wall)
slab([(-415,957),(415,957),(0,1410)],15,1625,wall)
for s in (-1,1):
    box(s*640,863,288,476,1540,576,stone)
    slab([(s*401,544),(s*914,544),(s*401,828)],90,1550,copper)
    for j in range(7):
        y=120+j*248
        box(s*885,y,316,114,89,632,wall)
        for z in [45,390,594]:
            box(s*885,y,z,146,116,29,chalk)
        rod((s*892,y,552),(s*383,y,918),38,chalk)
        pinnacle(s*885,y,611,27)
        box(s*878,y+123,346,22,86,295,ink)
        for dz in [202,332,490]:
            box(s*878,y+123,dz,27,91,9,honey)
    for i in range(19):
        x=i*24
        slab([(s*x,1426-x*1.08),(s*(x+26),1398-x*1.08),
              (s*(x+26),1413-x*1.08),(s*x,1448-x*1.08)],-28,1710,copper)
    for j in range(10):
        rod((0,j*187-33,1449),(s*463,j*187-33,945),11,stone if j==0 else slate)
    box(s*442,810,952,58,1718,36,honey)
box(0,811,1452,27,1717,28,gold)
finish('Nave and flying buttresses',0)

# Two tapering campaniles, four satellite spires each.
for s in (-1,1):
    x=s*658
    box(x,128,642,437,447,1284,wall)
    for z,w,h in [(38,502,77),(110,475,44),(491,473,31),(910,492,41),
                  (959,459,18),(1250,479,24),(1286,516,48)]:
        box(x,128,z,w,w,h,chalk if z!=1286 else stone)
    for t in (-1,1):
        for u in (-1,1):
            a,b=x+t*192,128+u*203
            for z,w,h in [(215,113,430),(658,95,456),(1115,72,277)]:
                box(a,b,z,w,w,h,stone)
                box(a,b,z+h/2,w+17,w+17,31,chalk)
            pinnacle(a,b,1311,37)
        lancet(x+60*t,-108,986,45,146,ink)
        lancet(x+59*t,-108,555,46,192,glass[2+t])
        for y in (61,195):
            box(x+t*223,y,1114,16,72,203,ink)
            for k in range(5):
                box(x+t*231,y,1040+32*k,17,74,10,stone)
    lancet(x,-110,179,89,108,green)
    for i in range(5):
        for j in range(4):
            box(x+53*j-80+(i%2)*12,-103,24+31*i,51,16,29,stone)
    lathe(x,128,1300,212,192,89,8,stone,pi/8)
    lathe(x,128,1389,228,161,132,8,copper,pi/8)
    lathe(x,128,1521,162,7,548,8,copper,pi/8)
    for k in range(8):
        angle=pi/8+k*pi/4
        pts=[(x+r*cos(angle),128+r*sin(angle),z) for z,r in [(1390,226),(1521,163),(2069,7)]]
        for a,b in zip(pts,pts[1:]):
            rod(a,b,5,honey,5)
    for z,r in [(1384,233),(1518,168),(2009,33),(2067,21)]:
        lathe(x,128,z,r,r*.95,14,8,gold,pi/8)
    lathe(x,128,2078,9,2,103,8,gold)
    # The pennant is sewn to this pole by AMarketSquare::UpdateBunting.
    finish('Tide tower '+str(s),1.8)

# Recessed double door and archivolts, framed by smaller lancets.
for i in range(17):
    x=(i-8)*17
    h=257+math.sqrt(151**2-x**2)
    box(x,-1,h/2,16,40,h,door if i%2 else oak)
for i in range(3):
    rad=153+29*i
    arch(0,-54-i*14,257,rad,29,19,wall if i==1 else chalk)
    for s in (-1,1):
        lathe(s*(rad+14),-33-i*14,0,16,16,256,10,wall)
        box(s*(rad+14),-34-i*14,251,36,51,17,honey)
for s in (-1,1):
    for i in range(3):
        box(s*76,-25,49+78*i,130,9,13,iron)
    box(s*25,-35,161,12,9,30,gold)
    lancet(s*329,-22,142,58,178,glass[0])
    for j in range(3):
        box(s*335,-2,27+48*j,161,30,39,wall)
for j in range(11):
    x=69*(j-5)
    lancet(x,-14,518,24,69,glass[(j+1)%4])
for z in (492,665,1137):
    w=846 if z!=1137 else 552
    box(0,-14,z,w,82,22,chalk)
finish('Portal and gallery',1.15)

# Twelve petals in a radial leaded window.
def dial(r,theta,y):
    return (r*cos(theta),y,900+r*sin(theta))


for i in range(48):
    a,b=i*pi/24,(i+1)*pi/24
    for r,R,y,tint in [(0,186,-10,glass[(i//2)%4]),(186,197,-29,gold),(197,222,-34,stone)]:
        arc=[(q*cos(t),900+q*sin(t)) for q,t in [(R,a),(R,b),(r,b),(r,a)]]
        slab(arc if r else arc[:3],y,64,tint)
    rod(dial(54,a,-45),dial(54,b,-45),8,gold)
    if i%4==0:
        rod(dial(44,a,-37),dial(189,a,-37),8,chalk)
        for s in (-1,1):
            chain=[dial(r,a+s*t,-36) for r,t in [(55,0),(132,.194),(158,.161),(184,0)]]
            for u,v in zip(chain,chain[1:]):
                rod(u,v,5,honey,6)
for k in range(8):
    a=k*pi/4
    rod(dial(0,a,-47),dial(50,a,-47),5,gold)
for s in (-1,1):
    rod((0,-43,1456),(s*466,-43,944),21,chalk)
for i in range(-2,3):
    lancet(i*69,-6,1164,21,109-36*abs(i),green)
pinnacle(0,0,1436,22)
finish('Mariners rose',0)
export_model("Cathedral")
