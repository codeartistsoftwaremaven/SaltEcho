"""Separate UE 5.4 editor import for the weighted character and the quay materials."""
import unreal as u
import os
from pathlib import Path

root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.EditorAssetLibrary
edit=u.MaterialEditingLibrary
prop=u.MaterialProperty
sk='/Game/Harbor/Surveyor'
port='/Game/Harbor/PortKit'
for d in (sk,port):lib.make_directory(d)

def import_asset(path,name,file,options=None):
    task=u.AssetImportTask()
    for key,value in dict(filename=str(file),destination_path=path,destination_name=name,
                          automated=True,save=True,replace_existing=True).items():
        task.set_editor_property(key,value)
    if options:task.set_editor_property('options',options)
    tools.import_asset_tasks([task])
    asset=lib.load_asset(path+'/'+name)
    if not asset:raise RuntimeError('Missing '+name)
    return asset

ui=u.FbxImportUI()
for k,v in dict(automated_import_should_detect_type=False,mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH,
                import_as_skeletal=True,import_mesh=True,import_animations=False,create_physics_asset=False,
                import_materials=False,import_textures=False).items():
    ui.set_editor_property(k,v)
opt=ui.get_editor_property('skeletal_mesh_import_data')
opt.set_editor_property('vertex_color_import_option',u.VertexColorImportOption.REPLACE)
opt.set_editor_property('normal_import_method',u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
mesh=import_asset(sk,'SK_Lin',root/'Saved/Surveyor/Lin.fbx',ui)
assert isinstance(mesh,u.SkeletalMesh) and mesh.get_editor_property('skeleton')
if not lib.save_loaded_asset(mesh.get_editor_property('skeleton'),False):raise RuntimeError('skeleton save')
labels=[str(x.get_editor_property('material_slot_name')) for x in mesh.get_editor_property('materials')]
u.log('LIN_SKELETON '+str(labels))
assert sorted(labels)==sorted(['Shell','Canvas','Hide','Metal','Hair','Skin','Brow','Lash','Eye'])
maps={}
for key in ('terlenka','brown_leather','red_sandstone_wall','rock_06','copper','hessian_230'):
    site=key in ('rock_06','red_sandstone_wall','copper')
    for channel in (['diff'] if site else [])+['nor_dx','rough']:
        stem=key+'_'+channel
        tex=import_asset(port if site else sk,'T_'+stem,root/'Art'/dict(copper='Field12',hessian_230='Shore').get(key,'Surveyor')/(stem+'_1k.jpg'))
        mode={'nor_dx':u.TextureCompressionSettings.TC_NORMALMAP,'diff':u.TextureCompressionSettings.TC_DEFAULT,
              'rough':u.TextureCompressionSettings.TC_MASKS}[channel]
        tex.set_editor_property('compression_settings',mode)
        tex.set_editor_property('srgb',channel=='diff')
        lib.save_loaded_asset(tex,False)
        maps[stem]=tex

# Three metres across. The height map controls recess wear and salt retention.
for channel in ('diff','nor_dx','rough','disp'):
    stem='sandstone_blocks_04_'+channel
    tex=import_asset(port,'T_'+stem,root/'Art'/'Surveyor'/(stem+'_2k.jpg'))
    tex.set_editor_property('compression_settings',{'diff':u.TextureCompressionSettings.TC_DEFAULT,
        'nor_dx':u.TextureCompressionSettings.TC_NORMALMAP}.get(channel,u.TextureCompressionSettings.TC_MASKS))
    tex.set_editor_property('srgb',channel=='diff')
    lib.save_loaded_asset(tex,False)
    maps[stem]=tex

cards={'M_Hair':'ponytail01_diffuse.png','M_Brow':'eyebrow005.png','M_Lash':'eyelashes01.png'}
for name,filename in cards.items():
    tex=import_asset(sk,'T_'+name[2:],root/'Art/Surveyor'/filename)
    tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_DEFAULT)
    tex.set_editor_property('srgb',True)
    tex.set_editor_property('do_scale_mips_for_alpha_coverage',True)
    tex.set_editor_property('alpha_coverage_thresholds',u.Vector4(0.,0.,0.,.34))
    lib.save_loaded_asset(tex,False)
    maps[name]=tex

