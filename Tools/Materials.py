"""Run in the UE 5.4 editor's Python environment. Never replace an existing asset."""
import unreal as u

lib = u.MaterialEditingLibrary
asset_lib = u.EditorAssetLibrary
prop = u.MaterialProperty
folder = "/Game/Harbor"
tools = u.AssetToolsHelpers.get_asset_tools()


def make(name, style):
    path = folder + "/" + name
    if asset_lib.does_asset_exist(path):
        u.log("Keeping " + path)
        return
    mat = tools.create_asset(name, folder, u.Material, u.MaterialFactoryNew())
    if not mat:
        raise RuntimeError("Could not create " + path)
    mat.set_editor_property("two_sided", True)
    if style not in ("site", "strata"):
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
    if style == "strata":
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
float a=S.sampleAt(p*.52);
float b=S.sampleAt(p*3.64+a);
float g=S.sampleAt(p*24.73+b);
float grit=lerp(g,.5,saturate(15.*length(fwidth(p))));
float3 tint=float3(1,1,1);
float rough=.83;
if(Kind<.5) {
    float pond=smoothstep(.59,.665,S.sampleAt(p*float2(.13,.38))+.17*b+.09*a);
    float rim=4.*pond*(1.-pond);
    tint=lerp(float3(1.,.99,.955),float3(.25,.34,.44),pond);
    tint*=.74+.17*a+.23*grit+.1*b+.22*rim;
    // Recrystallised rims dry before the pool. Fade the facets at distance.
    float facet=S.sampleAt(p*53.+.08*b);
    float ice=(1.-saturate(22.*length(fwidth(p))))*(1.-pond);
    tint+=float3(.21,.24,.26)*ice*smoothstep(.67,.94,facet)*(.35+rim);
    rough=lerp(.93-.11*grit-.18*ice*facet,.135,pond);
} else if(Kind<1.5) {
    float seam=S.sampleAt(float2(p.x*.32, p.y*8.+.62*a));
    float runoff=S.sampleAt(p*float2(4.8,.17)+.23*b);
    float salt=1.-smoothstep(.14,.66,abs(p.y-8.+.22*(a-.5))+.24*b);
    float stain=smoothstep(.74,.94,runoff+.12*g)*saturate(1.-abs(p.y-7.1)*.24);
    tint=float3(1,.92,.86)*(.41+.36*a+.21*seam+.27*grit+.17*runoff);
    tint=lerp(tint,float3(1.52,2.81,4.02),saturate(.84*salt+.5*stain));
    float split=smoothstep(.73,.93,seam+.16*(b-.5));
    tint*=1.-.27*split*(1.-saturate(5.*length(fwidth(p))));
    rough=.67+.16*grit+.08*seam+.08*split;
} else if(Kind<2.5) {
    float oxide=smoothstep(.42,.75,.24*a+.36*b+.4*grit);
    tint=lerp(float3(1.38,.86,.51),float3(.24,1.07,1.34),oxide);
    float run=S.sampleAt(p*float2(13.,.89)+.34*b);
    float patina=smoothstep(.61,.88,run+.18*oxide);
    tint=lerp(tint,float3(.21,1.14,1.22),patina*.68);
    rough=.26+.42*oxide+.19*patina;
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
        output(roughness, prop.MP_ROUGHNESS)
        output(scalar("Metal", 0., 620), prop.MP_METALLIC)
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


for label, category in (("M_Strata", "strata"), ("M_Site", "site"), ("M_Echo", "echo"), ("M_Lake", "water")):
    make(label, category)
u.log("Salt Echo materials ready")
