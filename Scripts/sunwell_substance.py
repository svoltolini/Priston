"""Write a local, editable Designer graph and render three seamless relief fields.

Usage: python3 Scripts/sunwell_substance.py OUTPUT DESIGNER_BIN
The output directory is expendable. Archive the graph separately after editing.
"""
from pathlib import Path
import subprocess as sp
import sys
from xml.etree.ElementTree import Element, SubElement, ElementTree

out,designer=[Path(p).resolve() for p in sys.argv[1:3]]
out.mkdir(exist_ok=True,parents=True)
def el(owner,name,value=None):
    return SubElement(owner,name,{} if value is None else {"v": str(value)})

package=Element("package")
el(package,"identifier","SunwellSurface")
for item in ("formatVersion","updaterVersion"): el(package,item,"1.1.0.202502")
el(package,"fileUID","{51e7f6e2-9f98-4e79-b534-e7efb49f14eb}")
el(package,"versionUID",0)
deps=el(package,"dependencies")
graph=el(el(package,"content"),"graph")
el(graph,"identifier","Quarry")
el(graph,"uid",100)
outputs=el(graph,"graphOutputs")
nodes=el(graph,"compNodes")
for idx,(name,noise,scale) in enumerate([("Lichen","perlin_noise",9),("Scale","clouds_2",34),("Oxide","bnw_spots_1",77)]):
    uid=1000+100*idx
    ref=el(deps,"dependency")
    el(ref,"filename",f"sbs://noise_{noise}.sbs")
    el(ref,"uid",uid)
    el(ref,"type","package")
    el(ref,"fileUID",0)
    el(ref,"versionUID",0)
    port=el(outputs,"graphoutput")
    el(port,"identifier",name)
    el(port,"uid",uid+1)
    el(port,"channels",2)
    node=el(nodes,"compNode")
    el(node,"uid",uid+2)
    el(el(node,"GUILayout"),"gpos",f"0 {idx*176} 0")
    sock=el(el(node,"compOutputs"),"compOutput")
    el(sock,"uid",uid+3)
    el(sock,"comptype",2)
    inst=el(el(node,"compImplementation"),"compInstance")
    el(inst,"path",f"pkg:///{noise}?dependency={uid}")
    prm=el(el(inst,"parameters"),"parameter")
    el(prm,"name","scale")
    el(prm,"relativeTo",0)
    el(el(prm,"paramValue"),"constantValueInt1",scale)
    bridge=el(el(inst,"outputBridgings"),"outputBridging")
    el(bridge,"uid",uid+3)
    el(bridge,"identifier","output")
    target=el(nodes,"compNode")
    el(target,"uid",uid+4)
    pin=el(el(target,"connections"),"connection")
    el(pin,"identifier","inputNodeOutput")
    el(pin,"connRef",uid+2)
    el(pin,"connRefOutput",uid+3)
    el(el(target,"GUILayout"),"gpos",f"320 {idx*176} 0")
    el(el(el(target,"compImplementation"),"compOutputBridge"),"output",uid+1)
base=el(el(graph,"baseParameters"),"parameter")
el(base,"name","outputsize")
el(base,"relativeTo",0)
el(el(base,"paramValue"),"constantValueInt2","10 10")
roots=el(el(graph,"root"),"rootOutputs")
for uid in (1001,1101,1201):
    root=el(roots,"rootOutput")
    el(root,"output",uid)
    el(root,"format",0)
    el(root,"usertag","")
path=out/"SunwellSurface.sbs"
ElementTree(package).write(path,encoding="UTF-8",xml_declaration=True)
sp.run([designer/"sbscooker","--alias","sbs://"+str(designer.parent/"Resources/packages"),path],cwd=out,check=True)
sp.run([designer/"sbsrender","render","--engine","neon","--cpu-count","3","--output-format","png",path.with_suffix(".sbsar")],cwd=out,check=True)
