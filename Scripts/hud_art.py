"""Original miniature metalwork for Priston. Render with resvg-py 0.5.0."""
from math import sin, cos, radians
from pathlib import Path
from random import Random
import resvg_py

dest = Path(__file__).resolve().parents[1]/'Saved/Hud'
dest.mkdir(parents=True, exist_ok=True)
svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="2048" height="1024" viewBox="0 0 1024 512"><defs>']
out = svg.append
for name, ramp in {
    'brass':'ffe5a1 b3753f 63391e e2ae63 875332 4d2b20 fbd387',
    'leaf':'fff3b9 ebbb6a c07d3e 91522b ffda8a',
    'rim':'492817 c99049 ffe4a3 a66231 42251c',
    'steel':'d2ebfa 748999 334151 768896 232736',
    'hide':'524131 281e1b 151316 271c18 493123',
    'inlay':'27454c 17262e 11171f 0b0e14 161f26',
    'garnet':'672119 ff825a de3127 b8101d 630817',
    'lapis':'13335e 89ddff 299bf9 195dc3 112967',
    'jade':'09472f a2fda1 34bd73 11825d 0c4034',
    'sun':'49210e ffffda ffd66d bf611c 451b06',
    'leather':'ecaf63 925032 6b3821 391e16',
}.items():
    colours=ramp.split()
    out(f'<linearGradient id="{name}" x2="0%" y2="100%">')
    for i,c in enumerate(colours):
        out(f'<stop offset="{i/(len(colours)-1)}" stop-color="#{c}"/>')
    out('</linearGradient>')
for name, ramp in {'aqua':['caffff','00b3d8','154778','10101b'],
                   'amber':['fff3a1','ff9839','a44613','251313'],
                   'green':['cef374','51a774','1f5351','0d171c'],
                   'bolt':['fffbd3','e4b85b','6d3a1d','110c0c']}.items():
    out(f'<radialGradient id="{name}" cx="43%" cy="37%" r="64%">')
    for i,c in enumerate(ramp):
        out(f'<stop offset="{i/3}" stop-color="#{c}"/>')
    out('</radialGradient>')
out('</defs>')

def paint(p):
    return p if p.startswith('#') or p=='none' else f'url(#{p})'

def style(fill,stroke='none',w=1):
    return f'fill="{paint(fill)}" stroke="{paint(stroke)}" stroke-width="{w}" stroke-linejoin="round"'

