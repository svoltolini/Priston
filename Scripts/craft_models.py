"""Sunwell's half-timbered houses. All parts are original, in centimetres.
Blender X runs across the shop, the street is at negative Y. Keep the pane
recesses aligned with House() in MarketArchitecture.cpp for the evening lights.
"""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from blender_parts import *

WOOD, STONE, PLASTER, CLAY = range(4)
walnut, endgrain, trim = 0x573728, 0x77513a, 0x926843
mortar, sandstone, soot = 0x695e51, 0xb5a284, 0x292523
lime, oxblood, indigo = 0xd9c8a5, 0x8c4333, 0x394a56


def group(label, surface, bevel=0):
    # Keep the rounded reveal on the portal from normal camera distance.
    # Distant houses retain the inexpensive silhouettes.
    close = level == 0
    radius = bevel if close or (level == 1 and label == "Portal and threshold") else 0
    finish(label, radius)
    if radius and close and label not in ("Dressed limestone and corner quoins", "Capped chimney pots"):
        parts[-1].modifiers[0].segments = 2
    parts[-1]["surface"] = surface


def unwrap(obj):
    # Each material has a padded quadrant of the packed relief atlas. Project
    # along the longest edge of the solid so grain follows diagonal timbers.
    mesh = obj.data
    if level < 2:
        # Shade only across the fillets and turned pieces. Area weighting
        # keeps broad faces flat all the way to the tangent of a moulding.
        mesh.shade_smooth()
        mesh.set_sharp_from_angle(angle=math.radians(56))
        weight = obj.modifiers.new("Planar faces and soft shoulders", 'WEIGHTED_NORMAL')
        weight.keep_sharp = True
        weight.mode = 'FACE_AREA_WITH_ANGLE'
        bpy.ops.object.modifier_apply(modifier=weight.name)
        mesh = obj.data
    layer = mesh.uv_layers.new(name="Craft")
    kind = obj["surface"]
    offset = Vector((.25+.5*(kind % 2), .75-.5*(kind//2)))
    for poly in mesh.polygons:
        corners = [mesh.vertices[i].co for i in poly.vertices]
        edges = [p-corners[i-1] for i,p in enumerate(corners)]
        u = max(edges, key=lambda v:v.length_squared).normalized()
        v = poly.normal.cross(u).normalized()
        assert poly.area>1.e-10 and v.length > .99, obj.name
        def project(point):
            return Vector((u.dot(point),v.dot(point)))
        uv = [project(p-poly.center) for p in corners]
        extent = Vector(tuple(max(abs(p[i]) for p in uv) for i in range(2)))
        density = (.089,.20,.085,.25)[kind]
        scale = min(density, .237/max(extent))
        # Reserve at least two texels on narrow bevels in half-precision UVs.
        scale = Vector(tuple(max(scale,.001/max(e,1.e-7)) for e in extent))
        margin = Vector((.24,.24))-extent*scale
        seed = (poly.center*37)
        shift = Vector((sin(seed.x+seed.y),cos(seed.z+seed.y)))*margin
        for i,point in zip(poly.loop_indices,uv):
            layer.data[i].uv = offset+shift+point*scale


def brace(a,b,w,tint=walnut):
    a, b = Vector(a), Vector(b)
    normal = (b-a).normalized()
    depth = Vector((0,1,0)) if abs(normal.y)<.01 else Vector((1,0,0))
    right = depth.cross(normal).normalized()
    corners = [(depth*i+right*j)*w*.5 for i,j in ((1,1),(1,-1),(-1,-1),(-1,1))]
    loft([a+p for p in corners],[b+p for p in corners],tint,.16)


def tile_roof(x,y,z,span,depth,rise,tint,across=False):
    # Thick eaves, bowed pitches, staggered courses of individually lapped
    # clay/slate tiles. The exposed edges are geometry even at a low angle.
    def point(a,b,h):
        return (x+b,y+a,z+h) if across else (x+a,y+b,z+h)
    rows = round(math.hypot(span,rise)/29) if level<2 else 5
    cols = round(depth/17)
    def height(t):
        return rise*(1-t)-span*.027*sin(t*pi)
    for s in (-1,1):
        for i in range(rows):
            t=i/rows
            def row(v,extra=0):
                return [point(s*span*v,b*depth,height(v)+extra) for b in (-1,1)]
            # A continuous roof is essential, even at the farthest LOD.
            loft(row(t)+list(reversed(row(t,-15))),
                 row(t+1/rows)+list(reversed(row(t+1/rows,-15))),tint)
            if level==2:
                continue
            for j in range(-cols,cols+(i%2)):
                lo=max(-cols,j-.5*(i%2))*depth/cols+.44
                hi=min(cols,j+1-.5*(i%2))*depth/cols-.44
                lip=rng.uniform(3.6,6.5)
                toe=(i+rng.uniform(1.04,1.1))/rows
                # A cut corner and small height change keep each course irregular.
                def tile(d):
                    return [point(s*span*q,b,height(q)+h+d) for q,b,h in
                        [(t,lo,1),(t,hi,1),(toe-.006,hi,lip),(toe,hi-2,lip),
                         (toe,lo+2,lip),(toe-.006,lo,lip)]]
                if level==1:
                    # A single plane per tile still carries the fired colour.
                    surface=tile(0)
                    solid([surface[k] for k in (0,1,3,4)],
                          [(0,1,2,3) if (s<0) != across else (3,2,1,0)],tint,.32)
                else:
                    loft(tile(-3),tile(0),tint,.32)
        for end in (-1,1):
            brace(point(0,end*(depth+2),rise),point(s*span,end*(depth+2),-5),16,walnut)
        brace(point(s*span,-depth,-8),point(s*span,depth,-8),16,walnut)
    caps=round(depth/21) if level==0 else 1
    for i in range(caps):
        step=2*depth/caps
        a=-depth+i*step
        rod(point(0,a,rise+1),point(0,a+step+1,rise+1),15,tint,18 if not level else 10)
    group("Overlapping roof tiles",CLAY)


def masonry():
    box(0,0,138,647,534,276,mortar if level<2 else 0xa2907e)
    for row in range(0 if level==2 else 10):
        for side in (-1,1):
            for along,half in ((True,322),(False,264)):
                x=-half
                while x<half:
                    end=min(half,x+rng.uniform(41,84))
                    if half-end<22: end=half
                    n=(end-x)/2
                    p=(x+end)/2
                    d=rng.uniform(11,15)
                    color=rng.choice([0x9c8b79,0xb3a187,0xb6a791,0xac977e,0x948474])
                    block=(p,side*268,2*n-1.6,d) if along else (side*324,p,d,2*n-1.6)
                    a,b,w,l=block
                    box(a,b,14+27.6*row,w,l,26,color)
                    x=end
    for s in (-1,1):
        for j in (-1,1):
            for i in range(9):
                box(s*316,j*257,15+i*31,54 if i%2 else 39,39 if i%2 else 54,29,sandstone)
    group("Dressed limestone and corner quoins",STONE,1.75)


def doorcase():
    for side in (-1,1):
        for i in range(6):
            box(side*77,-288,13+26*i,24,32,25,sandstone)
    # Keep the fifteen dressed stones, but follow the curve within each one.
    slices=(3,2,1)[level]
    for j in range(15):
        angles=[pi*(j+.014+.972*i/slices)/15 for i in range(slices+1)]
        rim=96 if j==7 else 89
        arc=[(rim*cos(t),156+rim*sin(t)) for t in angles]
        arc.extend((65*cos(t),156+65*sin(t)) for t in reversed(angles))
        slab(arc,-310 if j==7 else -304,37,chalk if j==7 else sandstone)
    box(0,-309,6,197,72,12,stone)
    group("Portal and threshold",STONE,2.15)
    for j in range(-5,6):
        x=j*11.6
        board=[(x-5.5,0),(x+5.5,0)]
        for i in range(slices+1):
            edge=x+5.5-11*i/slices
            board.append((edge,157+math.sqrt(65**2-edge**2)))
        slab(board,-289,12,endgrain)
    for s in (-1,1):
        for z in (40,139):
            box(s*40,-291,z,46,6,7,iron)
            box(s*16,-291,z,8,7,8,iron)
        box(s*61,-291,77,4,5,153,soot)
    box(0,-292,152,122,5,6,iron)
    box(0,-291,78,4,6,148,walnut)
    group("Planked door and ironwork",WOOD,.72)
    count=(32,16,10)[level]
    sides=8 if level==0 else 5
    loop=[]
    for i in range(count):
        t=2*pi*i/count
        for k in range(sides):
            u=2*pi*k/sides
            r=8+1.6*cos(u)
            loop.append((24+r*cos(t),-299+1.6*sin(u),93+r*sin(t)))
    def idx(i,k):
        return i%count*sides+k%sides
    solid(loop,[(idx(i,k),idx(i,k+1),idx(i+1,k+1),idx(i+1,k))
                for i in range(count) for k in range(sides)],gold)
    rod((24,-289,101),(24,-301,101),3.3,gold,12)
    group("Cast ring pull",WOOD)


def casement(x,y,z,paint,shutters=True):
    box(x,y,z,110,12,146,soot)
    for s in (-1,1):
        box(x+50*s,y-10,z,11,17,141,walnut)
        box(x,y-12,z+67*s,111,15,11,endgrain)
        if shutters:
            for j in range(3):
                box(x+s*(63+j*12),y-9,z,11.2,12,129,paint)
            for k in (-1,1):
                box(x+s*75,y-17,z+k*41,38,5,7,trim)
                box(x+s*61,y-19,z+k*41,21,3,4,iron)
            brace((x+59*s,y-17,z-38),(x+90*s,y-17,z+38),5,endgrain)
        for k in (() if level else (-1,0,1)):
            rod((x-45,y-12,z+40*k+s*20),(x+45,y-12,z+40*k-s*20),1.45,iron,4)
    box(x,y-14,z,7,12,128,endgrain)
    box(x,y-14,z+19,94,13,6,walnut)
    box(x,y-16,z-75,128,36,9,trim)
    box(x,y-12,z+77,130,28,11,walnut)


def chimney(x,y,base):
    box(x,y,base+140,89,76,281,mortar)
    for j in range(14):
        for s in (-1,1):
            box(x+s*23,y,base+10+20*j,44,81,19,rng.choice((stone,0x8d5340,0x915640)))
    box(x,y,base+282,110,101,14,stone)
    for s in (-1,1):
        sides=20 if not level else 10
        lathe(x+s*24,y,base+287,17,15,44,sides,oxblood)
        lathe(x+s*24,y,base+328,19,19,11,sides,oxblood)
        lathe(x+s*24,y,base+338,13,13,2,sides,soot)
    group("Capped chimney pots",STONE,.72)


def dormer(x,y,z,tint,paint):
    slab([(x-80,z),(x+80,z),(x+80,z+175),(x,z+266),(x-80,z+175)],y,207,lime)
    group("Dormer cheeks",PLASTER)
    casement(x,y-5,z+86,paint,False)
    for s in (-1,1):
        box(x+79*s,y-7,z+88,13,19,176,walnut)
        brace((x+79*s,y-9,z+174),(x,y-9,z+261),12)
    group("Dormer window",WOOD,.8)
    tile_roof(x,y+88,z+155,106,127,119,tint)


def balcony():
    for j in range(-5,6):
        box(j*46,-378,302,44,129,15,endgrain)
        lathe(j*46,-438,306,6,4,72,7,walnut)
        lathe(j*46,-438,365,8,4,12,7,trim)
    for s in (-1,1):
        for j in (0,1):
            brace((s*(224-j*109),-279,190),(s*(224-j*109),-435,293),18)
        box(s*236,-379,378,11,142,12,endgrain)
        box(s*236,-382,344,9,8,77,walnut)
        box(s*236,-436,350,15,15,103,walnut)
        lathe(s*236,-436,400,14,2,26,6,trim)
    for z in (302,323,380):
        box(0,-437,z,503,16,14,endgrain)
    group("Cantilevered oak gallery",WOOD,1.4)


def counting_house(h):
    # A brick merchant's stepped gable. Stone copings sit above the tile pitch.
    for sign in (-1,1):
        for k in range(5):
            x = sign*(74*k+37)
            top = h+450-79*k
            box(x,-366,(h+top)/2,74,39,top-h,0x98543d)
            box(x,-368,top,80,57,13,chalk)
            if level<2:
                for row in range((top-h)//19):
                    box(x,-387,h+row*19+9,73,5,17,rng.choice([0x874732,0x995340,0x914e35]))
        box(323*sign,-336,538,39,77,529,sandstone)
        for z in (309,535,791):
            box(323*sign,-339,z,56,92,23,chalk)
    box(0,-366,h+467,66,67,51,sandstone)
    lathe(0,-366,h+491,34,4,62,8,slate)
    lathe(0,-366,h+554,8,5,18,8,gold)
    for height in (h,530):
        box(0,-356,height,722,79,21,chalk)
        box(0,-350,height-18,702,55,15,sandstone)
    for sign in (-1,1):
        for x in (107,211):
            box(x*sign,-391,h+89,24,7,93,soot)
            box(x*sign,-397,h+43,36,16,12,chalk)
    group("Stepped copper guild gable",STONE,.8)
    for j in range(12):
        def at(t):
            return (56*cos(t*pi/6),-400,h+289+56*sin(t*pi/6))
        rod(at(j),at(j+1),8,gold,6)
        rod((0,-401,h+289),at(j),3,walnut,5)
    box(0,-392,h+290,97,7,97,0x285155)
    group("Merchant wheel",WOOD)
    casement(0,-398,h+110,0x385865,False)


def dyers():
    # An oriel of dark oak projects over the lintel, with a flared copper hood.
    for side in (-1,1):
        brace((side*82,-313,266),(side*82,-427,334),16)
        box(side*98,-384,422,13,123,166,walnut)
        for k in range(5):
            box(side*105,-337-k*21,422,14,19,159,endgrain)
    box(0,-381,333,231,143,19,walnut)
    box(0,-380,348,220,148,10,trim)
    box(0,-381,502,238,158,19,walnut)
    group("Oriel brackets",WOOD,.9)
    casement(0,-438,422,0x3b6659)
    loft([(i*134,-367+j*114,511) for i,j in ((-1,-1),(1,-1),(1,1),(-1,1))],
         [(i*74,-339+j*46,594) for i,j in ((-1,-1),(1,-1),(1,1),(-1,1))],0x3e645a)
    box(0,-481,513,269,9,9,gold)
    for sign in (-1,1):
        box(sign*134,-367,513,9,230,9,gold)
        for z in (296,544):
            box(sign*214,-328,z,177,34,13,trim)
    group("Verdigris oriel canopy",CLAY)


def house(style):
    h=(578,554,794,794,578)[style]
    pitch=(379,338,406,370,289)[style]
    paint=(0x406352,0x874436,0x3e5358,0x37585e,0x374d38)[style]
    tint=(0x944730,0x47505a,0x703c32,0x434953,0x426652)[style]
    stucco=(0xe1d0a7,0xd9c39f,0xdbc6ad,0xb5785d,0xd5a064)[style]
    masonry()
    doorcase()
    box(0,-21,144+h/2,656,574,h-278,stucco)
    if style==1:
        loft([(-329,y,z) for y,z in [(-308,h-12),(268,h-12),(-20,h+pitch)]],
             [(329,y,z) for y,z in [(-308,h-12),(268,h-12),(-20,h+pitch)]],stucco)
    else:
        slab([(-329,h-16),(329,h-16),(0,h+pitch)],-308,576,stucco)
    group("Limewashed upper storeys",PLASTER)
    for j in range(-6,7):
        box(j*52,-301,271,20,97,24,walnut)
        box(j*52,-345,271,16,8,15,trim)
    for height in ([284,532,h] if style in (2,3) else [284,h]):
        box(0,-20,height,684,605,19,walnut)
        box(0,-22,height+12,684,606,6,trim)
    for s in (-1,1):
        for y in (-314,274):
            for x in (116,322):
                box(s*x,y,(h+286)/2,20,23,h-275,walnut)
            brace((s*121,y,297),(s*312,y,486),15)
        for y in (-302,-105,92,262):
            box(s*332,y,(h+286)/2,19,17,h-270,walnut)
        for y in (-294,104):
            brace((s*334,y,291),(s*334,y+153,500),16)
        if style==1:
            for t in (-1,1):
                brace((s*331,-20,h+pitch),(s*331,-20+288*t,h),16)
            box(s*332,-20,h+pitch/2,17,19,pitch,walnut)
        else:
            for y in (-315,275):
                brace((0,y,h+pitch),(s*331,y,h-5),22)
                brace((s*295,y,h+22),(0,y,h+pitch*.49),13)
                box(s*136,y,h+.27*pitch,16,23,pitch*.54,walnut)
    group("Timber frame and pegged joints",WOOD,1.42)
    if style!=1:
        for y in (-315,275):
            box(0,y,h+pitch/2,17,27,pitch,walnut)
            box(0,y,h+pitch*.46,361,23,16,walnut)
        if style!=3:
            casement(0,-332,h+83,paint,False)
        group("Attic window",WOOD,.8)
    for s in (-1,1):
        casement(s*207,-282,148,paint)
        # Side casements use the same recessed joinery rotated onto each return.
        start=len(verts)
        casement(0,-350,420,paint,False)
        for i in range(start,len(verts)):
            x,y,z=verts[i]
            verts[i]=(-s*y,s*x-.10,z)
    for level in ([420,659] if style in (2,3) else [420]):
        for x in (-214,0,214):
            if style!=4 or x:
                casement(x,-326,level,paint)
            start=len(verts)
            casement(x,-282,level,paint,False)
            for i in range(start,len(verts)):
                a,b,c=verts[i]
                verts[i]=(-a,-b,c)
    group("Leaded lights and shutters",WOOD,.86)
    if style==0:
        balcony()
    elif style==1:
        for x in (-154,154):
            dormer(x,-306,h-15,tint,paint)
    elif style==3:
        counting_house(h)
    elif style==4:
        dyers()
    if style==2:
        # A hoist over the attic door, with a sprung timber strut.
        box(0,-424,h+191,22,236,24,walnut)
        brace((0,-339,h+93),(0,-511,h+190),14)
        rod((0,-502,h+181),(0,-502,h+46),2,iron,6)
        rod((-9,-502,h+43),(9,-502,h+43),17,endgrain,12)
        group("Malt hoist",WOOD)
    tile_roof(0,-21,h-20,336 if style==1 else 373,
              366 if style==1 else 349,pitch+59,tint,style==1)
    chimney(211,109,h+pitch*.35)


def kiln():
    # The fabric above the door lifts as one piece when visiting the pottery.
    box(0,0,308,879,719,22,walnut)
    slab([(-429,315),(429,315),(0,608)],-348,697,lime)
    group("Kiln gable",PLASTER)
    for side in (-1,1):
        brace((0,-358,616),(side*438,-358,308),20)
        brace((side*164,-355,228),(side*75,-355,312),22)
        box(side*152,-358,406,18,23,178,walnut)
    box(0,-359,457,418,20,16,walnut)
    box(0,-360,535,20,26,138,walnut)
    casement(0,-368,392,green,False)
    group("Loft gallery",WOOD)
    tile_roof(0,0,318,469,404,331,0x385d58)
    chimney(-261,82,413)


def sun_bell():
    # Extend the gallery house with painted spandrels, fretwork, a gilded
    # sundial, bellcote and a double row of scalloped bargeboards.
    house(0)
    lake, cream, copper = 0x1d5860, 0xffdf95, 0x588477
    for side in (-1,1):
        for x in (126,302):
            box(side*x,-334,423,11,10,251,lake)
            for z in (313,534):
                lathe(side*x,-334,z,12,12,13,8,gold)
        for j in range(9 if level<2 else 4):
            t=(j+.5)/(9 if level<2 else 4)
            x=side*(20+310*t)
            z=935-360*t
            slab([(x-18,z),(x,z-41),(x+18,z)],-383,15,lake)
            if not level:
                rod((x,-393,z-17),(x,-382,z-17),5,cream)
        brace((side*11,-378,969),(side*355,-378,572),18,walnut)
        brace((side*11,-389,969),(side*355,-389,572),6,gold)
        for x in (110,183,282):
            box(side*x,-354,549,58,15,27,lake)
            rod((side*x,-368,550),(side*x,-361,550),9,gold)
    for j in range(-5,5):
        x=23+46*j
        slab([(x-20,375),(x-13,349),(x,333),(x+13,349),(x+20,375)],-451,11,lake)
        rod((x,-456,356),(x,-449,356),8,cream,6)
    # Clock sun with tapered rays over the lintel.
    rod((0,-357,821),(0,-385,821),71,lake,24)
    rod((0,-385,821),(0,-399,821),31,gold,20)
    for i in range(12):
        a=2*pi*i/12
        rod((34*cos(a),-391,821+34*sin(a)),(61*cos(a),-391,821+61*sin(a)),4,cream,5)
    group("Painted gallery and sundial",WOOD,.65)
    for side in (-1,1):
        box(61*side,-159,1052,19,100,190,walnut)
        box(61*side,-159,1114,26,116,14,trim)
    box(0,-159,1140,174,149,24,walnut)
    lathe(0,-159,1151,121,22,130,8,copper,pi/8)
    lathe(0,-159,1279,16,6,40,8,gold)
    lathe(0,-159,1085,19,14,47,12,iron)
    lathe(0,-159,1035,37,23,56,16,gold)
    lathe(0,-159,1023,47,36,15,16,0x976137)
    lathe(0,-159,1002,9,10,23,8,iron)
    group("Copper bellcote",WOOD)


def fishing_skiff():
    # A five-metre clinker-built fishing boat. Curve the strakes up at
    # the bow and stern. The keel sits 32 cm below the surface.
    count=(20,14,8)[level]
    def hull(t,h,s,inner=0):
        breadth=86*(1-t*t*.95)*(.48+.52*h)
        return (s*(breadth-inner),t*(227+23*h),-32+h*93+32*t*t)
    for s in (-1,1):
        for i in range(count):
            a,b=2*i/count-1,2*(i+1)/count-1
            for j in range(5):
                def section(t):
                    return [hull(t,j/5,s),hull(t,(j+1)/5,s),hull(t,(j+1)/5,s,3),hull(t,j/5,s,3)]
                loft(section(a),section(b),(oak,trim,endgrain,0x236361,0xf4ce8e)[j])
            rod(hull(a,1,s),hull(b,1,s),5,walnut,6)
        rod((0,s*227,0),(0,s*250,102),7,walnut)
        for j in (-3,-2,-1,0,1,2,3):
            rod(hull(j/4,.14,s,4),hull(j/4,.94,s,4),3,trim,5)
    for j in range(-4,5):
        box(0,j*41,-5,84-3*j*j,39,6,endgrain)
    for j in (-1,0,1):
        box(0,j*113,42,142-28*abs(j),35,8,trim)
    for s in (-1,1):
        rod((s*35,-146,60),(s*44,113,53),3.6,oak,7)
        box(s*44,145,53,18,74,6,0xb88a54)
    if level<2:
        for k in range(4):
            for i in range(16):
                def knot(q):
                    a=2*pi*q/16
                    return (21*cos(a),-58+21*sin(a),4+4*k)
                rod(knot(i),knot(i+1),2,0xccae79,5)
        for j in range(6):
            box(38,-66+10*j,24,7,8,18,0xb94b2b if j%2 else chalk)
    group("Pine skiff, oars, net floats and coiled line",WOOD)


import sunwell_joinery as joinery

buildings=("Guildhall","Weaver","Malthouse","KilnRoof","CountingHouse","Dyers","SunBell","FishingSkiff")
# A scratch rebuild makes three models. An artist re-export uses the
# editable close mesh and leaves both approved distance meshes alone.
masters = None
if "--from-masters" in sys.argv:
    masters = Path(sys.argv[sys.argv.index("--from-masters")+1]).resolve(strict=True)
    if out.resolve() == masters:
        raise ValueError("Keep the FBX output separate from the masters")
if (out / "SUNWELL_MASTERS").exists():
    raise ValueError("Choose a scratch folder for generated meshes")


def from_master(base):
    with bpy.data.libraries.load(str(masters/(base+".blend")), link=False) as (src, dst):
        dst.objects = src.objects
    for obj in dst.objects:
        if obj is None or obj.type != "MESH" or obj.get("surface") is None:
            continue
        if obj.get("surface") not in range(4) or not obj.data.color_attributes.get("Pigment"):
            raise ValueError("Check Pigment and atlas quadrant on "+obj.name)
        bpy.context.collection.objects.link(obj)
        for layer in list(obj.data.uv_layers):
            obj.data.uv_layers.remove(layer)
        parts.append(obj)
    if not parts:
        raise ValueError("No marked parts in "+base)
    bpy.context.view_layer.update()
    export_model(base, unwrap, editable=False)


for index, base in enumerate(buildings):
    if "--only" in sys.argv and base not in sys.argv[sys.argv.index("--only")+1:]:
        continue
    if "--refine" in sys.argv and index < 6:
        continue
    if masters:
        level = 0
        from_master(base)
        for obj in parts:
            bpy.data.objects.remove(obj, do_unlink=True)
        parts.clear()
        continue
    for level in range(3):
        rng.seed(5271+index)
        if base=="SunBell":
            sun_bell()
        elif base=="FishingSkiff":
            fishing_skiff()
        elif index==3:
            kiln()
        else:
            house(index if index<3 else index-1)
        if base=="SunBell":
            joinery.bellhouse(level,group,brace)
        joinery.workshop(base,level,group,brace)
        name = base if not level else base+"_LOD"+str(level)
        export_model(name, unwrap, editable=level==0)
        print(name, sum(len(o.data.loop_triangles) for o in parts), "triangles", flush=True)
        for obj in parts:
            bpy.data.objects.remove(obj, do_unlink=True)
        parts.clear()
