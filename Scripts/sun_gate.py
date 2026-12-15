"""Sun Gate. Run through Scripts/mac.sh model."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from blender_parts import *

# The oak leaves are hinged in Unreal. Keep the passage below the grille clear.
box(0,0,568,740,249,98,stone)
for i in range(16):
    a,b=pi*i/16,pi*(i+1)/16
    pa,pb=(168*cos(a),287+168*sin(a)),(168*cos(b),287+168*sin(b))
    slab([pa,pb,(pb[0],519),(pa[0],519)],-123,247,stone)
for side in [-1,1]:
    box(side*259,0,259,182,252,518,stone)
    for j in range(9):
        box(side*197,-128,21+42*j,57,68,40,stone)
    for i in range(6):
        lathe(side*175,-164,49*i,13,13,48,10,chalk)
    for z,r,h in [(0,27,24),(24,21,14),(267,21,14),(281,28,12)]:
        lathe(side*175,-164,z,r,r,h,10,chalk)
# Stone voussoirs on the orchard side and a bronze transom above the leaves.
arch(0,178,287,168,46,19,stone)
arch(0,192,287,167,15,27,chalk)
box(0,-99,276,339,29,19,oak)
box(0,-116,279,340,8,9,gold)
for side in [-1,1]:
    for j in range(8):
        box(side*197,128,21+42*j,57,64,40,stone)
arch(0,-148,287,168,51,19,stone)
arch(0,-170,287,167,16,27,chalk)
arch(0,-159,287,220,12,29,chalk)
for i in range(-7,8):
    rise=math.sqrt(162**2-(21*i)**2)
    box(i*21,-106,292+rise*.5,8,11,rise,iron)
    lathe(i*21,-106,263,1,8,30,5,iron)
for z in (302,356,413):
    box(0,-112,z,2*math.sqrt(160**2-(z-287)**2),13,11,iron)
for h in [540,607]:
    box(0,0,h,700,297,19,chalk)
for x in range(-252,253,63):
    box(x,0,642,39,287,63,stone)
    box(x,0,675,46,298,11,chalk)
    box(x,-141,566,27,37,55,shadow)
finish("Barbican • through arch",1.05)

# A gold sunburst in a fluted stone roundel, the town's emblem.
for r,y,c in [(75,-174,chalk),(65,-183,oak),(60,-189,gold),(54,-193,green)]:
    rod((0,y,556),(0,y+30,556),r,c,32)
for i in range(16):
    a=pi*i/8
    def polar(r,theta):
        return (r*cos(theta),556+r*sin(theta))
    slab([polar(13,a-.18),polar(51 if i%2==0 else 38,a),polar(13,a+.18)],-198,8,gold)
rod((0,-202,556),(0,-191,556),19,gold,16)
finish("Sunburst cartouche",.45)

for s in [-1,1]:
    x=s*405
    # Staggered ashlar wraps all the way around each drum.
    lathe(x,0,0,184,171,645,24,shadow)
    for row in range(19):
        z=row*34
        r=188-row*.63
        for i in range(20):
            a=(i+(row%2)*.5)*pi/10
            plan=[(x+q*cos(t),q*sin(t)) for q,t in [(r-17,a),(r,a),(r,a+.308),(r-17,a+.308)]]
            loft([(u,v,z) for u,v in plan],[(u,v,z+33) for u,v in plan],stone,.22)
    for z,r,t,h,c in [(0,212,207,23,shadow),(23,206,191,49,stone),(77,195,190,13,chalk),
                      (296,190,187,12,chalk),(310,187,182,9,shadow),(601,184,182,15,chalk),
                      (640,183,212,37,shadow),(673,217,217,15,chalk),(687,205,202,111,stone),
                      (795,218,219,20,oak)]:
        lathe(x,0,z,r,t,h,20,c)
    for j in range(16):
        t=j*pi/8
        dx,dy=cos(t),sin(t)
        rod((x+dx*171,dy*171,593),(x+dx*207,dy*207,668),14,stone,5)
        rod((x+dx*203,dy*203,692),(x+dx*201,dy*201,791),13,oak,5)
        rod((x+dx*200,dy*200,713),(x+dx*200,dy*200,771),10,iron,6)
    finish(("West" if s<0 else "East")+" • ashlar watchtower",.85)

    # Flared slate shingle courses with a short gilded finial.
    for j in range(16):
        z=809+j*23
        r=14+224*(1-j/16)**1.42
        radius=14+224*(1-(j+1)/16)**1.42
        lathe(x,0,z,r+8,radius,25,16,slate)
    for j in range(8):
        a=j*pi/4
        for k in range(4):
            def rib(f):
                r=24+224*(1-f)**1.42
                return x+r*cos(a),r*sin(a),809+f*368
            rod(rib(k/4),rib((k+1)/4),4,0x7b745b)
    lathe(x,0,1176,25,12,19,10,gold)
    lathe(x,0,1195,12,16,9,10,gold)
    lathe(x,0,1204,16,1,31,10,gold)
    finish(("West" if s<0 else "East")+" • copper and slate",.35)

export_model("SunGate")
