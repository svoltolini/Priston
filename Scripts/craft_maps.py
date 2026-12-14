"""Original height fields for plaster, limestone, oak and tiles, plus a cutout leaf spray.

Runs in Blender's Python. Maps are generated numerically from a seed, in linear
space. TGA scanlines use a top-left origin, matching UV coordinates in Unreal.
"""
from pathlib import Path
import struct
import sys

import numpy as np

out = Path(sys.argv[sys.argv.index("--") + 1])
out.mkdir(parents=True, exist_ok=True)
rng = np.random.default_rng(43587)


def write(name, pixels):
    h, w, channels = pixels.shape
    assert channels == 4 and np.isfinite(pixels).all()
    header = struct.pack("<BBBHHBHHHHBB", 0, 0, 2, 0, 0, 0, 0, 0, w, h, 32, 40)
    bgra = (np.clip(pixels[:, :, [2, 1, 0, 3]], 0, 1)*255+.5).astype(np.uint8)
    (out / (name+".tga")).write_bytes(header + bgra.tobytes())


size = 1024
y, x = np.mgrid[0:size, 0:size].astype(np.float32)/size


def field(cols, rows, u=x, v=y):
    # Smooth, repeatable value noise with independent frequency along the grain.
    a, b = u*cols, v*rows
    i, j = np.floor(a).astype(int), np.floor(b).astype(int)
    t, s = a-i, b-j
    t, s = t*t*(3-2*t), s*s*(3-2*s)
    lut = rng.uniform(-1, 1, (rows, cols)).astype(np.float32)
    def row(k):
        return (1-t)*lut[k % rows, i % cols]+t*lut[k % rows, (i+1) % cols]
    return (row(j)*(1-s)+row(j+1)*s).astype(np.float32)


def pack(relief, value, roughness):
    # Red/green encode tangent normal X/Y. Reconstruct positive Z in the shader.
    dy, dx = np.gradient(relief)
    length = np.sqrt(1+dx*dx+dy*dy)
    return np.stack((.5-.5*dx/length, .5-.5*dy/length, value*.625, roughness), axis=2)


def oak():
    v = y+field(6, 9)*.009+field(33, 34)*.001
    knots = np.zeros_like(x)
    for _ in range(24):
        cx, cy = rng.random(2)
        radius = ((x-cx)*19)**2+((y-cy)*31)**2
        v += .042*(y-cy)*32*np.exp(-radius)
        knots += np.exp(-radius*5)
    rings = np.sin(835*v+field(11, 26)*2)
    fibre = field(27, 391, x, v)
    cracks = np.clip((-field(6, 184, x, v)-.6)*3.5, 0, 1)
    tone = field(6, 72, x, v)*.23 + rings*.085 + fibre*.24 - cracks*.56 - knots*.69
    return pack(tone*1.9, 1+tone, .78-.12*fibre+.09*cracks)


def mineral(kind):
    broad = field(10, 11)*.68+field(24, 22)*.32
    coarse = field(62, 59)*.6+field(128, 117)*.4
    fines = field(386, 379)*.7+field(824, 841)*.3
    pores = np.maximum(0, -field(213, 205)-.57)*1.8
    if kind == "limestone":
        seam = np.exp(-abs(field(8, 9)+coarse*.09+fines*.034)*55)
        h = broad*2 + coarse*1.6 + fines*.41 - pores*1.7 - seam*.49
        tone = .21*broad+.24*coarse+.14*fines-.4*pores-.21*seam
    elif kind == "tile":
        h = coarse*.43+fines*.19-pores*.38
        tone = .21*broad+.14*coarse+.08*fines-.24*pores
    else:
        h = broad*.9+coarse*.67+fines*.32-pores*.45
        tone = .18*broad+.12*coarse+.092*fines-.21*pores
    return pack(h, 1+tone, (.7 if kind=="tile" else .87)-.15*coarse+.1*fines)


