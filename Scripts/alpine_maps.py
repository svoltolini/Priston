"""Seeded surface fields and branching silhouettes. Run in Blender's Python."""
from pathlib import Path
import struct
import sys
import numpy as np

out = Path(sys.argv[sys.argv.index("--")+1])
out.mkdir(exist_ok=True, parents=True)


def write(name, rgba):
    h, w, _ = rgba.shape
    assert np.isfinite(rgba).all()
    header = struct.pack("<BBBHHBHHHHBB", 0, 0, 2, 0, 0, 0, 0, 0, w, h, 32, 40)
    data = (np.clip(rgba[:, :, [2,1,0,3]], 0, 1)*255+.5).astype(np.uint8)
    (out/(name+".tga")).write_bytes(header+data.tobytes())


def fir(seed, width):
    # Taper the trunk, build sweeps of drooping branches, then grow
    # sprays back up towards the light. Alpha is geometric coverage.
    rng = np.random.default_rng(seed)
    bark = np.zeros((1024,512,4), np.float32)
    def stroke(x, y, xx, yy, radius, light, green):
        count = int(np.hypot(xx-x, yy-y))+2
        ix = np.linspace(x, xx, count).round().astype(int)
        iy = np.linspace(y, yy, count).round().astype(int)
        for a,b in offsets[radius]:
            px,py = np.clip(ix+a,0,511),np.clip(iy+b,0,1023)
            bark[py,px,0] = light
            bark[py,px,1] = green
            bark[py,px,3] = 1.
    offsets = {r: [(i,j) for i in range(-r,r+1) for j in range(-r,r+1) if i*i+j*j <= r*r]
               for r in range(9)}
    for i in range(16):
        stroke(256,1021-i*63,256,958-i*63,8-i//2,.32,0)
    for y in np.linspace(855,19,62):
        for sign in (-1,1):
            h = y/855
            span = (h**.78*width+5)*rng.uniform(.44,1.06)
            bend = rng.uniform(-.18,.45)*h
            hue = rng.uniform(.44,.82)
            def branch(t):
                return (256+sign*span*t, y+span*(bend*t+.42*t*(1-t)-.14*t**6))
            for t in np.linspace(0,1,int(span/6)+4):
                x,z = branch(t)
                stroke(x,z,*branch(min(t+.11,1.)),1,.34,.64)
                for side in (-1,1):
                    l = (6+35*h)*(1.12-.62*t)*rng.uniform(.33,1.2)
                    a = rng.uniform(.2,.85)*sign
                    stop = l*side
                    light = hue*(.72 if side==1 else 1.)*rng.uniform(.8,1.15)
                    stroke(x,z,x+a*l,z+stop,1,light*.68,1)
                    for k in (.16,.43,.75,.97):
                        tx,tz = x+a*l*k,z+stop*k
                        stroke(tx,tz,tx+sign*rng.uniform(3,12),tz+side*rng.uniform(2,10),1,light,1)
    # Soften detail at distance while preserving the tree's profile in mips.
    coverage = bark[:,:,3]
    density = sum(np.roll(coverage,(i,j),(0,1)) for i in range(-3,4) for j in range(-3,4))/49
    bark[:,:,2] = density
    bark[:,:,3] = np.maximum(coverage, density*.79)
    return bark


def lime():
    # 3.2 m repeat. Wind-driven streaks creep down through limewash.
    # Recessed laths show through the lifted edges of the render.
    rng = np.random.default_rng(453)
    y,x = np.mgrid[:1024,:1024].astype(np.float32)/1024
    def noise(w,h):
        lut = rng.uniform(-1,1,(h,w)).astype(np.float32)
        u,v = x*w,y*h
        i,j = u.astype(int),v.astype(int)
        f,g = u-i,v-j
        f,g = f*f*(3-2*f),g*g*(3-2*g)
        def row(k):
            return (1-f)*lut[k%h,i%w]+f*lut[k%h,(i+1)%w]
        return row(j)*(1-g)+row(j+1)*g
    fine = noise(485,538)
    grit = noise(128,179)*.55+fine*.45
    ridges = noise(17,21)+.4*noise(52,48)+grit*.32
    streak = noise(36,5)+.45*noise(172,10)
    decay = noise(4,4)*.69+ridges*.47+grit*.22+.24*streak
    edge = np.clip((decay-.59)*13,0,1)
    cracks = np.exp(-np.abs(noise(8,9)+ridges*.13+.02*fine)*88)*np.clip(decay+.34,0,1)
    seams = np.abs(((y*39+.16*noise(6,9)+.025*grit) % 1)-.5)
    reveal = np.clip((seams-.35)*11,0,1)
    height = .77*ridges+.65*grit-.8*cracks-2.4*edge-1.1*edge*reveal
    tone = .63+.12*grit+.066*fine+.09*ridges-.20*cracks-.055*streak-.2*edge-.22*edge*reveal
    def slope(a):
        return .5+.21*(np.roll(height,1,a)-np.roll(height,-1,a))
    return np.stack((slope(1),slope(0),tone,.38+.42*decay),axis=2)


write("T_Limewash",lime())
write("T_SilverFir",np.concatenate([fir(8,214),fir(17,157)],axis=1))
