"""Unreal 5.4 commandlet. Import the compiled tide gate and the sky panorama."""
import os
import unreal as u

folder='/Game/Harbor/Ancient'
root=os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()),'Art','AncientHarbor')
assets=u.EditorAssetLibrary
assets.make_directory(folder)
tools=u.AssetToolsHelpers.get_asset_tools()
edit=u.MaterialEditingLibrary
prop=u.MaterialProperty

def imp(name,source,kind):
    path=folder+'/'+name
    if kind=='mesh' or not assets.does_asset_exist(path):
        t=u.AssetImportTask()
        t.set_editor_property('replace_existing',True)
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
        u.log('GATE_GEOMETRY %s %s %s'%(name,b.origin,b.box_extent))
        return obj
    obj.set_editor_property('compression_settings',{'diff':u.TextureCompressionSettings.TC_DEFAULT,
        'normal':u.TextureCompressionSettings.TC_NORMALMAP,'mask':u.TextureCompressionSettings.TC_MASKS}[kind])
    obj.set_editor_property('srgb',kind=='diff')
    assets.save_loaded_asset(obj,False)
    return obj

def material(name,color=None):
    mat=assets.load_asset(folder+'/'+name) if assets.does_asset_exist(folder+'/'+name) else tools.create_asset(name,folder,u.Material,u.MaterialFactoryNew())
    edit.delete_all_material_expressions(mat)
    def node(kind,x,y,**props):
        f=edit.create_material_expression(mat,kind,x,y)
        for k,v in props.items(): f.set_editor_property(k,v)
        return f
    def expr(code,args,mode,y):
        pins=[]
        for key in args:
            pin=u.CustomInput()
            pin.set_editor_property('input_name',key)
            pins.append(pin)
        op=node(u.MaterialExpressionCustom,-510+y,y,code=code,inputs=pins,output_type=mode)
        for key,item in args.items():
            assert edit.connect_material_expressions(item,'',op,key)
        return op
    if color:
        assert edit.connect_material_property(node(u.MaterialExpressionConstant3Vector,-410,0,constant=u.LinearColor(*color,1)), '',prop.MP_BASE_COLOR)
        for i,(key,v) in enumerate([(prop.MP_METALLIC,.68),(prop.MP_ROUGHNESS,.43)]):
            assert edit.connect_material_property(node(u.MaterialExpressionConstant,-400,190+i*110,r=v),'',key)
    else:
        mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
        mat.set_editor_property('two_sided',True)
        mat.set_editor_property('is_sky',True)
        ray=node(u.MaterialExpressionCameraVectorWS,-1290,-50)
        t=node(u.MaterialExpressionTime,-1280,-260)
        uv=expr('return float2(.443+atan2(-ViewDir.y,-ViewDir.x)*.15915494 + Drift*.00010,clamp(.441-asin(saturate(-ViewDir.z))*.42,.014,.441));',
                 dict(ViewDir=ray,Drift=t),u.CustomMaterialOutputType.CMOT_FLOAT2,-350)
        tex=node(u.MaterialExpressionTextureSample,-540,-290,texture=sky)
        assert edit.connect_material_expressions(uv,'',tex,'UVs')
        veil=expr('return lerp(float3(1.24,.92,.676),SkyColor.rgb*float3(1.32,1.44,1.6),smoothstep(0.,.29,-ViewDir.z));',
                   dict(SkyColor=tex,ViewDir=ray),u.CustomMaterialOutputType.CMOT_FLOAT3,165)
        assert edit.connect_material_property(veil,'',prop.MP_EMISSIVE_COLOR)
    edit.recompile_material(mat)
    assets.save_loaded_asset(mat,False)
    return mat

gate=imp('SM_SaltCity',os.path.join(root,'../../Saved/AncientHarbor/GaugeGate.fbx'),'mesh')
mats={'Brass':material('M_SunBrass',(.485,.234,.061)),'Shadow':material('M_DarkMetal',(.064,.055,.05))}
for i,slot in enumerate(gate.get_editor_property('static_materials')):
    s=str(slot.get_editor_property('material_slot_name'))
    u.log('GATE_SLOT '+s)
    surface=mats.get(s) or assets.load_asset('/Game/Harbor/PortKit/M_'+s)
    assert surface
    gate.set_material(i,surface)
assets.save_loaded_asset(gate,False)
sky=imp('T_HighCloud','kloofendal_48d_partly_cloudy.jpg','diff')
material('M_Dawn')
u.log('CITY_READY')
