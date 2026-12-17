"""Original Sunwell shaders. Game builds contain only cooked Unreal materials."""
import unreal as ue
from vfx_roofs import field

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
                     Eye="CameraVectorWS", Position="WorldPosition", CameraPos="CameraPositionWS",
                     SurfaceNormal="PixelNormalWS")
        if name in types:
            node = self.node(types[name], -1370, y)
        elif name == "Atlas":
            node = self.node("TextureObject", -1370, y, texture=self.texture,
                             sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_MASKS)
        else:
            defaults = dict(Weather=(0,0,.42), LightState=(1,0,.7), Bearing=(-.7,-.7,1.134),
                            Season=(0,0,0), WinterState=(0,0,0), Shelter=(0,0,0), FXState=(0,0,0))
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
            channel = "A" if name in ("Grain", "Mask", "Kind") else ""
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
float impact = Weather.x * smoothstep(.08,.31,h) * (1-t)*(1-t) * exp(-abs(r-t*.34)*47);
float2 strike = d/max(.015,r)*impact;
"""


def river(g):
    # The upper and lower fountain pools share the same local coordinate system.
    # The canal is further along X. Its current runs south along the Y axis.
    waves = """
float2 uv = Coord*.0028;
// Vary the wave phase across the open lake to break up tiling from above.
float2 bend = .43*sin(Coord.yx*.00124)+.15*cos(Coord.xy*.00217);
uv += bend*smoothstep(6700.,8600.,Coord.y);
// Carry the main current downstream. Shear around masonry and the wheel.
float quay=abs(Coord.x-2450.);
float waveEdge=smoothstep(272.,392.,quay)*(1.-smoothstep(6800.,7330.,Coord.y));
float race=1.-smoothstep(75.,308.,length((Coord-float2(2703.,-9660.))*float2(1.7,.64)));
uv.x+=.037*sin(.025*Coord.y-2.*Seconds)*(waveEdge+race);
uv.y+=.08*waveEdge+.13*race;
float4 a = Texture2DSample(Atlas,AtlasSampler,uv+float2(.034,-.114)*Seconds);
float4 b = Texture2DSample(Atlas,AtlasSampler,uv.yx*1.83+float2(-.072,.051)*Seconds);
float2 slope = (a.rg-.5)*.45+(b.gr-.5)*.28;
float lake = smoothstep(6700.,7140.,Coord.y);
float basin = 1-step(450., length(Coord));
// A longer cross swell in the lake, with the river current dying away at the mouth.
float4 swell = Texture2DSample(Atlas,AtlasSampler,uv*.48+float2(.027,-.039)*Seconds);
slope=lerp(slope,slope*.42+(swell.gr-.5)*.17,lake);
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
    g.output("BASE_COLOR",3,"Pigment Coord Seconds Atlas Season",waves+"""
float light = a.b*b.b*2.4 + .5*(a.b+b.b);
float foam = surge*surge * saturate((.16+ring*.17+light)*1.13);
// A wash against the actual Sunwell banks, mooring posts and stationary
// skiffs. All lengths come from MarketShore and FMarketBuilder::Pier.
if (Coord.y>6840.) {
    float x=Coord.x;
    float beach=x<-14800.?9600.:x<-10600.?12650.:x<-5950.?9150.:
        x<-250.?13150.:x<2850.?6900.:x<5950.?9460.:x<10100.?8700.:
        x<14500.?12050.:13900.;
    float inland=abs(Coord.y-beach);
    float2 dock = x< -10600.?float2(-12500.,12650.):x< -5950.?float2(-7970.,9150.):
        x<5950.?float2(830.,6900.):x<10100.?float2(8000.,8700.):float2(16150.,13900.);
    float2 q=Coord-dock;
    float2 k=float2(abs(q.x)-249.,q.y-210.*clamp(round(q.y/210.),0.,7.));
    float rim=abs(length(k)-19.);
    float hull=abs(length((q-float2(-426.,669.))*float2(1.,.29))-67.);
    float lip=min(rim,hull);
    float reach=1.-smoothstep(4.,59.,lip);
    float tide=.5+.5*cos(.19*lip-Seconds*3.5+a.a*5.);
    float shore=(1.-smoothstep(10.,135.,inland))*(1.-step(2050.,x)*step(x,2850.));
    float breaker=.5+.5*cos(.081*inland-Seconds*2.25+2.1*swell.r+.014*x);
    foam+=saturate((.26*reach*tide+.13*breaker*shore)*(.35+.88*b.a));
}
float wavelet=smoothstep(.58,.86,.5*(swell.a+a.a)+.24*b.b);
foam+=wavelet*(.29*race+.096*waveEdge*(1.-basin));
// Fade to the deeper Alpine palette at the mouth. The canal and both
// fountain pools use this material too, with lake == 0.
float3 depthTint = lerp(float3(1,1,1),float3(.41,.26,.25),lake);
float3 water = Pigment.rgb * depthTint * lerp(float3(.86,1,1.15),float3(.72,1.03,1.32),Season.z);
return lerp(water*(.62+.36*a.a+.38*light),float3(.61,.86,.85),foam);
""")
    g.output("EMISSIVE_COLOR",3,"Coord Seconds Eye Weather LightState Atlas",waves+"""
float3 n = normalize(float3(slope,1));
float edge = pow(1-saturate(dot(n,Eye)),3.);
float glitter = smoothstep(.72,.96,a.b*b.a+.24*b.b);
float ripple = smoothstep(.19,.30,length(slope));
float3 daylight = lerp(float3(4800,9600,13400),float3(5140,7420,9080),lake);
float3 sky = lerp(float3(120,255,470),daylight,LightState.x);
sky = lerp(sky,float3(12600,5600,2100),LightState.y);
float bridge = abs(Coord.y-3600.*clamp(round(Coord.y/3600.),-2.,1.));
bridge=min(bridge,min(abs(Coord.y-6230.),abs(Coord.y+10800.)));
float shadow = smoothstep(270.,720.,bridge+slope.y*220.);
float banks = 1.-smoothstep(290.,405.,abs(Coord.x-2450)+slope.x*72.);
float openWater=lerp(.12+.88*shadow*banks,.67,basin);
float3 glints=0.;
// Approximate the two warm lamp reflections in the race when a lamp
// leaves the screen. Restrict to the open channel above the bridge.
if (Coord.y < -8760. && Coord.y > -10590. && abs(Coord.x-2450.)<400.) {
    float3 r=reflect(-Eye,normalize(float3(slope*.56,1.)));
    float2 centre=float2(2794.,-9800.);
    float3 l1=normalize(float3(centre+float2(0,317.)-Coord,424.));
    float3 l2=normalize(float3(centre-float2(0,317.)-Coord,424.));
    float pair=pow(saturate(dot(r,l1)),64.)+pow(saturate(dot(r,l2)),64.);
    float lamp=(1.-smoothstep(.0,.38,LightState.x))*smoothstep(280.,510.,bridge);
    glints=float3(6100,2230,490)*pair*lamp*(.12+.88*smoothstep(.20,.67,a.a*b.a+.26*a.b));
}
float3 flecks = sky*(.52*edge+.022+.077*a.a+glitter*.54+ripple*.23);
// Gentle reflected sky when SSR loses the shore at the viewport edge.
float farBlue=smoothstep(8600.,20800.,Coord.y);
flecks+=sky*(.045+.058*farBlue)*lake;
return glints+flecks*lerp(openWater,.54+.21*swell.b,lake)*(1-Weather.x*.44);
""")


