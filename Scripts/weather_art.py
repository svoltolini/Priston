"""Original Sunwell shaders. Game builds contain only cooked Unreal materials."""
import unreal as ue

edit = ue.MaterialEditingLibrary
assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)


class Surface:
    def __init__(self, mat, texture=None):
        self.mat = mat
        self.texture = texture
        self.inputs = {}
        self.count = 0

    def node(self, kind, x, y, **settings):
        n = edit.create_material_expression(self.mat, getattr(ue, "MaterialExpression"+kind), x, y)
        for k, v in settings.items():
            n.set_editor_property(k, v)
        return n

    def source(self, name):
        if name in self.inputs:
            return self.inputs[name]
        y = 200*len(self.inputs)
        types = dict(Coord="TextureCoordinate", Pigment="VertexColor", Seconds="Time",
                     Eye="CameraVectorWS", Position="WorldPosition", CameraPos="CameraPositionWS")
        if name in types:
            node = self.node(types[name], -1370, y)
        elif name == "Atlas":
            node = self.node("TextureObject", -1370, y, texture=self.texture,
                             sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_MASKS)
        else:
            defaults = dict(Weather=(0,0,.42), LightState=(1,0,.7), Bearing=(-.7,-.7,0))
            node = self.node("VectorParameter", -1370, y, parameter_name=name, group="Sky",
                             default_value=ue.LinearColor(*defaults[name],1))
        self.inputs[name] = node
        return node

    def output(self, prop, size, names, code):
        sockets = []
        for name in names.split():
            item = ue.CustomInput()
            item.set_editor_property("input_name", name)
            sockets.append(item)
        fmt = next(getattr(ue.CustomMaterialOutputType, s) for s in dir(ue.CustomMaterialOutputType)
                   if s.upper().endswith("FLOAT"+str(size)))
        n = self.node("Custom", -560, 385*self.count, inputs=sockets, description="Market "+prop,
                      output_type=fmt, code=code)
        self.count += 1
        for name in names.split():
            # The roughness input of the imported craft graph is the texture's
            # alpha output. Its first output would instead be the RGB channels.
            channel = "A" if name=="Grain" else ""
            assert edit.connect_material_expressions(self.source(name), channel, n, name), name
        assert edit.connect_material_property(n, "", getattr(ue.MaterialProperty, "MP_"+prop)), prop

    def finish(self):
        errors = edit.recompile_material(self.mat)
        assert not errors, errors
        assert assets.save_loaded_asset(self.mat, False)
        ue.log("Sunwell material saved "+self.mat.get_name())


# An impact expands once, then fades before the next one is seeded.
drops = """
float2 cell = Coord*.027;
float2 id = floor(cell);
float h = frac(52.982*frac(dot(id,float2(.06711,.00583))));
float t = frac(Seconds*(1.52+h)+h*27);
float2 d = frac(cell)-.5+.18*float2(sin(h*84),cos(h*38));
float r = length(d);
float impact = Weather.x * (1-t) * exp(-abs(r-t*.34)*47);
float2 strike = d/max(.015,r)*impact;
"""


def river(g):
    # The upper and lower fountain pools share the same local coordinate system.
    # The canal is further along X. Its current runs south along the Y axis.
    waves = """
float2 uv = Coord*.0028;
float4 a = Texture2DSample(Atlas,AtlasSampler,uv+float2(.034,-.114)*Seconds);
float4 b = Texture2DSample(Atlas,AtlasSampler,uv.yx*1.83+float2(-.072,.051)*Seconds);
float2 slope = (a.rg-.5)*.45+(b.gr-.5)*.28;
float basin = 1-step(500., Coord.x);
float angle = atan2(Coord.y,Coord.x+.001);
float dir = 0.785398*round(angle/0.785398);
float2 delta = Coord-153*float2(cos(dir),sin(dir));
float radius = length(delta);
float surge = (1-smoothstep(5.,64.,radius))*basin;
float ring = cos(radius*.5-Seconds*9.);
slope += delta / max(1.,radius) * ring * surge*.42;
"""
    g.output("NORMAL",3,"Coord Seconds Weather Atlas",waves+drops+"""
float2 n = slope*(1+Weather.z*.31) + strike*.42;
return normalize(float3(n,1));
""")
    g.output("ROUGHNESS",1,"Weather","return .135+.075*Weather.x;")
    g.output("SPECULAR",1,"Weather","return .43;")
    g.output("BASE_COLOR",3,"Pigment Coord Seconds Atlas",waves+"""
float light = a.b*b.b*2.4 + .5*(a.b+b.b);
float foam = surge * saturate((.19+ring*.14+light)*1.08);
return lerp(Pigment.rgb*(.62+.36*a.a+.38*light),float3(.61,.86,.85),foam);
""")
    g.output("EMISSIVE_COLOR",3,"Coord Seconds Eye Weather LightState Atlas",waves+"""
float3 n = normalize(float3(slope,1));
float edge = pow(1-saturate(dot(n,Eye)),3.);
float glitter = smoothstep(.72,.96,a.b*b.a+.24*b.b);
float ripple = smoothstep(.19,.30,length(slope));
float3 sky = lerp(float3(120,255,470),float3(4800,9600,13400),LightState.x);
sky = lerp(sky,float3(12600,5600,2100),LightState.y);
float bridge = abs(Coord.y-3600.*round(Coord.y/3600.));
float shadow = smoothstep(270.,720.,bridge+slope.y*220.);
float banks = 1.-smoothstep(290.,405.,abs(Coord.x-2450)+slope.x*72.);
float openWater=lerp(.12+.88*shadow*banks,.67,basin);
float3 flecks = sky*(.52*edge+.022+.077*a.a+glitter*.81+ripple*.31);
return flecks*openWater*(1-Weather.x*.44);
""")


