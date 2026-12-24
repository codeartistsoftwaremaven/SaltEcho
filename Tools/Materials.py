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
    if style != "site":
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
    if style == "site":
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


for label, category in (("M_Site", "site"), ("M_Echo", "echo"), ("M_Lake", "water")):
    make(label, category)
u.log("Salt Echo materials ready")