def spray(g):
    # Two narrow streams of highlights run at different speeds along each arc.
    g.output("EMISSIVE_COLOR",3,"Coord Seconds Pigment LightState Weather Atlas", """
// A second UV range uses soft, translucent chimney wisps. The
// fountain occupies U=0..1.19 and keeps its original highlights.
if (Coord.x > 1.9) {
    float3 ash = lerp(float3(370,460,610),float3(14900,14750,14200),LightState.x);
    return ash*(.81+.24*Pigment.g)*(1.-.40*Weather.x);
}
float threads=Texture2DSample(Atlas,AtlasSampler,float2(Coord.x,Coord.y*.37-Seconds*.24)).g;
float sheen=.5+.5*sin(41*Coord.y-Seconds*19+sin(24*Coord.x+Seconds*4)*2);
float3 blue=lerp(float3(1150,4400,7000),float3(20800,29500,34000),LightState.x);
return blue*Pigment.rgb*(.60+sheen*.68+.48*threads)*(1-.59*Weather.x);
""")
    g.output("OPACITY",1,"Coord Seconds Pigment Position CameraPos WinterState Atlas", """
if (Coord.x > 1.9) {
    float2 p=2*(Coord-float2(2.5,.5));
    float t=Seconds*.87+Pigment.g*9.;
    p+=.12*sin(5.*p.yx+t)+.065*cos(9.*p+t*.67);
    float edge=1.-smoothstep(.07,.88,dot(p,p));
    float view=smoothstep(180.,430.,distance(Position,CameraPos));
    float4 plume=Texture2DSample(Atlas,AtlasSampler,Coord*.53+float2(.03,-.11)*t);
    return edge*view*Pigment.r*(.096+.18*plume.r+.071*plume.a+.08*WinterState.x);
}
float fleck=Texture2DSample(Atlas,AtlasSampler,Coord*.64-Seconds*.12).b;
return (.38+.28*fleck+.16*sin(Coord.y*51-Seconds*25+sin(Coord.x*34)))*saturate(Pigment.r*2.6);
""")


