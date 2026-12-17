"""Make a fresh, editable Substance Designer graph from Windbell's XML graph helpers."""
from pathlib import Path
from xml.etree import ElementTree as ET
import runpy
import os

# Run only in a new authoring directory. Preserve all shipped source maps.
out=Path("Spindrift.sbs")
if out.exists(): raise FileExistsError(out)
here=Path.cwd()
tmp=here/"template"
tmp.mkdir()
try:
    os.chdir(tmp)
    w=runpy.run_path(str(Path(__file__).resolve().parent/"Windbell"/"weaves.py"))
finally:
    os.chdir(here)
for key in ("deps","outputs","nodes","final"):
    w[key].clear()
w["g"].find("identifier").set("v","Spindrift")
w["root"].find("identifier").set("v","Priston spray and smoke")
w["root"].find("fileUID").set("v","{"+str(w["uuid5"](w["NAMESPACE_URL"],"Priston/Sunwell/Spindrift"))+"}")
w["base"].find(".//constantValueInt2").set("v","9 9")
field=w["field"]
field(16,"Mist","noise_perlin_noise_v2","perlin_noise","output",dict(scale=7,disorder=.63))
field(256,"Crests","anisotropic_noise","anisotropic_noise","Anisotropic_Noise",dict(X_Amount=65,Y_Amount=10,Smoothness=.49))
field(496,"Froth","cells_2","cells_2","Cells_2",dict(Distance=9,Disorder=.71))
field(736,"Curls","noise_bnw_spots_1","bnw_spots_1","output",dict(scale=2,roughness=.63))
ET.indent(w["root"])
ET.ElementTree(w["root"]).write(out,encoding="UTF-8",xml_declaration=True)