def spray(g):
    # Two narrow streams of highlights run at different speeds along each arc.
    g.output("EMISSIVE_COLOR",3,"Coord Seconds Pigment LightState Weather", """
float sheen=.5+.5*sin(41*Coord.y-Seconds*19+sin(24*Coord.x+Seconds*4)*2);
float3 blue=lerp(float3(1150,4400,7000),float3(20800,29500,34000),LightState.x);
return blue*Pigment.rgb*(.77+sheen*.94)*(1-.59*Weather.x);
""")
    g.output("OPACITY",1,"Coord Seconds","return .54+.22*sin(Coord.y*51-Seconds*25+sin(Coord.x*34));")


def cobbles(g):
    stone = """
float4 worn = Texture2DSample(Atlas,AtlasSampler,Coord*.0043);
float4 stain = Texture2DSample(Atlas,AtlasSampler,Coord.yx*.00137);
float pool = Weather.y*smoothstep(.52,.78,stain.a+.19*(worn.a-.5));
"""
    g.output("BASE_COLOR",3,"Coord Atlas Weather Pigment",stone+"""
float moss = smoothstep(.65,.84,stain.a+.13*worn.a);
float3 tint = lerp(Pigment.rgb,Pigment.rgb*float3(.63,.86,.52),.53*moss);
return tint*(worn.b*1.64)*(.81+stain.b*.31)*(1-.39*Weather.y-.21*pool);
""")
    g.output("NORMAL",3,"Coord Seconds Weather Atlas",stone+drops+"""
float2 n=(worn.rg-.5)*(.72-pool*.55)+strike*.45;
return normalize(float3(n,1));
""")
    g.output("ROUGHNESS",1,"Coord Atlas Weather",stone+"""
return lerp(.68+.25*worn.b-.34*Weather.y,.092,pool);
""")
    g.output("EMISSIVE_COLOR",3,"Coord Atlas Weather LightState Eye Seconds",stone+drops+"""
float f = pow(1-saturate(Eye.z),3.);
return lerp(float3(65,134,212),float3(3380,4550,5470),LightState.x)*
       (pool*(.046+f*.66)+impact*.61)*Weather.y;
""")

def sky(g):
    g.output("EMISSIVE_COLOR",3,"Eye Seconds Atlas LightState Weather Bearing", """
float3 look = -Eye.xyz;
float h=saturate(look.z);
float day=LightState.x, gold=LightState.y, rain=Weather.x;
float3 lightDir=normalize(float3(Bearing.xy*cos(LightState.z*1.134),sin(LightState.z*1.134)));
float halo=saturate(dot(look,lightDir));
float2 uv=look.xy/(.24+h)*float2(.29,.47);
uv += float2(-.003,-.001)*Seconds;
float cloud=Texture2DSample(Atlas,AtlasSampler,uv).a*.74+
            Texture2DSample(Atlas,AtlasSampler,uv*3.37+Seconds*.003).a*.26;
float mask=smoothstep(.515-rain*.29,.705-rain*.32,cloud);
float3 horizon=lerp(float3(185,295,682),float3(14900,21200,25300),day);
float3 zenith=lerp(float3(16,45,160),float3(1660,6350,14100),day);
horizon=lerp(horizon,float3(20700,6240,2030)*(.65+.7*halo),gold);
zenith=lerp(zenith,float3(3100,2430,4650),gold);
float3 air=lerp(horizon,zenith,smoothstep(.01,.64,h));
float3 cumulus=lerp(float3(172,225,412),float3(24500,27700,29300),day);
cumulus=lerp(cumulus,float3(22100,8400,3250)*(.41+.73*halo),gold);
float3 storm=lerp(float3(82,131,233),float3(5900,7690,8780),day);
cumulus=lerp(cumulus,storm,rain)*(.27+cloud);
float3 skycolor=lerp(air,cumulus,mask*.89);
skycolor+=float3(1,.68,.39)*(pow(halo,23.)*9100+smoothstep(.99976,.9999,halo)*165000)*(1-.83*mask)*(1-rain);
float2 stars=look.xy/(.3+h)*232;
float star=frac(51.39*frac(dot(floor(stars),float2(.1737,.081))));
skycolor+=smoothstep(.973,1.,star)*(1-smoothstep(.025,.19,length(frac(stars)-.5)))*6500*(1-mask)*(1-day);
return skycolor;
""")