def cobbles(g):
    stone = field()+"""
float4 worn = Texture2DSample(Atlas,AtlasSampler,Coord*.0043);
float4 stain = Texture2DSample(Atlas,AtlasSampler,Coord.yx*.00137);
float damp=Weather.y*exposed;
float pool=damp*smoothstep(.57,.82,stain.a+.32*(.5-worn.b))*(1.-smoothstep(.14,.72,WinterState.y));
"""
    g.output("BASE_COLOR",3,"Position Coord Atlas Weather Pigment WinterState SurfaceNormal Season",stone+"""
// All districts use shaped stones. Keep the same grain and seam treatment
// on both sides of the old town line, including the bridge mouths.
float moss = smoothstep(.65,.84,stain.a+.13*worn.a);
float3 tint = lerp(Pigment.rgb,Pigment.rgb*float3(.63,.86,.52),.53*moss);
float3 bare=tint*(worn.b*1.64)*(.81+stain.b*.31)*(1-.28*damp-.15*pool);
// The actual vertex green is only above red in the meadow. Use the
// original sett atlas at three scales for clover, stems and damp soil.
float turf = smoothstep(.008,.067,Pigment.g-Pigment.r);
if (turf>.001) {
    float4 herb=Texture2DSample(Atlas,AtlasSampler,Coord*.018+stain.rg*.042);
    float4 thatch=Texture2DSample(Atlas,AtlasSampler,Coord.yx*float2(.052,.018)+worn.rg*.056);
    float tips=smoothstep(.31,.72,herb.b*.39+worn.a*.25+thatch.a*.36);
    float field=saturate(.51*stain.a+.21*worn.b+.38*tips);
    float3 sod=lerp(float3(.027,.066,.022),float3(.205,.34,.091),field);
    sod*=.68+.61*thatch.b;
    sod=lerp(sod,float3(.121,.084,.048),.73*smoothstep(.71,.96,worn.a-.24*tips));
    sod*=lerp(float3(1.,1.,1.),float3(1.45,.77,.51),Season.y);
    sod*=lerp(float3(1.,1.,1.),float3(.93,1.14,.96),Season.x);
    bare=lerp(bare,sod*(.55+.69*herb.b+.23*tips)*(1.-.20*damp),turf);
}
float dust = WinterState.y + (stain.a-.5)*.62 + (worn.b-.5)*.36;
// A winter dusting leaves the busy paths worn. Fresh powder fills in the
// gaps between stones until only a faint trace of the traffic remains.
float fresh = smoothstep(.48,.91,WinterState.y);
float tread = smoothstep(.20,.44,Pigment.r);
float depth = dust + fresh*.18 - lerp(.32,.095,fresh)*tread;
float frost = exposed*smoothstep(.12,.88,depth)*smoothstep(.4,.82,SurfaceNormal.z)*saturate(WinterState.y*6.);
float3 oldSnow = float3(.67,.78,.90)*(.81+.31*worn.b);
float3 powder = float3(.93,.966,1.)*(.94+.072*worn.b+.049*stain.a-.054*tread);
return lerp(bare,lerp(oldSnow,powder,fresh),frost);
""")
    g.output("NORMAL",3,"Position Coord Seconds Weather Atlas WinterState Pigment",stone+drops+"""
float relief = lerp(.72-pool*.55-.29*WinterState.y,.12,smoothstep(.48,1.,WinterState.y)*exposed);
float2 aggregate=Texture2DSample(Atlas,AtlasSampler,Coord*.031).rg-.5;
float2 n=((worn.rg-.5)+aggregate*.11)*relief+strike*exposed*(.14+.37*pool);
if (Pigment.g-Pigment.r>.008) {
    float2 sod=Texture2DSample(Atlas,AtlasSampler,Coord*.018+stain.rg*.042).rg-.5;
    n=lerp(n,sod*.88,smoothstep(.008,.067,Pigment.g-Pigment.r)*(1.-WinterState.y));
}
return normalize(float3(n,1));
""")
    g.output("ROUGHNESS",1,"Position Coord Atlas Weather WinterState",stone+"""
float rough=lerp(.68+.25*worn.b-.25*damp,.159,pool);
return lerp(rough,.91,smoothstep(.48,1.,WinterState.y)*exposed);
""")
    g.output("EMISSIVE_COLOR",3,"Position Coord Atlas Weather LightState Eye Seconds WinterState",stone+drops+"""
float f = pow(1-saturate(Eye.z),3.);
return lerp(float3(65,134,212),float3(3380,4550,5470),LightState.x)*
       (pool*(.046+f*.66)+impact*.43)*damp;
""")

