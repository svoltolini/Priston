"""Original additive joinery for the Sunwell craft masters. Coordinates in cm."""
from blender_parts import *

lake, sea, butter, verdigris = 0x156064, 0x237c75, 0xffdc89, 0x458577
chestnut, light_oak, sandstone = 0x683923, 0xb57640, 0xe0bf8c


def sun(x,y,z,r,n,paint=gold):
    def p(a,b):
        return (x+r*b*cos(a),z+r*b*sin(a))
    rod((x,y+2,z),(x,y-4,z),r*.37,paint,16)
    for i in range(n):
        a=i*2*pi/n
        slab([p(a-.21,.43),p(a+.21,.43),p(a,1 if i%2==0 else .79)],y-2,5,
             butter if i%2==0 else paint)


def bellhouse(detail,group,brace):
    # Bell shelter open on four sides. Knee braces rise into a banded
    # octagonal cornice, the ribs terminate in a gilt bead at the hip.
    for s in [-1,1]:
        for j in [-1,1]:
            brace((s*62,-159+41*j,1047),(s*22,-159+41*j,1128),9,light_oak)
            box(s*61,-159+j*48,1056,9,11,132,lake)
        for h in (990,1094,1122):
            box(s*61,-159,h,25,114,7,gold)
        box(0,-159+72*s,1144,175,9,10,lake)
    for i in range(8):
        a=(i+.5)*pi/4
        rod((120*cos(a),-159+120*sin(a),1152),(21*cos(a),-159+21*sin(a),1281),3.1,gold,6)
    lathe(0,-159,1149,124,124,7,8,sea,pi/8)
    lathe(0,-159,1177,105,101,6,8,verdigris,pi/8)
    lathe(0,-159,1256,45,39,8,8,lake,pi/8)
    lathe(0,-159,1286,20,10,14,8,0xffc557)
    lathe(0,-159,1040,39,37,5,16,butter)
    group("Open belfry • copper seams and carved knees",0,.55)
    for s in [-1,1]:
        brace((0,307,954),(s*328,307,572),16,chestnut)
        brace((0,292,739),(s*167,292,577),11,sea)
        box(0,301,563,672,45,15,lake)
        # Street gallery with pendant end posts and flared consoles.
        box(s*231,-437,263,16,16,83,chestnut)
        for h in (238,282,323):
            box(s*231,-437,h,26,25,9,gold)
        lathe(s*231,-437,206,3,16,30,8,lake)
        for k in range(5):
            a=k*pi/10
            b=(k+1)*pi/10
            brace((s*227,-429+117*cos(a),172+117*sin(a)),
                  (s*227,-429+117*cos(b),172+117*sin(b)),12,light_oak)
    rod((0,287,777),(0,314,777),73,lake,24)
    sun(0,317,777,66,12)
    group("Gallery corbels and courtyard sun",0,.84)
    # The entrance is read at under ten metres.
    if detail<2:
        for s in [-1,1]:
            for i in range(6):
                box(77*s,-305,13+i*26,13,5,21,sandstone)
            for h,w in ((18,34),(147,30),(154,34)):
                box(77*s,-295,h,w,38,6,chalk)
            for z in (40,139):
                for x in (18,36,56):
                    rod((x*s,-294,z),(x*s,-298,z),2.25,gold,6)
            box(s*18,-332,11,28,16,2,0xc8b28e)
        for i in range(15):
            a=pi*(i+.5)/15
            rod((77*cos(a),-300,156+77*sin(a)),(77*cos(a),-312,156+77*sin(a)),4.4,
                gold if i%2 else green,6)
        group("Split limestone and bronze gate studs",1,.48)
        # Sunrise fanlight and pinstriped timber.
        slab([(-56,157),(56,157)]+[(56*cos(i*pi/16),157+56*sin(i*pi/16)) for i in range(1,16)],-291,4,lake)
        for i in range(9):
            a=pi*i/8
            rod((0,-295,157),(58*cos(a),-295,157+58*sin(a)),1.65,butter,5)
        rod((0,-292,157),(0,-299,157),12,gold,16)
        for s in [-1,1]:
            for x in (7,53):
                box(x*s,-291,89,2,5,86,light_oak)
            for i in range(4):
                box(s*(20+46*i),-448,388,38,7,5,butter)
        sun(0,-403,821,30,12,butter)
        group("Inlaid fanlight and gilt centre",0,.37)
        # Twin roof vents on the courtyard slope.
        for s in [-1,1]:
            box(s*335,152,160,16,156,175,chestnut)
            box(s*346,152,160,9,134,156,lake)
            for j in range(9):
                box(s*353,152,96+j*16,10,129,6,sea)
            for z in (75,247):
                box(s*346,152,z,45,171,12,light_oak)
        group("Cellar return louvres",0,.9)