def build(name,layer,scale,stone=False):
    path=port if stone else sk
    mat=lib.load_asset(path+'/'+name) if lib.does_asset_exist(path+'/'+name) else tools.create_asset(name,path,u.Material,u.MaterialFactoryNew())
    edit.delete_all_material_expressions(mat)
    if not stone:mat.set_editor_property('used_with_skeletal_mesh',True)
    mat.set_editor_property('two_sided',True)
    if name=='M_Skin':
        mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_SUBSURFACE)
    def node(t,x,y,**cfg):
        obj=edit.create_material_expression(mat,t,x,y)
        for k,v in cfg.items():obj.set_editor_property(k,v)
        return obj
    def connect(a,b,pin):
        if not edit.connect_material_expressions(a,'',b,pin):raise RuntimeError(pin)
    def calc(expr,args,y,t=u.CustomMaterialOutputType.CMOT_FLOAT3):
        pins=[]
        for key,val in args:
            pin=u.CustomInput();pin.set_editor_property('input_name',key);pins.append(pin)
        ret=node(u.MaterialExpressionCustom,-380,y,inputs=pins,code='return '+expr+';',output_type=t)
        for k,val in args:connect(val,ret,k)
        return ret
    def out(n,kind):
        if not edit.connect_material_property(n,'',kind):raise RuntimeError(str(kind))
    uv=node(u.MaterialExpressionTextureCoordinate,-1290,20,u_tiling=scale,v_tiling=scale)
    def tap(c,kind,y):
        n=node(u.MaterialExpressionTextureSample,-910,y,texture=maps[layer+'_'+c],sampler_type=kind)
        connect(uv,n,'UVs')
        return n
    if stone:
        base=node(u.MaterialExpressionVertexColor,-980,-280)
    else:
        rg=node(u.MaterialExpressionTextureCoordinate,-1340,-450,coordinate_index=1)
        blue=node(u.MaterialExpressionTextureCoordinate,-1340,-620,coordinate_index=2)
        base=calc('float3(RedGreen.xy,Blue.x)',[('RedGreen',rg),('Blue',blue)],-485)
        mat.set_editor_property('blend_mode',u.BlendMode.BLEND_MASKED)
        fade=node(u.MaterialExpressionScalarParameter,-1180,-850,parameter_name='Reveal',default_value=1.)
        fade_test='step(frac(52.982*frac(dot(floor(Parameters.SvPosition.xy),float2(.06711056,.00583715))))+.0001,Opacity)'
        visible=calc(fade_test,[('Opacity',fade)],-810,u.CustomMaterialOutputType.CMOT_FLOAT1)
        if name in cards:
            tex=node(u.MaterialExpressionTextureSample,-1220,590,texture=maps[name],sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
            masked=node(u.MaterialExpressionMultiply,-120,-760)
            connect(visible,masked,'A')
            if not edit.connect_material_expressions(tex,'A',masked,'B'):raise RuntimeError('Card opacity')
            visible=masked
            mat.set_editor_property('opacity_mask_clip_value',.284 if name=='M_Hair' else .23)
        out(visible,prop.MP_OPACITY_MASK)
    args=[('Ink',base)]
    metal=name in ('M_Metal','M_Copper')
    rough={'M_Skin':.72,'M_Hair':.73,'M_Eye':.21,'M_Lash':.65,'M_Brow':.76,'M_Metal':.38,'M_Copper':.72,'M_Hide':.67,'M_Shell':.78}.get(name,.78)
    if layer:
        normal=tap('nor_dx',u.MaterialSamplerType.SAMPLERTYPE_NORMAL,530)
        mask=tap('rough',u.MaterialSamplerType.SAMPLERTYPE_MASKS,190)
        args.append(('Grain',mask))
        out(calc('normalize(float3(Fiber.xy*'+('1.15' if stone and layer!='copper' else '.42' if stone else '.48')+',1.))',[('Fiber',normal)],520),prop.MP_NORMAL)
        r=calc('saturate('+str(rough)+'+.43*(Grain.r-.64))',[('Grain',mask)],230,u.CustomMaterialOutputType.CMOT_FLOAT1)
    elif name=='M_Skin':
        args.append(('U',uv))
        pores=calc('frac(52.982*frac(dot(floor(U*float2(335.,281.)),float2(.06711,.00583))))',[('U',uv)],445,u.CustomMaterialOutputType.CMOT_FLOAT1)
        out(calc('normalize(float3(.065*(Pore-.5),.032*sin(Pore*41.),1.))',[('Pore',pores)],545),prop.MP_NORMAL)
        r=calc('saturate(.53+.16*smoothstep(.05,.37,Pigment.r)+.124*(Pore-.5))',[('Pigment',base),('Pore',pores)],230,u.CustomMaterialOutputType.CMOT_FLOAT1)
        out(calc('Pigment*float3(.42,.19,.12)',[('Pigment',base)],765),prop.MP_SUBSURFACE_COLOR)
        out(node(u.MaterialExpressionConstant,-220,865,r=.79),prop.MP_OPACITY)
    else:r=node(u.MaterialExpressionConstant,-225,250,r=rough)
    if stone and layer!='copper':
        extra=node(u.MaterialExpressionTextureCoordinate,-1540,1120,u_tiling=1.76,v_tiling=1.76)
        grit=node(u.MaterialExpressionTextureSample,-1170,1180,texture=maps['rock_06_rough'],sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
        connect(extra,grit,'UVs')
        args.append(('Grit',grit))
        r=calc('saturate(.33+.43*Surface.r+.24*Fine.r)',[('Surface',mask),('Fine',grit)],315,u.CustomMaterialOutputType.CMOT_FLOAT1)
    out(r,prop.MP_ROUGHNESS)
    if stone:
        args.extend([('Sand',tap('diff',u.MaterialSamplerType.SAMPLERTYPE_COLOR,-130)),('P',node(u.MaterialExpressionWorldPosition,-935,-510))])
        expr="""lerp(float3(.308,.112,.061)*(.50+1.85*dot(Sand.rgb,float3(.45,.4,.15)))*Ink.r*
           lerp(float3(.57,.71,.83),float3(1.06,.965,.92),smoothstep(7.5,8.5,P.z*.01)),
           float3(.79,.755,.659)*(.38+Grain.r*.55),1.-smoothstep(.109,.435,abs(P.z*.01-8.+.47*(Grain.r-.5)+.093*sin(.085*P.x+.11*P.y))))"""
        # Let the brine wick upward through the pores and darken the wet foot of the pier.
        expr='('+expr+')*(.41+.59*smoothstep(.0,2.65,P.z*.01+Grain.r*.86))*(.87+.13*smoothstep(.0,.57,Sand.r+Grain.r*.42))'
        if layer!='copper':
            # Break up planar faces with independent mineral deposits and wind abrasion.
            expr='('+expr+''')*(.66+.53*Grit.r)*(.80+.26*smoothstep(.1,.7,Grain.r))
                +float3(.225,.199,.162)*smoothstep(.64,.85,Grit.r*.48+Grain.r*.28+Sand.r*.50)
                *(.35+.65*exp(-.0028*abs(P.z-800.)))'''
            # Leaching follows gravity. Use a second, stretched pass so
            # runoff crosses mortar and does not repeat per building.
            expr='('+expr+''')*(1.-.32*pow(saturate(.47+.26*sin(dot(P.xy,float2(.041,.049))+.72*Sand.r)
              +.19*sin(dot(P.xy,float2(.172,.158))+.32*Grain.r)+.24*Grit.r),3.)
              *(.33+.67*exp(-.002*abs(P.z-750.))))'''
            if layer=='sandstone_blocks_04':
                height=tap('disp',u.MaterialSamplerType.SAMPLERTYPE_MASKS,950)
                args.append(('Relief',height))
                expr='('+expr+')*(.39+.9*smoothstep(.12,.71,Relief.r))'
                out(calc('.44+.56*smoothstep(.12,.63,H.r)',[('H',height)],985,u.CustomMaterialOutputType.CMOT_FLOAT1),prop.MP_AMBIENT_OCCLUSION)
        if layer=='copper':
            expr='lerp(float3(.033,.072,.055),Sand.rgb*.56,.71)*(.38+.63*Ink.g)*lerp(1.,.63,smoothstep(5300.,6300.,P.x))'
    else:expr='Ink.rgb'+('*(.86+Grain.r*.23)' if layer else '')
    if name in cards:
        args.append(('Strand',tex))
        expr='float3(.008,.005,.004)+Strand.rgb*float3(.21,.166,.14)' if name=='M_Hair' else 'Ink*.57+Strand.rgb*.24'
    if name=='M_Skin':
        expr='Ink.rgb*float3(1.05,.94,.91)*(.99+.011*sin(346.*U.y)*sin(279.*U.x+sin(85.*U.y)))'
    if name=='M_Canvas' or name=='M_Shell':
        expr='Ink.rgb*(.42+.62*Grain.r)'
    rgb=calc(expr,args,-100)
    out(rgb,prop.MP_BASE_COLOR)
    out(calc('Dye*'+('.061' if stone else '.115'),[('Dye',rgb)],55),prop.MP_EMISSIVE_COLOR)
    if name in ('M_Skin','M_Hair'):
        out(node(u.MaterialExpressionConstant,-210,343,r=.30 if name=='M_Skin' else .25),prop.MP_SPECULAR)
    if metal:out(node(u.MaterialExpressionConstant,-200,382,r=.74),prop.MP_METALLIC)
    edit.recompile_material(mat)
    if not lib.save_loaded_asset(mat,False):raise RuntimeError(name)
    return mat

for key in ['Shell','Canvas','Hide','Metal','Hair','Skin','Brow','Lash','Eye']:
    layer=dict(Shell='terlenka',Canvas='hessian_230',Hide='brown_leather').get(key)
    build('M_'+key,layer,2.7 if key=='Canvas' else 1.45)
build('M_Ashlar','rock_06',1/1.5,True)
build('M_Coursed','sandstone_blocks_04',1./3.,True)
build('M_Infill','red_sandstone_wall',.5,True)
build('M_Copper','copper',.74,True)
u.log('SALT_LIN_READY')