def sky(g):
    g.output("EMISSIVE_COLOR",3,"Eye Seconds Atlas LightState WinterState Bearing Weather", """
float3 look = -Eye.xyz;
float h=saturate(look.z);
float day=LightState.x, gold=LightState.y, rain=WinterState.z;
float3 lightDir=normalize(float3(Bearing.xy*cos(LightState.z*Bearing.z),sin(LightState.z*Bearing.z)));
float halo=saturate(dot(look,lightDir));
float2 uv=look.xy/(.24+h)*float2(.29,.47);
uv += float2(-.003,-.00123)*Seconds+float2(-.009,-.00369)*Weather.z;
float cloud=Texture2DSample(Atlas,AtlasSampler,uv).a*.74+
            Texture2DSample(Atlas,AtlasSampler,uv*3.37-Seconds*float2(.0031,.00127)).a*.26;
float mask=smoothstep(.515-rain*.29,.705-rain*.32,cloud);
float3 horizon=lerp(float3(185,295,682),float3(14900,21200,25300),day);
float3 zenith=lerp(float3(16,45,160),float3(1660,6350,14100),day);
horizon=lerp(horizon,float3(20700,6240,2030)*(.65+.7*halo),gold);
zenith=lerp(zenith,float3(3100,2430,4650),gold);
float3 air=lerp(horizon,zenith,smoothstep(.01,.64,h));
float3 cumulus=lerp(float3(172,225,412),float3(24500,27700,29300),day);
cumulus=lerp(cumulus,float3(22100,8400,3250)*(.41+.73*halo),gold);
float3 storm=lerp(float3(82,131,233),float3(5900,7690,8780),day);
storm=lerp(storm,storm*float3(1.28,1.23,1.19),WinterState.x);
cumulus=lerp(cumulus,storm,rain)*(.27+cloud);
float rim=mask*(1.-mask)*4.;
cumulus*=.88+.23*smoothstep(.35,.75,cloud);
float3 skycolor=lerp(air,cumulus,mask*.89)+float3(2230,1740,1210)*day*rim*halo*(1.-rain);
float3 moonDir=float3(-Bearing.xy*cos(.1012291e1*LightState.z),-sin(.1012291e1*LightState.z));
float lunar=saturate(dot(look,moonDir));
skycolor+=float3(.62,.78,1.)*(1180.*pow(lunar,48.)+23800.*smoothstep(.99967,.99989,lunar))*(1.-mask)*(1.-day)*(1.-rain)*smoothstep(.01,.09,h);
skycolor+=float3(1,.68,.39)*(pow(halo,23.)*9100+smoothstep(.99976,.9999,halo)*165000)*(1-.83*mask)*(1-rain);
float2 stars=look.xy/(.3+h)*232;
float star=frac(51.39*frac(dot(floor(stars),float2(.1737,.081))));
skycolor+=smoothstep(.973,1.,star)*(1-smoothstep(.025,.19,length(frac(stars)-.5)))*6500*(1-mask)*(1-day);
return skycolor;
""")


def shower(g):
    # The UV is constant over a drop. Vertex blue stores the taper along it.
    g.output("WORLD_POSITION_OFFSET",3,"Coord Seconds Weather Pigment CameraPos Position", """
float age = frac(Seconds*(.52+.19*Coord.x)+Coord.y);
float fall = age*2220;
float gust = .135+.072*Weather.z;
float2 drift = float2(1,.41)*gust*(fall-1660+Pigment.b*42);
// Recycle only the drops beyond the far fade. All three vertices share an 8 cm cell.
float2 anchor=round(Position.xy/8.)*8.;
float2 tile=12000.*round((CameraPos.xy-anchor)/12000.);
return float3(tile+drift,-fall);
""")
    g.output("EMISSIVE_COLOR",3,"LightState Pigment", """
return lerp(float3(900,1550,2320),float3(22400,28900,35000),LightState.x)*(.52+Pigment.r*.6);
""")
    g.output("OPACITY",1,"Weather Pigment Position CameraPos Shelter FXState",field(True)+"""
float depth=distance(CameraPos.xyz,Position.xyz);
float thin=1.-FXState.x*.50;
float taper=smoothstep(.04,.24,Pigment.b)*(1.-.41*Pigment.b);
return exposed*(1.-smoothstep(3720.,5240.,depth))*Weather.x*(.12+.22*taper)*
       smoothstep(-412.,-270.,Position.z)*smoothstep(182.,489.,depth)*step(Pigment.r,thin);
""")


def snow(g):
    # Keep phase and fall speed constant across each quad. Sway and downwind
    # travel are continuous even when the player rotates through the flurry.
    g.output("WORLD_POSITION_OFFSET",3,"Coord Seconds Weather Pigment CameraPos Position", """
float2 corner=Pigment.rg-.5;
float3 center=Position.xyz-float3(corner,0.);
float t=frac(Coord.y+Seconds*(.047+.052*Coord.x));
float p=Seconds*(.94+Coord.x)+Coord.y*63.;
float2 breeze=float2(1.,.41)*(t-.66)*Weather.z*530.;
float2 sway=float2(34.*sin(p),25.*cos(1.31*p));
float2 tile=12000.*round((CameraPos.xy-center.xy)/12000.);
float3 delta=float3(tile+breeze+sway,-2480.*t);
float3 eye=normalize(CameraPos.xyz-center-delta);
float3 right=normalize(cross(eye,float3(0.,0.,1.))+float3(.0001,0.,0.));
float3 up=cross(right,eye);
float diameter=3.0+5.1*Pigment.b*Pigment.b;
return delta+(right*corner.x+up*corner.y)*diameter-float3(corner,0.);
""")
    g.output("EMISSIVE_COLOR",3,"LightState Pigment", """
float3 snowLight=lerp(float3(4900,6270,8060),float3(25600,30300,35500),LightState.x);
return snowLight*(.8+.2*Pigment.b);
""")
    g.output("OPACITY",1,"Pigment Position CameraPos WinterState Shelter FXState",field(True)+"""
float d=length(CameraPos.xyz-Position.xyz);
float outside=exposed*step(Pigment.b,.999-FXState.x*.40);
float flake=1.-smoothstep(.11,.49,length(Pigment.rg-.5));
return flake*WinterState.x*saturate(outside)*smoothstep(-420.,-260.,Position.z)*
       smoothstep(165.,375.,d)*(1.-smoothstep(1650.,4200.,d))*.93;
""")


