"""Small rest-space edits, preserving texels, hard edges and the 21 original controls."""
import bmesh
import numpy as np


def close_slivers(bm):
    rim = [e for e in bm.edges if e.is_boundary and all(v.co.z>1.25 and abs(v.co.x)<.28 for v in e.verts)]
    uv = bm.loops.layers.uv.active
    # Copy a neighbouring texel on one UV island. Never stretch a new triangle across atlas islands.
    fills = bmesh.ops.holes_fill(bm,edges=rim,sides=10)['faces']
    drop = [f for f in fills if f.calc_perimeter()>.058 or f.calc_area()>.00014]
    patch = set(fills)-set(drop)
    for f in fills:
        if f not in patch:
            continue
        borders = [a for e in f.edges for a in e.link_faces if a not in patch and a.calc_area()>1.e-9]
        if not borders:
            drop.append(f)
            continue
        neighbour=max(borders,key=lambda a:a.calc_area())
        sample=sum((l[uv].uv.copy() for l in neighbour.loops),neighbour.loops[0][uv].uv.copy()*0)/len(neighbour.loops)
        f.smooth=True
        f.material_index=neighbour.material_index
        for i,loop in enumerate(f.loops):
            loop[uv].uv=sample.lerp(neighbour.loops[i%len(neighbour.loops)][uv].uv,.05)
    if drop:
        bmesh.ops.delete(bm,geom=drop,context='FACES_ONLY')
    faces = [f for f in fills if f.is_valid and len(f.verts)>3]
    if faces:
        bmesh.ops.triangulate(bm,faces=faces)
    print('PLAYER_PATCH',len(fills)-len(drop))


def join_open_edges(hero, mesh):
    # The dense source reductions left paired open edges on cheeks and collars.
    # Limit the join to exposed boundaries above the chest. Keep the separate
    # UVs on the loops. Exclude the already continuous Sunwell and Archer faces.
    if hero in ('SunwellMage','Archer'):
        return
    bm = bmesh.new()
    try:
        bm.from_mesh(mesh)
        area = [v for v in bm.verts if v.is_boundary and v.co.z>1.23 and abs(v.co.x)<.30]
        before = len(area)
        distance = {'Orc':.0041,'Cleric':.0032}.get(hero,.00285)
        bmesh.ops.remove_doubles(bm,verts=area,dist=distance)
        close_slivers(bm)
        after = sum(v.is_boundary and v.co.z>1.23 and abs(v.co.x)<.30 for v in bm.verts)
        assert 0 < after < before,(hero,before,after)
        print('PLAYER_BOUNDARY',hero,before,after)
        bm.to_mesh(mesh)
        mesh.update()
    finally:
        bm.free()



def finish_skin(hero,rig,body):
    mesh = body.data
    join_open_edges(hero,mesh)
    count = len(mesh.vertices)
    coords = np.zeros(count*3,dtype=np.float32)
    mesh.vertices.foreach_get('co',coords)
    p,idx = np.unique(coords.reshape(-1,3),axis=0,return_inverse=True)
    idx = idx.ravel()
    groups = list(body.vertex_groups)
    names = [g.name for g in groups]
    def w(name):
        return weights[:,names.index(name)]
    def ramp(x):
        u = np.clip(x,0,1)
        return u*u*(3-2*u)
    def joint(name):
        return np.array(rig.data.bones[name].head_local)
    # Accumulate on the welded cage. Split UVs and normals get identical edits.
    weights = np.zeros((len(p),len(groups)))
    for v,k in zip(mesh.vertices,idx):
        for g in v.groups:
            weights[k,g.group] += g.weight
    weights /= np.maximum(1.e-7,weights.sum(axis=1,keepdims=True))
    assert weights.sum(axis=1).min()>.99
    edges = np.zeros(2*len(mesh.edges),dtype=np.int32)
    mesh.edges.foreach_get('vertices',edges)
    edges = np.unique(np.sort(idx[edges.reshape(-1,2)],axis=1),axis=0)
    a,b = np.concatenate([edges,edges[:,::-1]]).T
    degree = np.maximum(1,np.bincount(a,minlength=len(p)))
    def mean(data):
        return np.array([np.bincount(a,weights=c[b],minlength=len(p))/degree for c in data.T]).T
    x,y,z = p.T
    fingers = np.zeros(len(p))
    for side in ('l','r'):
        wrist = joint('hand_'+side)
        distance = np.linalg.norm(p-wrist,axis=1)
        hand = w('hand_'+side)
        fingers += ramp((.144-distance)/.066)*hand
        # Keep existing rigid props. Sharpen the falloff away from flexion creases.
        for name in ('hand_','foot_'):
            field = w(name+side)
            field[:] *= 1+.72*ramp((field-.42)/.54)
    w('head')[:] *= 1+.56*ramp((w('head')-.56)/.34)
    weights /= weights.sum(axis=1,keepdims=True)
    blur = np.clip((1-weights.max(axis=1))*1.4,0,.57)
    for _ in range(2):
        weights += (mean(weights)-weights)*blur[:,None]
    # Remove fine triangulation ridges in the cheeks, palms and wrist. Keep the eye line.
    chin = joint('head')
    face = ramp((z-chin[2])/.065)*ramp((chin[2]+.155-z)/.042)*ramp((chin[1]-y)/.06)*w('head')
    delta = mean(p)-p
    delta = (delta-.72*mean(delta))*(.38*face+.26*fingers)[:,None]
    p += delta*np.minimum(1,.0016/np.maximum(.00001,np.linalg.norm(delta,axis=1)))[:,None]
    # Give boot tops room inside the garment. Vary clearance for the longer hems.
    flare = (.018 if hero in ('Cleric','CourtMage','Archer') else .011)*w('hem')*ramp((.79-z)/.39)
    p[:,0] += flare*np.tanh((x-joint('pelvis')[0])*10)
    p[:,1] += flare*ramp(y*10)
    mesh.vertices.foreach_set('co',p[idx].astype(np.float32).ravel())
    mesh.update()
    best = np.argsort(-weights,axis=1)[:,:4]
    strength = np.take_along_axis(weights,best,axis=1)
    strength[strength<.003] = 0
    strength /= strength.sum(axis=1,keepdims=True)
    assert np.isfinite(strength).all()
    body.vertex_groups.clear()
    groups = [body.vertex_groups.new(name=n) for n in names]
    for i,j in enumerate(idx):
        for k,s in zip(best[j],strength[j]):
            if s:
                groups[k].add([i],float(s),'REPLACE')
    rig['priston_strip'] = 2
    print('PLAYER_SKIN',hero,len(p),int((face>.1).sum()),int((fingers>.1).sum()),int((flare>.001).sum()))
