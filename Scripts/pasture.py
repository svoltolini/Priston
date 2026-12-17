"""Original ground shader for the vale. Shares only the project's own channel-packed sett texture."""
from pathlib import Path
import sys

import unreal as ue

sys.path.insert(0, str(Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())) / "Scripts"))
from weather_art import Surface, drops

assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
if assets.does_asset_exist("/Game/Vale/M_Pasture"):
    raise RuntimeError("Existing pasture material preserved")
material = ue.AssetToolsHelpers.get_asset_tools().create_asset(
    "M_Pasture", "/Game/Vale", ue.Material, ue.MaterialFactoryNew())
surface = Surface(material, assets.load_asset("/Game/Art/T_Sett"))
surface.output("BASE_COLOR", 3, "Coord Atlas Pigment Weather Season WinterState", """
// Rotate and distort the short grass independently of the larger wet patches.
float2 p=Coord;
float2 a=float2(.79*p.x+.61*p.y,.79*p.y-.61*p.x);
float4 low=Texture2DSample(Atlas,AtlasSampler,p*.00033);
float4 med=Texture2DSample(Atlas,AtlasSampler,a*.00143+low.rg*.34);
float4 grain=Texture2DSample(Atlas,AtlasSampler,p.yx*.0067+.49*med.rg);
float4 blade=Texture2DSample(Atlas,AtlasSampler,a*float2(.023,.039)+grain.rg*.66);
float path=abs(p.y+19*sin(p.x*.0021)+6*sin(p.x*.012));
float soil=smoothstep(-.042,.06,Pigment.r-Pigment.g+.14*(grain.a-.5));
float track=1.-smoothstep(8.,24.,abs(path-103.));
float3 turf=Pigment.rgb*float3(.87,.96,.83);
float3 herbs=lerp(float3(.68,.84,.62),float3(1.26,1.15,.94),saturate(low.a*.62+med.b*.54));
turf*=herbs*(.43+.54*grain.b+.41*blade.b+.22*med.a);
turf=lerp(turf,turf*float3(1.38,.82,.6),Season.y*.69);
float3 earth=Pigment.rgb*(.67+.40*grain.b+.27*med.b+.18*blade.b-.23*track);
float snow=smoothstep(.14,.83,WinterState.y+(med.a-.5)*.45+(low.b-.5)*.36-.29*soil);
float3 dry=lerp(turf,earth,soil);
return lerp(dry*(1.-.34*Weather.y),float3(.76,.84,.92)*(.79+.37*grain.b),snow);
""")
surface.output("NORMAL", 3, "Coord Atlas Weather Seconds WinterState", drops+"""
float2 blades=Texture2DSample(Atlas,AtlasSampler,Coord*.023).rg-.5;
float2 detail=Texture2DSample(Atlas,AtlasSampler,Coord.yx*.0059+blades*.28).rg-.5;
return normalize(float3((blades*.51+detail*.72)*(1.-.64*WinterState.y)+.32*strike,1.));
""")
surface.output("ROUGHNESS", 1, "Weather WinterState", """
return lerp(.89,.46,Weather.y*(1.-WinterState.y));
""")
surface.finish()
ue.log("PRISTON_PASTURE_SAVED")
