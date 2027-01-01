"""UE 5.4 Python commandlet. Never overwrite hand-edited or existing source assets."""
import os
import unreal as u

folder='/Game/Harbor/Shore'
root=os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()),'Art','Shore')
assets=u.EditorAssetLibrary
assets.make_directory(folder)
tools=u.AssetToolsHelpers.get_asset_tools()
edit=u.MaterialEditingLibrary
prop=u.MaterialProperty
models=['rock_face_02','boulder_01','stone_01','wicker_basket_01','wooden_bucket_01']

def imp(name,source,kind):
    path=folder+'/'+name
    if not assets.does_asset_exist(path):
        t=u.AssetImportTask()
        t.set_editor_property('automated',True)
        t.set_editor_property('filename',os.path.join(root,source))
        t.set_editor_property('destination_path',folder)
        t.set_editor_property('destination_name',name)
        t.set_editor_property('save',True)
        if kind=='mesh':
            ui=u.FbxImportUI()
            for k,v in dict(automated_import_should_detect_type=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,
                            import_mesh=True,import_as_skeletal=False,import_materials=False,import_textures=False,import_animations=False).items():
                ui.set_editor_property(k,v)
            opts=ui.get_editor_property('static_mesh_import_data')
            for k,v in dict(combine_meshes=True,auto_generate_collision=False,generate_lightmap_u_vs=False,
                            normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items():
                opts.set_editor_property(k,v)
            t.set_editor_property('options',ui)
        tools.import_asset_tasks([t])
    obj=assets.load_asset(path)
    if not obj:
        raise RuntimeError('Missing import '+path)
    if kind=='mesh':
        b=obj.get_bounds()
        u.log('SHORE_GEOMETRY %s %s %s'%(name,b.origin,b.box_extent))
        return obj
    obj.set_editor_property('compression_settings',{'diff':u.TextureCompressionSettings.TC_DEFAULT,
        'normal':u.TextureCompressionSettings.TC_NORMALMAP,'mask':u.TextureCompressionSettings.TC_MASKS}[kind])
    obj.set_editor_property('srgb',kind=='diff')
    assets.save_loaded_asset(obj,False)
    return obj

for name in models:
    imp('SM_'+name,name+'_1k.fbx','mesh')
for name in models+['rough_linen','hessian_230','dry_ground_01']:
    size='2k' if name in ('rock_face_02','dry_ground_01') else '1k'
    channels=[('diff','diff'),('arm','mask')] if name in models else [('rough','mask')]
    for suffix,kind in channels+[('nor_dx','normal')]:
        imp('T_'+name+'_'+suffix,name+'_'+suffix+'_'+size+'.jpg',kind)
u.log('SALT_SHORE_IMPORTED')

def surface(name):
    leaf='M_'+name
    if assets.does_asset_exist(folder+'/'+leaf):
        return
    mat=tools.create_asset(leaf,folder,u.Material,u.MaterialFactoryNew())
    mat.set_editor_property('two_sided',True)
    def node(kind,x,y,**data):
        a=edit.create_material_expression(mat,kind,x,y)
        for k,v in data.items(): a.set_editor_property(k,v)
        return a
    def plug(src,dst,pin,out=''):
        if not edit.connect_material_expressions(src,out,dst,pin): raise ValueError(pin)
    def output(src,slot,out=''):
        if not edit.connect_material_property(src,out,slot): raise ValueError(str(slot))
    cloth=name not in models
    scale=2.3 if cloth else 1.
    uv=node(u.MaterialExpressionTextureCoordinate,-1250,0,u_tiling=scale,v_tiling=scale)
    def tap(suffix,y,kind):
        tex=assets.load_asset(folder+'/T_'+name+'_'+suffix)
        assert tex
        s=node(u.MaterialExpressionTextureSample,-950,y,texture=tex,sampler_type=kind)
        plug(uv,s,'UVs')
        return s
    def shade(code,args,y,mode=u.CustomMaterialOutputType.CMOT_FLOAT3):
        pins=[]
        for key,obj in args:
            pin=u.CustomInput()
            pin.set_editor_property('input_name',key)
            pins.append(pin)
        fn=node(u.MaterialExpressionCustom,-420,y,inputs=pins,output_type=mode,code=code)
        for k,obj in args: plug(obj,fn,k)
        return fn
    nor=tap('nor_dx',570,u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    packed=tap('rough' if cloth else 'arm',230,u.MaterialSamplerType.SAMPLERTYPE_MASKS)
    if cloth:
        dye=node(u.MaterialExpressionVectorParameter,-850,-120,parameter_name='Color',default_value=u.LinearColor(.015,.068,.215,1))
        rgb=shade('return Dye.rgb*(.81+.27*Weft.r);',[('Dye',dye),('Weft',packed)],-120)
        nor=shade('return normalize(float3(Fiber.xy*.32,1.));',[('Fiber',nor)],550)
        output(packed,prop.MP_ROUGHNESS,'R')
    else:
        tex=tap('diff',-180,u.MaterialSamplerType.SAMPLERTYPE_COLOR)
        if name in ('rock_face_02','boulder_01','stone_01'):
            world=node(u.MaterialExpressionWorldPosition,-790,-360)
            rgb=shade("""
float lum=dot(Pixel.rgb,float3(.29,.57,.14));
float strata=.91+.055*sin(Pos.z*.026+.8*sin(.008*Pos.y))+.035*sin(Pos.z*.105+Pos.x*.012);
float3 rock=lerp(Pixel.rgb,float3(1.64,.637,.332)*lum,.94)*strata;
float band=abs(Pos.z*.01-8.+.14*(lum-.21)+.061*sin(Pos.x*.05+Pos.y*.044));
float salt=1.-smoothstep(.10,.41,band);
float foot=1.-smoothstep(.02,.56,abs(Pos.z*.01));
rock*=lerp(.53,1.,smoothstep(.0,2.65,abs(Pos.z*.01)+.67*lum));
return lerp(rock*1.07,float3(.84,.84,.80)*(.34+lum),saturate(salt*(.54+lum*.95)+foot*.47));
""",[('Pixel',tex),('Pos',world)],-180)
        else:
            rgb=shade("return lerp(Pixel.rgb,float3(.054,.21,.16),.55*Params.b);",
                      [('Pixel',tex),('Params',packed)],-120)
            output(packed,prop.MP_METALLIC,'B')
        output(packed,prop.MP_AMBIENT_OCCLUSION,'R')
        output(packed,prop.MP_ROUGHNESS,'G')
    output(rgb,prop.MP_BASE_COLOR)
    output(nor,prop.MP_NORMAL)
    # Very low diffuse bounce keeps the shaded toe readable in the SM5 build.
    output(shade('return Pigment*.115;',[('Pigment',rgb)],128),prop.MP_EMISSIVE_COLOR)
    edit.recompile_material(mat)
    assert assets.save_loaded_asset(mat,False)

for label in models+['rough_linen','hessian_230']:
    surface(label)
    if label in models:
        # Runtime ISMs are invisible to the cooker's usage discovery. Upgrade
        # existing imports as well, without replacing material graphs.
        mat=assets.load_asset(folder+'/M_'+label)
        flag='used_with_instanced_static_meshes'
        if not mat.get_editor_property(flag):
            mat.set_editor_property(flag,True)
            edit.recompile_material(mat)
            if not assets.save_loaded_asset(mat,False):
                raise RuntimeError('Cannot save instanced shader '+label)
        if not mat.get_editor_property(flag):
            raise RuntimeError('Instanced shader unavailable '+label)
import runpy
factory=runpy.run_path(os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()),'Tools','Materials.py'))
factory['make']('Shore/M_Evaporite','strata',True)
factory['make']('Shore/M_Film019','brine')
u.log('SALT_SHORE_READY')
