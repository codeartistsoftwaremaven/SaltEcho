"""Run in the UE 5.4 editor's Python environment. Never replace an existing asset."""
import unreal as u

lib = u.MaterialEditingLibrary
asset_lib = u.EditorAssetLibrary
prop = u.MaterialProperty
folder = "/Game/Harbor"
tools = u.AssetToolsHelpers.get_asset_tools()


def make(name, style, crust=False):
    path = folder + "/" + name
    if asset_lib.does_asset_exist(path):
        u.log("Keeping " + path)
        return
    directory, leaf = path.rsplit("/", 1)
    mat = tools.create_asset(leaf, directory, u.Material, u.MaterialFactoryNew())
    if not mat:
        raise RuntimeError("Could not create " + path)
    mat.set_editor_property("two_sided", True)
    if style not in ("site", "strata", "brine"):
        mat.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
        mat.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)

    def node(kind, x, y, **data):
        obj = lib.create_material_expression(mat, kind, x, y)
        for key, value in data.items():
            obj.set_editor_property(key, value)
        return obj

    def link(a, b, pin):
        if not lib.connect_material_expressions(a, "", b, pin):
            raise RuntimeError("Link failed on " + pin)

    def output(a, pin):
        if not lib.connect_material_property(a, "", pin):
            raise RuntimeError("Invalid material output " + str(pin))

    def scalar(key, value, y):
        return node(u.MaterialExpressionScalarParameter, -600, y,
                    parameter_name=key, default_value=value)

    def multiply(a, b, x, y):
        m = node(u.MaterialExpressionMultiply, x, y)
        link(a, m, "A")
        link(b, m, "B")
        return m

    dye = node(u.MaterialExpressionVectorParameter, -1250, -350,
               parameter_name="Color", default_value=u.LinearColor(1, 1, 1, 1))
    vc = node(u.MaterialExpressionVertexColor, -1250, -120)
    color = multiply(dye, vc, -950, -280)
    if style == "brine":
        # Broken ripples on opaque reflective water skins. Keep SSR and sky
        # capture independent of the emissive, animated 8 m ferry plane.
        uv=node(u.MaterialExpressionTextureCoordinate,-1000,200)
        pin=u.CustomInput()
        pin.set_editor_property("input_name","P")
        wave=node(u.MaterialExpressionCustom,-570,170,inputs=[pin],
                  output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,code="""
float2 q=P+float2(.08*sin(4.*P.y),.05*sin(3.3*P.x));
float wind=.45+.42*sin(1.2*q.x+q.y+.42*cos(4.*q.y));
float mask=wind*saturate(1.-length(fwidth(P))*5.);
return normalize(float3(mask*float2(.009*sin(27.*q.x+7.*q.y),
      .018*sin(36.*q.y+3.*q.x)+.012*sin(15.*q.y-4.*q.x)),1.));
""")
        link(uv,wave,"P")
        output(wave,prop.MP_NORMAL)
        output(color,prop.MP_BASE_COLOR)
        output(scalar("Metal",.22,400),prop.MP_METALLIC)
        output(scalar("Rough",.094,550),prop.MP_ROUGHNESS)
    elif style == "strata":
        # RGBA = local colour multiplier and perceptual roughness.
        uv = node(u.MaterialExpressionTextureCoordinate, -1500, 200)
        layer = node(u.MaterialExpressionScalarParameter, -1500, 420,
                     parameter_name="Surface", default_value=1.)
        custom = node(u.MaterialExpressionCustom, -990, 150)
        pins = []
        for name_in in ("Coords", "Kind"):
            inp = u.CustomInput()
            inp.set_editor_property("input_name", name_in)
            pins.append(inp)
        custom.set_editor_property("inputs", pins)
        custom.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT4)
        custom.set_editor_property("code", """
struct StrataNoise {
    float sampleAt(float2 p) {
        float2 i=floor(p), f=frac(p);
        f=f*f*(3.-2.*f);
        float4 h=dot(i,float2(73.31,119.17))+float4(0,73.31,119.17,192.48);
        float4 v=frac(sin(h)*17413.823);
        return lerp(lerp(v.x,v.y,f.x),lerp(v.z,v.w,f.x),f.y);
    }
};
StrataNoise S;
float2 p=Coords.xy;
float macro=S.sampleAt(p*float2(.083,.138));
p+=.52*float2(macro,S.sampleAt(p*.21+5.3));
float a=S.sampleAt(p*.52);
float b=S.sampleAt(p*3.64+a);
float g=S.sampleAt(p*24.73+b);
float grit=lerp(g,.5,saturate(15.*length(fwidth(p))));
float3 tint=float3(1,1,1);
float rough=.83;
if(Kind<.5) {
    float tide=S.sampleAt(p*float2(.098,.223))+.13*b+.09*a;
    float pond=smoothstep(.714,.814,tide);
    float damp=smoothstep(.506,.735,tide+.04*(b-.5));
    // Paired cell distances approximate salt pressure ridges. Warp in
    // metres, then filter the two flanks separately at grazing angles.
    float2 q=p*float2(.99,1.13)+.048*b+.014*grit;
    float2 cell=floor(q), local=frac(q);
    float2 near2=float2(9.,9.);
    [unroll] for(int iy=-1;iy<=1;iy++){
        [unroll] for(int ix=-1;ix<=1;ix++){
            float2 off=float2(ix,iy);
            float3 v=frac((cell+off).xyx*float3(.1031,.1030,.0973));
            v+=dot(v,v.yzx+33.33);
            float2 sp=frac((v.xx+v.yz)*v.zy);
            float2 delta=off+.14+.72*sp-local;
            float d=dot(delta,delta);
            near2=float2(min(near2.x,d),min(max(near2.x,d),near2.y));
        }
    }
    float edge=sqrt(near2.y)-sqrt(near2.x);
    float footprint=length(fwidth(q));
    float dryEdge=(1.-pond)*(1.-smoothstep(.031,.158,footprint));
    float splitSalt=(1.-smoothstep(.004,.018+footprint,edge))*dryEdge;
    float raised=(1.-smoothstep(.009,.062+footprint,abs(edge-.035-.016*g)))*dryEdge;
    float ripple=S.sampleAt(p*float2(1.31,11.4)+a*3.);
    float mineral=1.-smoothstep(.003,.027,abs(tide-.65));
    float rift=1.-smoothstep(.004,.058+length(fwidth(p)),abs(b-.43));
    float rim=4.*pond*(1.-pond);
    tint=lerp(float3(1.,.99,.955),float3(.25,.34,.44),pond);
    tint*=.74+.17*a+.23*grit+.1*b+.22*rim;
    // Recrystallised rims dry before the pool. Fade the facets at distance.
    float facet=S.sampleAt(p*53.+.08*b);
    float ice=(1.-saturate(22.*length(fwidth(p))))*(1.-pond);
    tint+=float3(.21,.24,.26)*ice*smoothstep(.67,.94,facet)*(.35+rim);
    tint*=lerp(float3(.61,.51,.43),float3(1.,1.02,1.05),smoothstep(.12,.69,macro+.19*ripple));
    tint+=.23*mineral+.09*ripple;
    tint*=1.-.39*rift*(1.-pond)*saturate(1.-length(fwidth(p))*9.);
    tint*=lerp(float3(1.,.977,.96),float3(.41,.445,.49),damp);
    tint*=1.-.61*splitSalt;
    tint+=float3(.39,.43,.48)*raised*(.35+.93*grit);
    rough=lerp(lerp(.91-.13*grit-.17*ice*facet,.395+.096*grit,damp),.138+.121*ripple,pond);
    rough=clamp(rough+.17*raised-.104*splitSalt,.09,.98);
} else if(Kind<1.5) {
    float seam=S.sampleAt(float2(p.x*.32, p.y*8.+.62*a));
    float runoff=S.sampleAt(p*float2(4.8,.17)+.23*b);
    float veins=S.sampleAt(float2(p.x*.55,p.y*2.62)+a*.42);
    float band=abs(Coords.y-8.+.43*(a-.5));
    float salt=1.-smoothstep(.09,.72,band+.19*b);
    float stain=smoothstep(.74,.94,runoff+.12*g)*saturate(1.-abs(p.y-7.1)*.24);
    tint=float3(1,.92,.86)*(.41+.36*a+.21*seam+.27*grit+.17*runoff);
    tint=lerp(tint,float3(1.52,2.81,4.02),saturate(.84*salt+.5*stain));
    float split=smoothstep(.73,.93,seam+.16*(b-.5));
    tint*=1.-.27*split*(1.-saturate(5.*length(fwidth(p))));
    float wash=smoothstep(.54,.88,runoff+.28*macro-.06*b);
    float cavity=smoothstep(.56,.88,veins+.22*grit);
    float water=1.-smoothstep(0.,1.45,Coords.y);
    tint*=lerp(float3(.54,.43,.40),float3(1.16,1.12,1.06),macro);
    tint*=1.-.26*wash-.31*cavity-.21*water;
    tint+=float3(.05,.122,.17)*water*wash;
    rough=saturate(.64+.14*grit+.07*seam+.07*split+.12*cavity-.15*water);
} else if(Kind<2.5) {
    float oxide=smoothstep(.42,.75,.24*a+.36*b+.4*grit);
    tint=lerp(float3(1.38,.86,.51),float3(.24,1.07,1.34),oxide);
    float run=S.sampleAt(p*float2(13.,.89)+.34*b);
    float patina=smoothstep(.61,.88,run+.18*oxide);
    tint=lerp(tint,float3(.21,1.14,1.22),patina*.68);
    float pits=smoothstep(.63,.86,b*.54+run*.27+grit*.36);
    tint=lerp(tint,float3(.10,.44,.52),pits*.79);
    tint*=.72+.61*macro;
    rough=saturate(.23+.39*oxide+.21*patina+.24*pits);
} else {
    tint*=.77+.23*grit+.09*b;
}
return float4(tint,rough);
""")
        link(uv, custom, "Coords")
        link(layer, custom, "Kind")
        rgb = node(u.MaterialExpressionComponentMask, -650, 100, r=True, g=True, b=True, a=False)
        roughness = node(u.MaterialExpressionComponentMask, -650, 380, r=False, g=False, b=False, a=True)
        link(custom, rgb, "")
        link(custom, roughness, "")
        output(multiply(color, rgb, -360, -160), prop.MP_BASE_COLOR)
        if not crust:
            output(roughness, prop.MP_ROUGHNESS)
        output(scalar("Metal", 0., 620), prop.MP_METALLIC)
        # Slopes follow the same runoff and mineral boundaries as the albedo.
        relief = node(u.MaterialExpressionCustom, -295, 280)
        args = []
        for label in ("LayerData", "UV"):
            pin = u.CustomInput()
            pin.set_editor_property("input_name", label)
            args.append(pin)
        relief.set_editor_property("inputs", args)
        relief.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT3)
        relief.set_editor_property("code", """
float h=dot(LayerData.rgb,float3(.003,.004,.002))+.014*LayerData.a;
float2 dx=ddx(UV), dy=ddy(UV);
float det=dx.x*dy.y-dx.y*dy.x;
float2 slope=(ddx(h)*float2(dy.y,-dy.x)+ddy(h)*float2(-dx.y,dx.x))*sign(det)/max(abs(det),1.e-7);
return normalize(float3(-clamp(slope,-.48,.48)*saturate(LayerData.a*1.6-.33),1.));
""")
        link(custom, relief, "LayerData")
        link(uv, relief, "UV")
        if crust:
            # Attenuate dried-clay normals through the damp intertidal zone.
            detail_uv = node(u.MaterialExpressionTextureCoordinate,-1150,900,u_tiling=.39,v_tiling=.39)
            def detail(suffix,mode,y):
                tex=asset_lib.load_asset(folder+'/Shore/T_dry_ground_01_'+suffix)
                if not tex: raise RuntimeError(suffix)
                tap=node(u.MaterialExpressionTextureSample,-910,y,texture=tex,sampler_type=mode)
                link(detail_uv,tap,"UVs")
                return tap
            mask=detail('rough',u.MaterialSamplerType.SAMPLERTYPE_MASKS,1130)
            normal=detail('nor_dx',u.MaterialSamplerType.SAMPLERTYPE_NORMAL,785)
            inputs=[]
            for label in ('SaltR','SaltN','ClayN','ClayR'):
                pin=u.CustomInput()
                pin.set_editor_property("input_name",label)
                inputs.append(pin)
            cracks=node(u.MaterialExpressionCustom,-80,560,inputs=inputs,
                output_type=u.CustomMaterialOutputType.CMOT_FLOAT4,code="""
float dry=smoothstep(.315,.63,SaltR);
float3 v=normalize(SaltN+float3(ClayN.xy*.76*dry,0));
return float4(v,clamp(SaltR+dry*(ClayR.r-.68)*.4,.04,1.));
""")
            for val,key in ((roughness,'SaltR'),(relief,'SaltN'),(normal,'ClayN'),(mask,'ClayR')):
                link(val,cracks,key)
            for alpha,target in ((True,prop.MP_ROUGHNESS),(False,prop.MP_NORMAL)):
                cut=node(u.MaterialExpressionComponentMask,130,500+int(alpha)*160,
                         r=not alpha,g=not alpha,b=not alpha,a=alpha)
                link(cracks,cut,"")
                output(cut,target)
        else:
            output(relief, prop.MP_NORMAL)
    elif style == "site":
        # Meter UVs vary softly across stone. No external texture imports.
        uv = node(u.MaterialExpressionTextureCoordinate, -1500, 200)
        custom = node(u.MaterialExpressionCustom, -900, 110)
        inp = u.CustomInput()
        inp.set_editor_property("input_name", "Coords")
        custom.set_editor_property("inputs", [inp])
        custom.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT1)
        custom.set_editor_property("code", """
float2 p = Coords.xy;
float v = 0.0;
float amp = 0.105;
[unroll] for(int k=0;k<5;k++) {
    float2 i=floor(p), f=frac(p);
    f=f*f*(3.0-2.0*f);
    float4 s=dot(i,float2(41.2,95.7))+float4(0,41.2,95.7,136.9);
    float4 r=frac(sin(s)*13457.137);
    v+=amp*lerp(lerp(r.x,r.y,f.x),lerp(r.z,r.w,f.x),f.y);
    p=p*3.31+5.0;
    amp*=0.83;
}
return 0.74 + v + 0.035*sin(17.0*Coords.y+v*42.0);
""")
        link(uv, custom, "Coords")
        output(multiply(color, custom, -320, -220), prop.MP_BASE_COLOR)
        output(scalar("Metal", 0.0, 370), prop.MP_METALLIC)
        output(scalar("Rough", 0.82, 570), prop.MP_ROUGHNESS)
    else:
        gain = scalar("Power", 1.0, -80)
        output(multiply(color, gain, -310, -280), prop.MP_EMISSIVE_COLOR)
        alpha = scalar("Reveal", 1.0, 140)
        if style == "water":
            alpha = multiply(alpha, scalar("Density", .235, 340), -300, 170)
        output(alpha, prop.MP_OPACITY)
    lib.recompile_material(mat)
    if not asset_lib.save_loaded_asset(mat, only_if_is_dirty=False):
        raise RuntimeError("Save failed for " + path)


for label, category in (("M_Weathered", "strata"), ("M_Site", "site"), ("M_Echo", "echo"), ("M_Lake", "water")):
    make(label, category)
u.log("Salt Echo materials ready")