def rect(x,y,w,h,c,r=0,edge='none',thick=1):
    out(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" {style(c,edge,thick)}/>')

def circle(x,y,r,c,edge='none',thick=1):
    out(f'<circle cx="{x}" cy="{y}" r="{r}" {style(c,edge,thick)}/>')

def path(d,c,edge='none',w=1):
    out(f'<path d="{d}" {style(c,edge,w)}/>')

def group(x,y,turn=0,s=1):
    out(f'<g transform="translate({x} {y}) rotate({turn}) scale({s})">')

def end():
    out('</g>')

def gem(x,y,size,tint='aqua'):
    group(x,y,0,size/10)
    path('M0 -12 L9 0 0 12 -9 0Z','brass','#1b1210',1.3)
    path('M0 -8 L6 0 0 8 -6 0Z',tint,'#231816',1)
    path('M0 -7 L0 -1 -5 0Z','#fffcc6')
    end()

def rays(x,y,r,step,base=0):
    for k in range(0,360,step):
        group(x,y,k+base)
        path(f'M0 {-r} L0 {-r+(5 if k%30==0 else 2.3)}','none','#f9d38d' if k%30==0 else '#b6874e',1)
        end()

def band(x,y,r):
    for radius,thick,c in [(r+1,4,'#191116'),(r-2,6,'brass'),(r-5,1,'#ffe8a8'),
                           (r-8,5,'#232027'),(r-11,2,'leaf'),(r-13,2,'#28170e')]:
        circle(x,y,radius,'none',c,thick)
    rays(x,y,r-6,5)
    for k in range(0,360,45):
        a=radians(k)
        circle(x+(r-2)*cos(a),y+(r-2)*sin(a),2.4,'bolt','#271712',.7)

def curl(x,y,s,turn=0):
    group(x,y,turn,s)
    path('M0 0 Q11 -2 16 -10 C24 -24 35 -18 32 -11 C31 -7 23 -9 26 -13 C29 -11 30 -15 27 -15 C19 -14 24 -1 0 0Z','leaf','#30170c',.7)
    path('M1 1 Q16 2 24 -4 Q22 1 13 2 L4 2Z M9 -4 Q11 -17 21 -17 Q13 -11 9 -4Z','brass','#442920',.4)
    end()

# The band beneath the potions is chased leather with two brass rails.
path('M60 21 L367 21 380 16 573 16 584 21 724 21 735 16 858 16 878 26 890 26 890 42 915 72 890 102 890 116 867 116 856 126 130 126 98 111 60 111Z','brass','#0f0907',4)
rect(67,25,820,96,'hide',12,'#382116',3)
rect(70,29,810,88,'inlay',9,'#a57647',1.3)
for top in [25,119]:
    rect(91,top,780,2,'leaf')
rng=Random(459)
out('<g opacity="0.11">')
for _ in range(3800):
    x,y=rng.uniform(110,877),rng.uniform(30,116)
    rect(x,y,rng.uniform(.8,3),.6,rng.choice(['#f8dc9f','#080606']))
out('</g>')
for x in [378,578,730,873]:
    rect(x-3,23,6,97,'brass',2,'#221412',1.2)
    for y in [27,117]:
        circle(x,y,4,'bolt','#291910',1)
    gem(x,72,7,'amber')
for x in [389,452,515,592,660,743,810]:
    rect(x,39,57,66,'brass',7,'#0c080a',2.7)
    rect(x+2,41,53,62,'#181115',5,'#eed08b',.8)
    rect(x+4,43,49,58,'inlay',4,'#613b23',1.2)
    for j in [x+6,x+51]:
        for k in [45,99]:
            circle(j,k,1.7,'bolt')
    rect(x+16,29,25,17,'hide',4,'brass',1.2)
for y in [35,60,85]:
    rect(134,y,234,21,'rim',7,'#0d0808',2)
    rect(137,y+2,228,17,'#170f12',5,'#77553b',1)
rect(142,110,719,5,'#0c1017',2,'#8d673d',1)
for turn in [-1,1]:
    curl(879,72,1.14,turn*62)
    curl(114,72,.77,turn*56)
gem(893,72,19)
for y in (36,105):
    circle(877,y,3,'bolt')
# Clipped fills are sampled from independent strips of the atlas.
for i,c in enumerate(['garnet','lapis','jade','sun']):
    y=158+25*i
    rect(676,y,300,19,c)
    out('<g opacity=".21">')
    path(f'M676 {y+4} Q700 {y+12} 789 {y+6} T976 {y+5} V{y+8} H676Z','#fff8cb')
    for k in range(9):
        rect(706+k*30,y+12,.9,7,'#200809')
    end()
# Compass and portrait bezels have transparent centres.
band(370,275,105)
for turn in (0,90,180,270):
    group(370,275,turn)
    path('M-10 -97 L0 -117 10 -97 0 -90Z','leaf','#311e16',1.6)
    path('M0 -114 L0 -94 -6 -98Z','#885129')
    end()
band(572,226,62)
for side in [-1,1]:
    curl(572+side*46,260,.75,0 if side==1 else 180)
gem(572,166,8)
circle(572,279,16,'brass','#150d0a',2)
circle(572,279,12.7,'inlay','#ffd688',1)
# Date, location and routes.
rect(5,164,222,60,'brass',10,'#170f0a',2.5)
rect(8,167,216,54,'inlay',8,'#321a0f',2)
rect(11,170,210,48,'none',6,'#98653b',.8)
circle(36,194,23,'rim','#100b0d')
circle(36,194,20,'#141922','#f5cb84')
rays(36,194,18,30)
gem(221,194,7)
for y in [238,273]:
    rect(5,y,222,32,'hide',5,'#241610',1.4)
    rect(7,y+1,218,29,'inlay' if y==238 else 'green',4,'#a47542',1)
    gem(24,y+16,6,'amber' if y==238 else 'aqua')
    path(f'M206 {y+12} l4 4 -4 4','none','#e5bf7c',1.6)
# Waylight, sprint, satchel, graphics and field scout.
for i,bg in enumerate(['aqua','green','amber','aqua','amber']):
    group(46+90*i,464)
    circle(0,0,34,bg,'#191115',2)
    circle(0,0,32,'none','#c29660',1.3)
    if i==0:
        circle(0,0,19,'none','#ffdc9b',2)
        for j in range(8):
            group(0,0,45*j,1 if j%2==0 else .57)
            path('M0 -32 L7 -6 0 0 -7 -6Z','leaf','#633017',1)
            path('M0 -30 L0 -2 -5 -7Z','#ffffe3')
            end()
        gem(0,0,10)
    elif i==1:
        for j in range(3):
            group(0,j*4-7,0,1-j*.16)
            path('M-31 -13 Q-14 -12 2 -16 L20 -7 9 0 Q-7 0 -25 -8Z','leaf','#542816',1.4)
            end()
        path('M3 -14 L16 -17 14 2 Q33 11 26 17 L-2 19 -9 9Z','leather','#28160e',2)
        path('M-4 17 L27 14 27 19 -6 22Z M1 -11 L18 -15 18 -9 0 -5Z','leaf','#371c12',1)
        gem(7,0,5,'green')
    elif i==2:
        path('M-12 -10 Q-11 -38 11 -20 L12 -10','none','#412113',6)
        rect(-23,-15,46,35,'leather',6,'#2a150d',2)
        path('M-23 -15 H23 V-2 L0 5 -23 -2Z','leather','#351c12',2)
        rect(-5,-4,10,15,'leaf',1,'#452410',1.5)
        rect(-2,-2,4,6,'hide')
        for x in [-16,16]:
            circle(x,10,3,'bolt')
    elif i==3:
        for a in range(0,360,45):
            group(0,0,a)
            rect(-4,-26,8,11,'leaf',1,'#3b2211',1)
            end()
        circle(0,0,20,'leaf','#462917',1.6)
        circle(0,0,12,'inlay','#523822',1.4)
        circle(0,0,7,'aqua','brass',1.5)
    else:
        path('M-28 0 Q0 -35 28 0 Q0 35 -28 0Z','leaf','#4e2d1e',1.8)
        circle(0,0,12,'inlay','brass')
        gem(0,0,8)
    end()
out('</svg>')
art=''.join(svg)
(dest/'Astrolabe.svg').write_text(art)
(dest/'T_Astrolabe.png').write_bytes(resvg_py.svg_to_bytes(svg_string=art))