def winter_paint(mat, texture):
    # The base graph includes the town's stone grain and emissive window tint.
    # Wrap its colour exactly once. Pre-existing unbound instances stay dry.
    if "WinterState" in [str(k) for k in edit.get_vector_parameter_names(mat)]:
        return
    g = Surface(mat, texture("T_Current"))
    g.inputs["Dry"] = edit.get_material_property_input_node(mat,ue.MaterialProperty.MP_BASE_COLOR)
    g.inputs["Kind"] = g.source("Pigment")
    g.inputs["Wear"] = g.node("TextureObject",-1390,-470,texture=texture("T_Sett"),
                              sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_MASKS)
    g.inputs["Joinery"] = g.node("TextureObject",-1390,-720,texture=texture("T_CraftDetail"),
                                sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_MASKS)
    # Alpha tags are set in FFacets, after paint opacity has been normalised.
    detail = """
float wood=1.-step(.05,abs(Kind-.25));
float ridge=1.-step(.05,abs(Kind-.5));
float hoop=1.-step(.05,abs(Kind-.75));
float2 uv=Coord.xy/156.;
float4 chips=Texture2DSample(Wear,WearSampler,uv);
float4 oak=Texture2DSample(Joinery,JoinerySampler,.01+.478*frac(Coord.xy/float2(213,82)));
"""
    g.output("NORMAL",3,"Coord Wear Kind Joinery WinterState",detail+"""
float2 bump=lerp((chips.rg-.5)*(.12+.57*ridge),(oak.rg-.5)*.64,wood);
return normalize(float3(bump*(1.-.72*WinterState.y),1.));
""")
    g.output("ROUGHNESS",1,"Kind Weather WinterState", """
float hoop=1.-step(.05,abs(Kind-.75));
return lerp(.79-.33*hoop-Weather.y*.28,.89,WinterState.y);
""")
    g.output("METALLIC",1,"Kind", "return .64*(1.-step(.05,abs(Kind-.75)));")
    g.output("BASE_COLOR",3,"Dry SurfaceNormal WinterState Position Season Atlas Coord Kind Wear Joinery Weather Pigment",detail+"""
float2 ground=Position.xy+Position.z*float2(.47,.21);
float3 base=Dry.rgb;
if(wood>.5) {
    float3 timber=Pigment.rgb;
    base=timber*(.15+oak.b*1.24)*(.73+chips.a*.45);
}
if(ridge>.5) {
    // Break the snow line into windward cornices and exposed dark faces.
    float2 strata=(Position.xy+float2(.72,-.39)*Position.z)/float2(3820.,2410.);
    float4 mass=Texture2DSample(Wear,WearSampler,strata);
    float4 scree=Texture2DSample(Wear,WearSampler,strata*4.71);
    float3 rock=Pigment.rgb*(.28+.64*mass.b+.61*scree.b)*(.61+.68*chips.b);
    float summit=Position.z+1860.*(mass.a-.5)+790.*(scree.a-.5)+WinterState.y*2190.;
    float hold=SurfaceNormal.z+.72*(scree.a-.5)+.62*(mass.b-.56);
    float cap=smoothstep(5610.,7040.,summit)*smoothstep(.32,.62,hold+(summit-7200.)*.000024);
    float3 neve=float3(.79,.86,.93)*(.53+.55*scree.b+.11*mass.a);
    return lerp(rock,neve,cap);
}
base*=1.-.20*Weather.y;
float edge=(Texture2DSample(Atlas,AtlasSampler,ground*.00117).a-.5)*.33;
float up=smoothstep(.15,.68,SurfaceNormal.z+edge);
float alpine=smoothstep(22200.,30500.,length(Position.xy))*smoothstep(240.,2050.,Position.z);
float drift=saturate(WinterState.y+.44*alpine*Season.z);
float fresh=smoothstep(.48,.91,WinterState.y);
float coverage=smoothstep(.015,.83,drift*(.96+edge)+.14*fresh);
float cap=lerp(up,smoothstep(.072,.44,SurfaceNormal.z+edge*.39),fresh);
float3 powder=lerp(float3(.71,.8,.92)*(.85+.23*saturate(Dry.r)),float3(.915,.956,.99)*(.974+.11*edge),fresh);
return lerp(base,powder,coverage*cap);
""")
    g.finish()


