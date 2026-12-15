"""Rasterise the original Priston compass needle for Unreal's hardware cursor.
64 pixels at 144 dpi is a 32 point image on a Retina display. No artwork input.
"""
from pathlib import Path
import struct
import zlib

OUT = Path(__file__).resolve().parents[1] / "Content/Cursors"
SIZE = 64
AA = 6


def chunk(tag, data):
    return struct.pack(">I", len(data))+tag+data+struct.pack(">I", zlib.crc32(tag+data))


def draw(name, jewel, shade):
    # Keep the active tip at (2,2) points, including the highlight variant.
    ink, bronze, ivory, gold = "28190f", "ac652c", "fff5cc", "edbc62"
    facets = [
        (ink, [(0,0),(26,14),(19,17),(23,28),(13,22),(11,20),(5,30)]),
        (bronze, [(2,3),(6,26),(12,16)]),
        (ivory, [(2,3),(12,16),(22,14)]),
        (ivory, [(3,5),(7,21),(11,15)]),
        (gold, [(3,5),(11,15),(18,14)]),
        ("fffef2", [(3,5),(11,15),(11,17)]),
        (gold, [(12,16),(17,17),(21,25),(14,21)]),
        (ink, [(8,16),(15,12),(20,17),(14,23)]),
        (gold, [(9,16),(15,13),(19,17),(14,22)]),
        (shade, [(10,16),(15,14),(18,17),(14,21)]),
        (jewel, [(10,16),(15,14),(18,17),(14,18)]),
        ("ffffec", [(10,16),(15,14),(13,17)])]
    w = SIZE*AA
    samples = [None]*(w*w)
    for hex_rgb, poly in facets:
        rgb = bytes.fromhex(hex_rgb)
        for j in range(w):
            y = (j+.5)/(2*AA)-2
            crossings = sorted(x0+(y-y0)*(x1-x0)/(y1-y0)
                for (x0,y0),(x1,y1) in zip(poly,poly[1:]+poly[:1])
                if min(y0,y1) <= y < max(y0,y1))
            for start, end in zip(crossings[::2], crossings[1::2]):
                left,right = round((start+2)*2*AA),round((end+2)*2*AA)
                samples[j*w+left:j*w+right] = [rgb]*(right-left)
    rows = bytearray()
    for y in range(0,w,AA):
        rows.append(0)
        for x in range(0,w,AA):
            area = [samples[j*w+i] for j in range(y,y+AA) for i in range(x,x+AA) if samples[j*w+i]]
            if area:
                rows.extend(round(sum(c)/len(c)) for c in zip(*area))
                rows.append(round(255*len(area)/AA**2))
            else:
                rows.extend(bytes(4))
    data = b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack(">IIBBBBB", SIZE,SIZE,8,6,0,0,0))
    data += chunk(b'pHYs',struct.pack(">IIB",5669,5669,1))
    (OUT/(name+'.png')).write_bytes(data+chunk(b'IDAT',zlib.compress(rows,9))+chunk(b'IEND',b''))


if __name__ == '__main__':
    OUT.mkdir(parents=True, exist_ok=True)
    draw("Needle", "24edf2", "117992")
    draw("Amber", "ffe466", "e99124")