def foliage():
    # Paired leaves grow along curved twigs. Trace a midrib on every blade.
    sheet = np.zeros((size, size, 4), np.float32)
    sheet[:, :, :3] = (.51, .59, .36)
    def mark(u, v, angle, length, radius, color, stem=False):
        a, b = np.cos(angle), np.sin(angle)
        reach = int((length+radius)*size)+2
        ix, iy = int(u*size), int(v*size)
        region = np.s_[max(0, iy-reach):iy+reach, max(0, ix-reach):ix+reach]
        dx, dy = x[region]-u, y[region]-v
        t, w = (dx*a+dy*b)/length, (-dx*b+dy*a)/radius
        if stem:
            edge, light = 1-t*.4, 1
        else:
            w += .22*np.sin(t*np.pi)
            edge = np.maximum(0, np.sin(t*np.pi))**.79*(.96+.04*np.cos(t*51))
            light = .8+.21*t+.1*w+.16*np.exp(-w*w*92)
        inside = (t>=0)&(t<=1)&(np.abs(w)<edge)
        patch = sheet[region]
        patch[inside,:3] = color if stem else light[inside,None]*color
        patch[inside,3] = 1
    for branch in (0, -1, 1, -2, 2):
        u, v = .5, .98-.09*abs(branch)
        count = 9 if branch==0 else 6
        for i in range(count):
            angle = -.5*np.pi+.38*branch+.13*np.sin(i*.86+branch)
            length = .092 if branch==0 else .081
            mark(u, v, angle, length+.006, .006-.00048*i, (.35,.27,.12), True)
            u, v = u+np.cos(angle)*length, v+np.sin(angle)*length
            for side in [-1, 1]:
                tip = angle+side*rng.uniform(.6,1.39)
                tint = np.array((.74+.02*i, .82+.016*i, .51+.01*i))*rng.uniform(.67,1.17)
                mark(u,v,tip,rng.uniform(.084,.152),rng.uniform(.022,.043),tint)
    write("T_LeafSpray", sheet)


# Top left through bottom right in Unreal's coordinate system.
atlas = np.concatenate([np.concatenate([oak(), mineral("limestone")], axis=1),
                        np.concatenate([mineral("plaster"), mineral("tile")], axis=1)], axis=0)
write("T_CraftDetail", atlas)
foliage()

# Tileable wind-driven water. Store wave slopes, refracted light filaments
# and a soft fractal cloud field in independent linear channels.
def relief_xy(h, power):
    def slope(axis):
        return .5 + power*(np.roll(h, 1, axis)-np.roll(h, -1, axis))
    return slope(1), slope(0)


cloud = sum(field(4*2**k, 4*2**k)*(.57**k) for k in range(7))
u = field(7, 9)*.022+x
v = field(12, 5)*.025+y
waves = field(9, 20, u, v)+.51*field(15, 58, u, v)+.25*field(41, 117, u, v)+.08*field(109, 167)
caustic = np.exp(-11*np.abs(field(12, 14, u, v)))+.6*np.exp(-16*np.abs(field(17, 9, u, v)))
write("T_Current", np.stack((*relief_xy(waves, 2.3), caustic, .5+.29*cloud), axis=2))

# Pitted, worn stone with fine seams and a broad mask for standing water.
fleck = field(224, 249)*.61+field(689, 672)*.39
weather = field(21, 26)*.51+field(74, 79)*.28+field(140, 142)*.21
crack = np.exp(-85*np.abs(field(9, 9, u, v)+weather*.12+fleck*.014))
pit = np.maximum(0, -fleck-.36)
height = weather+fleck*.23-pit*1.3-crack*.74
pigment = .59+.2*weather+.1*fleck-.23*pit-.21*crack+.09*cloud
write("T_Sett", np.stack((*relief_xy(height,.62), pigment, .48+.28*cloud+.1*weather), axis=2))