def weather_materials(create, texture, timber, leaves):
    def local_mask(old, new):
        return texture(new if assets.does_asset_exist("/Game/Art/"+new) else old)
    swell = texture("T_Current")
    rock = local_mask("T_Sett","T_BellPaving")
    mats = {}
    for key, name, fn, tex in (("river_paint","River",river,local_mask("T_Current","T_BellWater")),("spray_paint","Spray",spray,local_mask("T_Current","T_Spindrift")),
                               ("cobbles","Cobbles",cobbles,rock),("sky_paint","Sky",sky,swell),
                               ("rain_paint","Rain",shower,None),("snow_paint","Snow",snow,None)):
        mat = create("/Game/Art","M_"+name,ue.Material,ue.MaterialFactoryNew())
        mats[key] = mat
        if edit.get_num_material_expressions(mat) and "-RefreshWeather" not in ue.SystemLibrary.get_command_line():
            continue
        if "-MarketAlpine" in ue.SystemLibrary.get_command_line() and fn not in (cobbles,river,sky):
            continue
        if "-MarketRefine" in ue.SystemLibrary.get_command_line() and fn != cobbles:
            continue
        edit.delete_all_material_expressions(mat)
        if fn in (sky, shower, snow, spray):
            mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
            mat.set_editor_property("two_sided", True)
        if fn == sky:
            mat.set_editor_property("is_sky", True)
        elif fn in (shower, snow, spray):
            mat.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT)
        graph = Surface(mat,tex)
        fn(graph)
        graph.finish()

    if not edit.get_material_property_input_node(leaves,ue.MaterialProperty.MP_WORLD_POSITION_OFFSET):
        foliage = Surface(leaves, texture("T_SilverFir"))
        foliage.output("WORLD_POSITION_OFFSET",3,"Position Seconds Coord Weather WinterState", """
// UV bands above 4 carry blades, flower heads and snow caps respectively.
if(Coord.x>9.5) return float3(0,0,0);
if(Coord.x>7.5) {
    float snow=smoothstep(.33,.96,WinterState.y);
    return float3(0,0,-Coord.y*(1.-snow));
}
if (Coord.x>3.5) {
    float tip=1.-Coord.y;
    float gust=sin(dot(Position.xy,float2(.009,.003))+Seconds*1.9)+.41*sin(Seconds*4.1+Position.y*.021);
    float bury=smoothstep(.24,.87,WinterState.y);
    return float3(4.,1.9,0.)*Weather.z*gust*tip*tip*(1.-bury)-float3(0,0,bury*tip*23.);
}
float phase=dot(Position.xy,float2(.0031,.0014))+Position.z*.005;
float breeze=sin(Seconds*1.96+phase)+.46*sin(Seconds*3.7+phase*1.45);
float freeTip=1-Coord.y;
float motion=Weather.z*(breeze*(.28+.72*freeTip)+freeTip*.37*sin(Seconds*6.+phase*5.));
return float3(11,5,3)*motion;
""")
        foliage.inputs["Leaf"] = edit.get_material_property_input_node(leaves,ue.MaterialProperty.MP_BASE_COLOR)
        foliage.inputs["Mask"] = edit.get_material_property_input_node(leaves,ue.MaterialProperty.MP_OPACITY_MASK)
        # The second UV island is a spray of five-petalled flowers, attached
        # to the shoots. Shrink each flower separately as the season fades.
        petals = """
float2 spray=Coord-float2(2.5,.5);
float2 cell=(spray+.5)*6.;
cell.x+=.5*floor(cell.y);
float2 id=floor(cell);
float2 jitter=frac(sin(float2(dot(id,float2(7.4,37.2)),dot(id,float2(21.7,13.1)))+Pigment.g*4.)*347.1);
float2 p=frac(cell)-.5+(jitter-.5)*.26;
float cluster=length(spray*float2(1.09,.96))+.11*jitter.x;
float density=1.-smoothstep(.39,.54,cluster);
float r=length(p);
float theta=atan2(p.y,p.x+.00001)+jitter.y*5.;
float tip=(.319+.068*sin(theta*5.))*(.71+.26*jitter.y)*density;
"""
        foliage.output("BASE_COLOR",3,"Leaf Position Season WinterState Pigment Coord Atlas", """
if (Coord.x>9.5) {
    float4 needles=Texture2DSample(Atlas,AtlasSampler,Coord-float2(10,0));
    float3 tint=lerp(float3(.052,.032,.018),Pigment.rgb,needles.g);
    float cover=smoothstep(.39,.91,WinterState.y)*smoothstep(.21,.72,needles.r)*.87;
    return lerp(tint*(.38+needles.r*1.05),float3(.64,.72,.77),cover);
}
if (Coord.x>7.5) return Pigment.rgb;
if (Coord.x>3.5) {
    if(Coord.x>5.5) return Pigment.rgb;
    float3 autumn=Pigment.rgb*float3(1.55,.78,.48);
    float3 spring=Pigment.rgb*float3(1.08,1.19,.93);
    float3 grass=lerp(lerp(Pigment.rgb,spring,Season.x),autumn,Season.y);
    return lerp(lerp(grass,grass*float3(1.4,.83,.62),Season.z),float3(.76,.83,.92),smoothstep(.35,.85,WinterState.y));
}
"""+petals+"""
if (Coord.x>1.5) {
    float3 bloom=Pigment.rgb*(.69+.35*smoothstep(.04,.29,r)+.11*jitter.y);
    bloom.gb*=.76+.22*jitter.x;
    return lerp(float3(1.,.53,.093),bloom,smoothstep(.04,.094,r));
}
float patch=.5+.23*sin(Position.x*.013+Position.z*.017)+.27*cos(Position.y*.019-Position.z*.012);
float luma=Leaf.g;
float3 bud=Leaf.rgb*lerp(float3(.95,1.15,.85),float3(1.53,1.31,.73),patch);
bud=lerp(bud,float3(.95,.43,.55)*(.32+1.65*luma),smoothstep(.64,.94,patch)*.78);
float3 fall=lerp(float3(.58,.063,.014),float3(1.12,.64,.052),patch)*(.20+2.15*luma);
float3 branch=lerp(float3(.16,.105,.064),float3(.73,.84,.95),saturate(WinterState.y+patch-.24));
float3 summer=Leaf.rgb*float3(.80,1.14,1.);
return summer*(1.-Season.x-Season.y-Season.z)+bud*Season.x+fall*Season.y+branch*Season.z;
""")
        foliage.output("OPACITY_MASK",1,"Mask Pigment Season Coord WinterState Atlas", """
if (Coord.x>9.5) return Texture2DSample(Atlas,AtlasSampler,Coord-float2(10,0)).a;
if (Coord.x>7.5) return smoothstep(.34,.53,WinterState.y);
if (Coord.x>5.5) return 1.-saturate(Season.z+Season.y*.89);
if (Coord.x>3.5) return 1.-smoothstep(.56,.84,WinterState.y);
"""+petals+"""
if (Coord.x>1.5) return 1.-step(tip*smoothstep(.07+.31*jitter.x,.96,Season.x),r);
float seed=frac(Pigment.g*7.5+.32*Coord.x+.13*Coord.y);
float shed=smoothstep(.12,.99,Season.z);
return Mask.x*(1.-smoothstep(1.-.94*shed,1.12-.94*shed,seed));
""")
        foliage.finish()
    if "Weather" not in [str(k) for k in edit.get_vector_parameter_names(timber)]:
        house = Surface(timber, swell)
        house.inputs["Wear"] = house.node("TextureObject",-1340,-655,texture=local_mask("T_Limewash","T_BellRender"),
                                         sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_MASKS)
        house.inputs["OriginalNormal"] = edit.get_material_property_input_node(timber,ue.MaterialProperty.MP_NORMAL)
        weathering = """
float wall=step(.5,Coord.y)*(1-step(.5,Coord.x));
float oak=(1.-step(.5,Coord.y))*(1.-step(.5,Coord.x));
float2 along=float2(Position.x+Position.y,-Position.z);
float2 render=along/320.;
float4 lime=Texture2DSample(Wear,WearSampler,render);
"""
        house.output("NORMAL",3,"Coord Wear Position OriginalNormal",weathering+"""
float2 slopes=OriginalNormal.xy*lerp(.82,.93,oak)+wall*(lime.rg-.5)*.49;
return normalize(float3(slopes,OriginalNormal.z));
""")
        house.inputs["Dry"] = edit.get_material_property_input_node(timber,ue.MaterialProperty.MP_BASE_COLOR)
        house.inputs["Grain"] = edit.get_material_property_input_node(timber,ue.MaterialProperty.MP_ROUGHNESS)
        house.output("BASE_COLOR",3,"Dry Coord Weather Position SurfaceNormal WinterState Atlas Wear", """
float rain=Weather.y;
float plaster=step(.5,Coord.y)*(1-step(.5,Coord.x));
float soot=1-.36*exp(-max(0.,Position.z)*.016);
float3 wash=lerp(float3(1,1,1),float3(.89,.94,1),plaster);
float3 base=Dry.rgb*wash*soot*(1-.21*rain);
float2 patinaUV=float2(Position.x+Position.y,-Position.z)/320.;
float4 glaze=Texture2DSample(Wear,WearSampler,patinaUV);
float toe=(1-smoothstep(0.,121.,Position.z))*smoothstep(.2,.72,glaze.a);
base*=lerp(float3(1,1,1),float3(.69,.77,.67),toe);
base*=1+plaster*(glaze.b-.606)*.52;
float2 roofUV=Position.xy*.0026+Position.z*float2(.00063,.00027);
float patch=(Texture2DSample(Atlas,AtlasSampler,roofUV).a-.5)*.40;
float facing=smoothstep(.22,.62,SurfaceNormal.z+patch);
float pack=smoothstep(.04,.79,WinterState.y*(1.+patch))*facing*smoothstep(80.,210.,Position.z);
float fresh=smoothstep(.43,.91,WinterState.y);
float heavy=smoothstep(.075,.43,SurfaceNormal.z+.23*patch)*smoothstep(22.,112.,Position.z);
float3 oldSnow=float3(.68,.77,.89)*(.84+.3*Dry.r);
float3 deepSnow=float3(.928,.959,.998)*(.965+.11*patch);
return lerp(base,lerp(oldSnow,deepSnow,fresh),lerp(pack,heavy,fresh));
""")
        house.output("ROUGHNESS",1,"Grain Weather Coord", """
return max(.17,Grain.x-Weather.y*(.21+.29*step(.5,Coord.y)*step(.5,Coord.x)));
""")
        house.finish()
    return mats


