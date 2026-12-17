"""Reduce user-supplied static Tripo GLBs, keeping UV seams and embedded base colour.
Run in a tools-only environment with numpy and meshoptimizer. See WINDBELL_VALE.md.
"""
import ctypes
import hashlib
import json
from pathlib import Path
import struct
import sys

import meshoptimizer as opt
import numpy as np

# This Python binding omits the signature for simplifyWithAttributes.
# Set the native size and float argument types explicitly on Apple Silicon.
from meshoptimizer.simplifier import lib
ptr, size = ctypes.c_void_p, ctypes.c_size_t
lib.meshopt_simplifyWithAttributes.argtypes = [ptr,ptr,size,ptr,size,size,ptr,size,ptr,size,ptr,size,ctypes.c_float,ctypes.c_uint,ptr]
lib.meshopt_simplifyWithAttributes.restype = size

sources = ['goblin character 3d model', 'fantasy goblin 3d model-2', 'fantasy goblin 3d model',
           'orc warrior 3d model', 'tribal mask creature 3d model', 'dragon 3d model',
           'lizard adventurer 3d model', 'fantasy dragon 3d model', 'goblin 3d model']


def reduce_glb(folder, out, i):
    path = folder/(sources[i-1]+'.glb')
    data = path.read_bytes()
    magic, version, total, offset = struct.unpack_from('<4sIII', data)
    assert magic == b'glTF' and version == 2 and total == len(data)
    doc = json.loads(data[20:20+offset])
    assert len(doc['meshes']) == 1 and len(doc['nodes']) == 1 and not doc.get('skins')
    assert not {'matrix','translation','rotation','scale'}.intersection(doc['nodes'][0])
    batch, = doc['meshes'][0]['primitives']
    def view(no):
        block = doc['bufferViews'][no]
        start = 28 + offset + block.get('byteOffset',0)
        assert 'byteStride' not in block and block['buffer']==0
        return memoryview(data)[start:start+block['byteLength']]
    def read(no, width):
        entry = doc['accessors'][no]
        assert not entry.get('byteOffset')
        return np.frombuffer(view(entry['bufferView']),{5126:'<f4',5125:'<u4'}[entry['componentType']]).reshape(-1,width)
    xyz = read(batch['attributes']['POSITION'],3)
    normal = read(batch['attributes']['NORMAL'],3)
    uv = read(batch['attributes']['TEXCOORD_0'],2)
    triangles = read(batch['indices'],3).ravel()
    reduced = np.empty_like(triangles)
    attributes = np.column_stack((uv,normal))
    weights = np.array([.18,.18,.012,.012,.012],dtype='f')
    goal = 39000 if i in (6,8) else 26000
    count = opt.simplify_with_attributes(reduced,triangles,xyz,attributes,weights,target_index_count=goal*3,
                                         target_error=.1,options=opt.SIMPLIFY_PRUNE)
    keep, remap = np.unique(reduced[:count],return_inverse=True)
    assert count >= goal*2 and np.all(np.isfinite(xyz[keep]))
    out.mkdir(exist_ok=True,parents=True)
    np.savez(out/f'{i}.npz',points=xyz[keep],uv=uv[keep],normals=normal[keep],faces=remap.reshape(-1,3))
    idx = doc['materials'][0]['pbrMetallicRoughness']['baseColorTexture']['index']
    image = doc['images'][doc['textures'][idx]['source']]
    assert image['mimeType']=='image/jpeg'
    (out/f'{i}.jpg').write_bytes(view(image['bufferView']))
    print(i, path.name, hashlib.sha256(data).hexdigest(), len(triangles)//3, count//3,len(keep),flush=True)


if __name__ == '__main__':
    for number in range(1,10):
        reduce_glb(Path(sys.argv[1]), Path(sys.argv[2]), number)
