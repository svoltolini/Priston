"""Windbell's material sources. Author a fresh Substance graph with local basis functions."""
from pathlib import Path
from xml.etree import ElementTree as ET
from uuid import uuid5,NAMESPACE_URL
import itertools
uid=itertools.count(122485130)
def node(p,name,**kw):return ET.SubElement(p,name,kw)
def val(p,k,v): return node(p,k,v=str(v))
root=ET.Element('package')
for k,v in dict(identifier='Windbell Surfaces',formatVersion='1.1.0.202601',updaterVersion='1.1.0.202601',fileUID='{'+str(uuid5(NAMESPACE_URL,'Priston/Windbell/LongGrain'))+'}',versionUID=0).items(): val(root,k,v)
deps=node(root,'dependencies'); g=node(node(root,'content'),'graph')
val(g,'identifier','Bellwood');val(g,'uid',next(uid)); outputs=node(g,'graphOutputs'); nodes=node(g,'compNodes')
base=node(g,'baseParameters'); final=node(node(g,'root'),'rootOutputs')
def param(p,name,t,value):
 a=node(p,'parameter');val(a,'name',name);val(a,'relativeTo',0);val(node(a,'paramValue'),'constantValue'+t,value)
param(base,'outputsize','Int2','10 10')
def field(y,n,pkg,graph,output,params):
 dep=next(uid);src=next(uid);port=next(uid);sink=next(uid)
 d=node(deps,'dependency');val(d,'filename','sbs://'+pkg+'.sbs');val(d,'uid',dep);val(d,'type','package');val(d,'fileUID',0);val(d,'versionUID',0)
 o=node(outputs,'graphoutput');val(o,'identifier',n);val(o,'uid',sink);val(o,'channels',2)
 c=node(nodes,'compNode');val(c,'uid',src);val(node(c,'GUILayout'),'gpos',f'32 {y} 0')
 m=node(node(c,'compOutputs'),'compOutput');val(m,'uid',port);val(m,'comptype',2)
 i=node(node(c,'compImplementation'),'compInstance');val(i,'path',f'pkg:///{graph}?dependency={dep}')
 p=node(i,'parameters')
 for name,v in params.items():param(p,name,'Int1' if type(v)==int else 'Float1',v)
 bridge=node(node(i,'outputBridgings'),'outputBridging');val(bridge,'uid',port);val(bridge,'identifier',output)
 c=node(nodes,'compNode');val(c,'uid',next(uid));link=node(node(c,'connections'),'connection');val(link,'identifier','inputNodeOutput');val(link,'connRef',src);val(link,'connRefOutput',port)
 val(node(c,'GUILayout'),'gpos',f'368 {y} 0')
 val(node(node(c,'compImplementation'),'compOutputBridge'),'output',sink)
 f=node(final,'rootOutput');val(f,'output',sink);val(f,'format',0);val(f,'usertag','')
field(32,'SplitOak','anisotropic_noise','anisotropic_noise','Anisotropic_Noise',dict(X_Amount=8,Y_Amount=176,Smoothness=.29))
field(272,'Oxide','noise_bnw_spots_1','bnw_spots_1','output',dict(scale=3,roughness=.57))
field(512,'Scree','cells_2','cells_2','Cells_2',dict(Distance=16,Disorder=.86))
field(752,'Silt','noise_perlin_noise_v2','perlin_noise','output',dict(scale=18,disorder=.35))
if Path("Bellwood.sbs").exists():
    raise FileExistsError("Use a new output directory. Existing Bellwood.sbs preserved.")
ET.indent(root)
ET.ElementTree(root).write("Bellwood.sbs",encoding="UTF-8",xml_declaration=True)