def starwater(create, texture, refresh=False):
    """The sealed waystone. UVs are signed distance from the centre in radii."""
    mat = create("/Game/Art", "M_Starwater", ue.Material, ue.MaterialFactoryNew())
    if edit.get_num_material_expressions(mat) and not refresh:
        return mat
    edit.delete_all_material_expressions(mat)
    mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("two_sided", True)
    mat.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT)
    g = Surface(mat, texture("T_Current"))
    g.output("EMISSIVE_COLOR", 3, "Coord Seconds LightState Atlas FXState", """
// A drifting sky seen through a whirlpool. Rotate the sampling plane in
// Cartesian space to keep the field continuous across the angular seam.
float2 p=Coord;
float r=length(p);
float t=Seconds;
float phase=2.7*r-.24*t+.24*sin(4*r-.37*t);
float2 d=float2(cos(phase),sin(phase));
float2 q=float2(dot(d,p),dot(float2(-d.y,d.x),p));
float4 mist=Texture2DSample(Atlas,AtlasSampler,q*.34+t*float2(.014,-.022));
float4 curl=Texture2DSample(Atlas,AtlasSampler,q.yx*.79+(mist.rg-.5)*.11-.018*t);
float foam=saturate(.35*mist.b+.27*curl.a+.48*mist.a);
float a=atan2(p.y,p.x+.00001);
float tide=sin(a*3.+10.*r-.91*t+mist.a*1.9);
float silk=.5+.5*cos(23.*r+3.*a-.53*t+2.*curl.a+tide);
float veil=smoothstep(.10,.94,r)*(.13+foam*.57+.35*tide)*(.34+silk*.66);
float3 sky=lerp(float3(300,730,2850),float3(1800,5810,12300),foam);
sky+=float3(1200,23800,25300)*veil;
float rift=r+.016*tide+.021*(curl.a-.5);
float lip=exp(-42.*abs(rift-.965))+.36*exp(-18.*abs(rift-.936));
sky+=float3(16000,85000,92000)*lip;
float2 field=q*13.+float2(1.17,.07*t);
float2 id=floor(field);
float h=frac(52.982*frac(dot(id,float2(.06711,.00583))));
float2 dotPos=frac(field)-.5+.27*sin(float2(31.,84.)*h);
float glint=exp(-470.*dot(dotPos,dotPos))*(.5+.5*sin(1.8*t+h*41.))*step(.72,h);
sky+=float3(102000,131000,143000)*glint;
// The town compass floats at the centre. Eight long points, a gilt halo
// and a slowly revolving outer dial surround a still pool of dark blue.
float star=.072+.17*pow(abs(cos(4.*a)),8.)*(.67+.33*cos(4.*a));
float emblem=1.-smoothstep(star-.008,star+.008,r);
float dial=smoothstep(.88,.989,cos(48.*a+t*.69))*smoothstep(.53,.54,r)*(1.-smoothstep(.565,.57,r));
float haloRing=exp(-340.*abs(r-.32))+exp(-260.*abs(r-.58));
sky+=float3(82400,47000,14200)*(emblem+haloRing*.57+dial*.75)*(.84+.14*cos(t*1.2));
float rise=smoothstep(.0,.89,FXState.y);
float crest=exp(-37.*abs(r-1.12*FXState.y))*(1.-smoothstep(.78,1.,FXState.y));
return (sky*(.76+.23*rise)+crest*float3(31000,19700,7700))*lerp(.47,1.03,LightState.x)*(1.-.19*FXState.x);
""")
    g.output("OPACITY", 1, "Coord", """
float r=length(Coord);
return (.945+.05*smoothstep(.65,1.,r))*(1.-smoothstep(1.,1.04,r));
""")
    g.finish()
    return mat
