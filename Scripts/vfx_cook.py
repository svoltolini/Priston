"""Check an actual Mac stage against its cooked asset registry. Write immutable evidence to stdout."""
from pathlib import Path
import hashlib,json,subprocess,sys
root=Path(__file__).resolve().parents[1]
app=root/'Builds/Mac/Priston.app'
log=Path(sys.argv[1]).read_text(errors='replace')
assert 'BUILD SUCCESSFUL' in log and 'Success - 0 error(s)' in log
for problem in ('Failed to compile Material','LogShaderCompilers: Error','Default Material will be used','LogCook: Error'):
    assert problem.lower() not in log.lower(),problem
subprocess.run(['codesign','--verify','--deep','--strict',app],check=True)
subprocess.run(['lipo','-verify_arch','arm64',app/'Contents/MacOS/Priston'],check=True)
paks=app/'Contents/UE/Priston/Content/Paks'
reg=(root/'Saved/Cooked/Mac/Priston/AssetRegistry.bin').read_bytes()
toc=(paks/'Priston-Mac.utoc').read_bytes()
def digest(path):
    h=hashlib.sha256()
    with path.open('rb') as f:
        for b in iter(lambda:f.read(4*1024*1024),b''):h.update(b)
    return h.hexdigest()
manifest={}
for d,names in (('Art','M_River M_Spray M_Sky M_Rain M_Snow M_Cobbles M_Starwater T_Spindrift'),('Vale/Scenery','M_Cinder M_Spate M_Headland')):
    for k in names.split():
        key=f'/Game/{d}/{k}'
        p=root/'Content'/d/(k+'.uasset')
        assert key.encode() in reg and (k+'.uasset').encode() in toc,key
        assert not p.read_bytes().startswith(b'version https://git-lfs')
        manifest[key]=dict(sha256=digest(p),inRegistry=True,inIoStore=True,compiled=key+'.'+k+' in METAL_' in log)
for f in ('Priston-Mac.utoc','Priston-Mac.ucas','Priston-Mac.pak'):
    assert (paks/f).stat().st_size
    manifest[f]=dict(bytes=(paks/f).stat().st_size,sha256=digest(paks/f))
manifest['game']=digest(app/'Contents/MacOS/Priston')
print(json.dumps(manifest,indent=2))