def workshop(name,lod,group,brace):
    if name=="FishingSkiff":
        for s in (-1,1):
            for side in (-1,1):
                rod((s*79,side*42,58),(s*79,side*42,74),3,light_oak)
                rod((s*79,side*42-9,72),(s*79,side*42+9,72),3,iron)
            # Split thwart knee, fitted bow locker and a painted stem.
            brace((s*48,111,40),(s*62,111,60),6)
            box(0,175*s,54,55,42,8,chestnut)
            box(0,175*s,60,49,6,4,gold)
            lathe(0,s*248,95,8,5,10,8,sea)
        group("Mooring cleats and dry lockers",0,.58)
        return
    if name=="KilnRoof":
        for side in (-1,1):
            brace((side*419,358,314),(0,358,616),17,chestnut)
            for f in range(4):
                box(side*(62+90*f),-381,324,86,18,16,lake)
                box(side*(62+90*f),-390,324,16,9,16,gold)
            box(side*159,356,406,16,23,179,oak)
        box(0,357,456,389,19,18,oak)
        for x in (-235,235):
            lathe(x,-360,356,21,33,39,10,0xb56238)
            lathe(x,-360,395,33,14,18,10,sea)
            lathe(x,-360,413,14,18,11,10,0xffbb67)
        sun(0,-379,546,36,8)
        group("Twin glaze urns and kiln ridge",0,.68)
        return
    kind=["Guildhall","Weaver","Malthouse","CountingHouse","Dyers","SunBell"].index(name)
    tone=[0x426354,0x994b36,0x575569,0x346469,0x417569,lake][kind]
    height=[578,554,794,794,578,578][kind]
    # A service door in the alley, flanked by grated cellar openings.
    sign=1 if kind in (0,2,4) else -1
    x=sign*(132 if kind%3==0 else 0)
    box(x,280,105,149,17,210,chestnut)
    for j in range(-3,4):
        box(x+j*18,292,99,17.5,11,189,tone)
    brace((x-sign*56,301,20),(x+sign*56,301,173),9,light_oak)
    for s in (-1,1):
        box(x+77*s,282,109,14,32,218,oak)
        box(x,301,98+s*75,132,8,11,light_oak)
    box(x,290,220,189,49,10,light_oak)
    if lod<2:
        for s in (-1,1):
            if abs(x-s*209)<115: continue
            box(s*209,281,83,111,11,76,shadow)
            for j in range(-2,3): box(s*209+20*j,292,83,4,8,75,iron)
            for z in (40,124): box(s*209,287,z,134,27,11,sandstone)
        rod((x+47,294,92),(x+47,311,92),5,gold)
    for s in (-1,1):
        if name!="SunBell":
            # Side coal shutters keep the narrow passage clear.
            box(s*333,-124,141,16,139,139,oak)
            for j in (-1,1):
                box(s*346,-124+32*j,141,11,60,124,tone)
                box(s*353,-124,141+39*j,9,136,9,light_oak)
            box(s*346,-124,67,45,169,14,stone)
        if kind in (2,3):
            box(s*332,-10,657,19,126,144,oak)
            for j in (-1,1):
                box(s*344,-10+j*28,657,14,52,130,tone)
            brace((s*343,118,539),(s*343,253,775),13)
            brace((s*343,-130,539),(s*343,-295,775),13)
    group("Courtyard doors and side returns",0,.74)
    if kind==5: return
    if kind==0:
        for s in (-1,1):
            for j in range(5):
                brace((s*46*j,-446,310),(s*46*(j+1),-446,372),6,tone)
            brace((s*103,-343,607),(s*269,-343,588),9,tone)
            lathe(s*236,-436,420,8,4,9,8,gold)
    elif kind==1:
        for s in (-1,1):
            for j in range(5):
                x=s*154+(j-2)*25
                slab([(x-12,808-abs(j)*29),(x+12,808-abs(j)*29),(x,778-abs(j)*29)],-338,9,tone)
            # Pierced loom motif under the paired dormers.
            box(s*154,-340,531,181,13,26,oak)
            for j in range(3): box(s*154+(j-1)*52,-350,531,31,8,12,sandstone)
            rod((s*328,-20,705),(s*354,-20,705),52,chestnut,12)
            rod((s*354,-20,705),(s*357,-20,705),37,tone,12)
    elif kind==2:
        # Hoist sheave, slatted malt loft, grain emblem.
        for s in (-1,1):
            rod((s*8,-502,966),(s*18,-502,966),22,iron,12)
            for k in range(3):
                brace((s*128,-340,828+k*37),(s*199,-340,873+k*37),12,light_oak)
        for j in range(-2,3): box(0,292,887+j*19,126,13,10,tone)
    elif kind==3:
        # Stone-capped stairs on the rear parapet.
        for s in (-1,1):
            for i in range(4):
                x=s*(43+78*i)
                h=352-i*80
                box(x,293,height+h/2,77,22,h,0xa65e44)
                box(x,294,height+h,82,36,12,chalk)
                box(x,307,height+h-47,28,8,61,tone)
            for j in range(4):
                box(323*s,-384,353+113*j,23,12,68,tone)
    else:
        for s in (-1,1):
            for j in range(4):
                x=s*(14+30*j)
                rod((x,-483,514),(x*.56,-386,595),2.7,gold,5)
            box(s*239,-333,538,147,20,29,tone)
        for j in range(7):
            x=30*(j-3)
            slab([(x-14,332),(x+14,332),(x,302+abs(j)*4)],-452,13,tone)
    group("Trade carving • "+name,0,.58)