def shower(g):
    # The UV is constant over a drop. Vertex blue stores the taper along it.
    g.output("WORLD_POSITION_OFFSET",3,"Coord Seconds Weather Pigment", """
float age = frac(Seconds*(.52+.19*Coord.x)+Coord.y);
float fall = age*1780;
float gust = .135+.072*Weather.z;
float2 drift = float2(1,.41)*gust*(fall-1660+Pigment.b*42);
return float3(drift, -fall);
""")
    g.output("EMISSIVE_COLOR",3,"LightState Pigment", """
return lerp(float3(900,1550,2320),float3(22400,28900,35000),LightState.x)*(.52+Pigment.r*.6);
""")
    g.output("OPACITY",1,"Weather Pigment Position CameraPos", """
float inside=(1-step(501.,abs(Position.x-300)))*(1-step(414.,abs(Position.y-2470)));
return Weather.x*(.074+.36*Pigment.b)*smoothstep(0.,80.,Position.z)*smoothstep(86.,370.,length(CameraPos.xyz-Position.xyz))*(1-inside);
""")


def weather_materials(create, texture, timber, leaves):
    swell = texture("T_Current")
    rock = texture("T_Sett")
    mats = {}
    for key, name, fn, tex in (("river_paint","River",river,swell),("spray_paint","Spray",spray,None),
                               ("cobbles","Cobbles",cobbles,rock),("sky_paint","Sky",sky,swell),
                               ("rain_paint","Rain",shower,None)):
        mat = create("/Game/Art","M_"+name,ue.Material,ue.MaterialFactoryNew())
        mats[key] = mat
        if edit.get_num_material_expressions(mat) and "-RefreshWeather" not in ue.SystemLibrary.get_command_line():
            continue
        edit.delete_all_material_expressions(mat)
        if fn in (sky, shower, spray):
            mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
            mat.set_editor_property("two_sided", True)
        if fn == sky:
            mat.set_editor_property("is_sky", True)
        elif fn in (shower, spray):
            mat.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT)
        graph = Surface(mat,tex)
        fn(graph)
        graph.finish()

    if not edit.get_material_property_input_node(leaves,ue.MaterialProperty.MP_WORLD_POSITION_OFFSET):
        foliage = Surface(leaves)
        foliage.output("WORLD_POSITION_OFFSET",3,"Position Seconds Coord Weather", """
float phase=dot(Position.xy,float2(.0031,.0014))+Position.z*.005;
float breeze=sin(Seconds*1.96+phase)+.46*sin(Seconds*3.7+phase*1.45);
float freeTip=1-Coord.y;
float motion=Weather.z*(breeze*(.28+.72*freeTip)+freeTip*.37*sin(Seconds*6.+phase*5.));
return float3(11,5,3)*motion;
""")
        foliage.finish()
    if "Weather" not in [str(k) for k in edit.get_vector_parameter_names(timber)]:
        house = Surface(timber)
        house.inputs["Dry"] = edit.get_material_property_input_node(timber,ue.MaterialProperty.MP_BASE_COLOR)
        house.inputs["Grain"] = edit.get_material_property_input_node(timber,ue.MaterialProperty.MP_ROUGHNESS)
        house.output("BASE_COLOR",3,"Dry Coord Weather Position", """
float rain=Weather.y;
float plaster=step(.5,Coord.y)*(1-step(.5,Coord.x));
float soot=1-.36*exp(-max(0.,Position.z)*.016);
float3 wash=lerp(float3(1,1,1),float3(.89,.94,1),plaster);
return Dry.rgb*wash*soot*(1-.21*rain);
""")
        house.output("ROUGHNESS",1,"Grain Weather Coord", """
return max(.17,Grain.x-Weather.y*(.21+.29*step(.5,Coord.y)*step(.5,Coord.x)));
""")
        house.finish()
    return mats
