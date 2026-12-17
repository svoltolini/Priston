"""One-way import of new Windbell art. Skips existing assets. Never opens a project level."""
from pathlib import Path
import unreal as ue
import sys

sys.path.insert(0, str(Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())) / "Scripts"))
from weather_art import Surface, drops

TOOLS = ue.AssetToolsHelpers.get_asset_tools()
ASSETS = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
def craft_texture(name):
    path = "/Game/Vale/Scenery/" + name
    if not ASSETS.does_asset_exist(path):
        folder = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir())) / "Windbell"
        task = ue.AssetImportTask()
        task.set_editor_property("automated", True)
        task.set_editor_property("filename", str(folder / (name + ".tga")))
        task.set_editor_property("destination_path", "/Game/Vale/Scenery")
        task.set_editor_property("destination_name", name)
        task.set_editor_property("factory", ue.TextureFactory())
        TOOLS.import_asset_tasks([task])
        texture = ASSETS.load_asset(path)
        assert isinstance(texture, ue.Texture2D), name
        texture.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_MASKS)
        texture.set_editor_property("srgb", False)
        assert ASSETS.save_loaded_asset(texture, False)
    return ASSETS.load_asset(path)
def import_model(name, folder, source="Windbell"):
    fbx = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir())) / source / (name+".fbx")
    assert fbx.is_file(), fbx
    options = ue.FbxImportUI()
    options.set_editor_property("automated_import_should_detect_type", False)
    options.set_editor_property("mesh_type_to_import", ue.FBXImportType.FBXIT_STATIC_MESH)
    options.set_editor_property("import_materials", False)
    options.set_editor_property("import_textures", False)
    data = options.get_editor_property("static_mesh_import_data")
    data.set_editor_property("combine_meshes", True)
    data.set_editor_property("auto_generate_collision", False)
    data.set_editor_property("generate_lightmap_u_vs", False)
    data.set_editor_property("normal_import_method", ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    data.set_editor_property("vertex_color_import_option", ue.VertexColorImportOption.REPLACE)
    task = ue.AssetImportTask()
    task.set_editor_property("automated", True)
    task.set_editor_property("filename", str(fbx))
    task.set_editor_property("destination_path", folder)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("options", options)
    task.set_editor_property("factory", ue.FbxFactory())
    TOOLS.import_asset_tasks([task])
    meshes = [o for o in task.get_objects() if isinstance(o, ue.StaticMesh)]
    assert len(meshes) == 1, meshes
    return meshes[0]

folder="/Game/Vale/Scenery"

def joinery(g):
    g.output("BASE_COLOR",3,"Coord Pigment Atlas Position SurfaceNormal Weather WinterState", """
float wood=1-step(1.,Coord.x);
float bronze=1-step(.5,abs(Coord.x-2.5));
float4 pat=Texture2DSample(Atlas,AtlasSampler,Coord*float2(1.2,1.8));
float4 dust=Texture2DSample(Atlas,AtlasSampler,Coord*4.1+pat.aa*.13);
float3 c=Pigment.rgb;
float scale=wood*(pat.r-.5)*.62+(dust.g-.5)*.32+(pat.a-.5)*.33;
c*=1+scale;
float oxide=smoothstep(.54,.83,pat.g+.4*(dust.a-.5));
c=lerp(c,float3(.048,.245,.171),oxide*bronze*.74);
float2 edge=abs(Position.xy-float2(24420,735))/float2(350.,300.);
float openSky=max(step(285.,Position.z),smoothstep(.78,1.01,max(edge.x,edge.y)));
float drift=openSky*saturate((SurfaceNormal.z-.32)*2)*smoothstep(.18,.77,WinterState.y+.39*(pat.b-.5));
return lerp(c*(1-.26*Weather.y*openSky),float3(.74,.83,.92)*(.85+pat.g*.34),drift);
""")
    g.output("ROUGHNESS",1,"Coord Atlas Weather WinterState", """
float brass=1-step(.5,abs(Coord.x-2.5));
float speck=Texture2DSample(Atlas,AtlasSampler,Coord*3.1).g;
return max(.27,.73+(speck-.5)*.35-.34*brass-.21*Weather.y+.14*WinterState.y);
""")
    g.output("METALLIC",1,"Coord WinterState", """
return (1-step(.5,abs(Coord.x-2.5)))*.54*(1-.73*WinterState.y);
""")
    g.output("EMISSIVE_COLOR",3,"Pigment LightState", """
return Pigment.rgb*lerp(278.,1160.,LightState.x);
""")

def grassland(g):
    # Interpolate distances across the existing navigable grid. Detail runs in centimetres.
    wear="""
float2 p=Position.xy;
float4 wide=Texture2DSample(Atlas,AtlasSampler,p*.00037);
float2 a=float2(.79*p.x+.61*p.y,.79*p.y-.61*p.x);
float4 patch=Texture2DSample(Atlas,AtlasSampler,a*.0021+wide.ga*.25);
float4 grit=Texture2DSample(Atlas,AtlasSampler,p*.0087+patch.ag*.25);
float edge=(grit.g-.5)*62+(patch.a-.5)*164+(wide.a-.5)*183;
float bend=29*sin(p.x*.0017)+16*sin(p.x*.004);
float path=length(float2(p.x-clamp(p.x,-13600.,24500.),p.y+bend));
float fork=1.-smoothstep(0.,640.,abs(p.x+13600.));
float road=1-smoothstep(171.,314.,path+edge-91*fork);
float trail=1-smoothstep(45.,188.,Coord.x+.64*edge);
float apron=length((p-float2(24420,735))*float2(.87,1.));
float stop=1.-smoothstep(293.,486.,apron+edge*.5);
stop=max(stop,1.-smoothstep(220.,430.,length((p-float2(23810,-618))*float2(.68,1.))+.5*edge));
float camp=min(length(p-float2(23100,-685)),min(length(p-float2(-3470,680)),length(p-float2(-12800,-720))));
stop=max(stop,1.-smoothstep(163.,386.,camp+edge*.55));
float wear=max(stop,max(road,trail*.67));
"""
    g.output("BASE_COLOR",3,"Coord Position Atlas Pigment Weather Season WinterState",wear+"""
float4 fibre=Texture2DSample(Atlas,AtlasSampler,a*.026+grit.ga*.19);
float shade=.78+.31*wide.g+.47*(patch.a-.5)+.58*(grit.g-.5)+.23*(fibre.b-.5);
float3 turf=Pigment.rgb*shade;
turf=lerp(turf,turf*float3(1.48,.87,.61),Season.y*.82);
float2 x=float2(path,abs(p.y+bend+19*sin(p.x*.00045)));
float rut=1.-smoothstep(8.,28.,abs(x.y-99.+11*(patch.a-.5)+4*sin(p.x*.026)));
float grain=.75+.37*grit.g+.32*(grit.a-.5)+.18*(fibre.b-.5)+.35*(patch.g-.5);
float3 dirt=lerp(float3(.25,.156,.078),float3(.63,.409,.19),.45*wide.a+.55*road);
dirt*=grain*(1-rut*road*(.28+.22*Weather.y))*(.44+.56*smoothstep(114.,187.,camp));
float3 dry=lerp(turf,dirt,wear);
float2 eaves=abs(p-float2(24420.,735.))/float2(350.,300.);
float outside=smoothstep(.52,1.08,max(eaves.x,eaves.y)+edge*.0009);
float cover=outside*smoothstep(112.,212.,camp);
float snow=cover*smoothstep(.14,.83,WinterState.y+(patch.a-.5)*.48+(wide.g-.5)*.35-.40*wear-.14*rut*road);
return lerp(dry*(1.-(.31+.17*wear)*Weather.y*outside),float3(.76,.84,.92)*(.86+.27*grit.g),snow);
""")
    g.output("NORMAL",3,"Coord Position Atlas Seconds Weather WinterState",drops.replace('Coord','Position.xy')+"""
float2 surface=Texture2DSample(Atlas,AtlasSampler,Position.xy*.015).ag-.5;
float2 eaves=abs(Position.xy-float2(24420.,735.))/float2(350.,300.);
return normalize(float3(surface*(.59-.30*WinterState.y)+strike*.41*smoothstep(.71,1.07,max(eaves.x,eaves.y)),1.));
""")
    g.output("ROUGHNESS",1,"Position Weather Atlas WinterState","""
float pools=smoothstep(.48,.72,Texture2DSample(Atlas,AtlasSampler,Position.xy*.003).a);
float2 eaves=abs(Position.xy-float2(24420.,735.))/float2(350.,300.);
return lerp(.91,.63-pools*.32,Weather.y*(1.-WinterState.y)*smoothstep(.64,1.,max(eaves.x,eaves.y)));
""")
    g.output("EMISSIVE_COLOR",3,"Coord Position LightState Weather WinterState","""
float road=1.-smoothstep(170.,289.,length(float2(Position.x-clamp(Position.x,-13600.,24500.),Position.y)));
float moon=(1-LightState.x)*(.79+.56*Weather.y)*(1.-.61*WinterState.y);
return moon*float3(181.,158.,133.)*max(road,.67*(1.-smoothstep(0.,161.,Coord.x)));
""")


def brook(g):
    # Red stores cross-stream depth. Green marks the lee of real boulders and piers.
    flow="""
float2 p=Coord;
float speed=lerp(1.,.63,Pigment.r);
// Shear in local bank coordinates. Avoid an accumulating time offset.
p.y+=27.*(1.-speed)*sin(.014*p.y-Seconds*1.9)+16.*Pigment.g;
p.x+=11.*Pigment.g*sin(.026*p.y-Seconds*2.6);
float4 tide=Texture2DSample(Atlas,AtlasSampler,p*.0018+float2(.015,-.094)*Seconds);
float4 a=Texture2DSample(Atlas,AtlasSampler,p*float2(.003,.0058)+tide.ga*.31+float2(.03,-.21)*Seconds);
float4 b=Texture2DSample(Atlas,AtlasSampler,p.yx*.0065+float2(-.17,-.063)*Seconds);
float2 slope=(a.ga-.5)*.23+(b.ag-.5)*.13+(tide.ag-.5)*.21;
float shallow=smoothstep(.39,.95,Pigment.r+.20*(tide.a-.5));
float wash=smoothstep(.37,.95,Pigment.g+.24*sin(p.y*.103-Seconds*3.4+4.*a.g)+.41*(b.a-.5));
"""
    g.output("NORMAL",3,"Coord Pigment Seconds Atlas Weather",flow+drops+"""
return normalize(float3(slope*(1+wash*.77+Weather.z*.29)+strike*.68,1.));
""")
    g.output("BASE_COLOR",3,"Coord Pigment Seconds Atlas Season",flow+"""
float3 tint=lerp(float3(.014,.13,.162),float3(.13,.324,.238),shallow);
tint=lerp(tint,float3(.24,.22,.118),shallow*shallow*(.58+.66*(a.b-.5)));
float sun=smoothstep(.68,.98,a.a+.17*b.b);
float3 c=tint*(.74+.37*b.g+.31*tide.a+sun*.38);
return lerp(c*lerp(float3(1,1,1),float3(.94,1.08,1.38),Season.z),float3(.67,.79,.73),wash*.61);
""")
    g.output("EMISSIVE_COLOR",3,"Coord Pigment Seconds Eye Weather LightState Atlas",flow+"""
float3 n=normalize(float3(slope,1));
float spec=pow(1-saturate(dot(n,Eye)),3.);
float sparkle=smoothstep(.78,.94,.63*a.g+.37*b.a);
float3 sky=lerp(float3(89,182,287),float3(4800,7810,10720),LightState.x);
sky=lerp(sky,float3(8970,3750,2040),LightState.y);
float dy=min(abs(p.y),min(abs(p.y+9600.),abs(p.y-9800.)));
float shade=lerp(.14,1.,smoothstep(235.,620.,dy+slope.x*132));
return sky*shade*(.46*spec+.48*sparkle+.103+.16*wash)*(1-.54*Weather.x)*(1.-.71*shallow);
""")
    g.output("ROUGHNESS",1,"Weather","return .177+.069*Weather.x;")
    g.output("SPECULAR",1,"Weather","return .39;")

def flame(g):
    g.mat.set_editor_property("shading_model",ue.MaterialShadingModel.MSM_UNLIT)
    g.mat.set_editor_property("blend_mode",ue.BlendMode.BLEND_TRANSLUCENT)
    g.output("EMISSIVE_COLOR",3,"Pigment LightState Weather","""
float warmth=saturate(Pigment.g*1.94);
float3 c=lerp(float3(1,.066,.004),float3(1.,.54,.062),warmth);
return c*lerp(33800.,63200.,LightState.x)*(.48+.56*Pigment.r)*(1-.18*Weather.x);
""")
    g.output("OPACITY",1,"Eye SurfaceNormal Pigment","""
float facing=saturate(abs(dot(Eye,SurfaceNormal)));
return smoothstep(.034,.58,Pigment.r)*(.09+.51*smoothstep(.04,.84,facing));
""")

def build():
    mask=craft_texture("T_Bellwood")
    for key,paint in materials.items():
        if ASSETS.does_asset_exist(folder+"/"+key):continue
        mat=TOOLS.create_asset(key,folder,ue.Material,ue.MaterialFactoryNew())
        s=Surface(mat,mask)
        paint(s)
        s.finish()
    editor=ue.get_editor_subsystem(ue.StaticMeshEditorSubsystem)
    for key in models:
        name="SM_"+key
        if ASSETS.does_asset_exist(folder+"/"+name):continue
        mesh=import_model(name,folder)
        for i in (1,2):
            lod=import_model(name+"_LOD"+str(i),"/Game/Vale/Working")
            assert editor.set_lod_from_static_mesh(mesh,i,lod,0,True)==i
        assert editor.set_lod_screen_sizes(mesh,[1.,.28,.094])
        assert editor.get_lod_count(mesh)==3
        mesh.set_material(0,ASSETS.load_asset(folder+"/M_Joinery"))
        assert ASSETS.save_loaded_asset(mesh,False)
        ue.log("VALE_MESH "+key+" "+str(mesh.get_bounds().box_extent)+" "+str(mesh.get_bounds().origin))
    ue.log("VALE_ART_COMPLETE")

materials={"M_Joinery":joinery,"M_Headland":grassland,"M_Spate":brook,"M_Cinder":flame}
models=["Refuge","Waybell","Haycart","Cartspan","Hazelspan","Rushspan","PaleFork","GreatBell"]
if __name__=="__main__":
    build()
