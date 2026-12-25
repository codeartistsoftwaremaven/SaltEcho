"""Build the two CC0 surface materials in UE5.4. See Art/Quarter/README.md."""
import os
import unreal as u

assets = u.EditorAssetLibrary
edit = u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
folder = '/Game/Harbor/Quarter'
assets.make_directory(folder)
root = os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()), 'Art', 'Quarter')


def sample(name, kind):
    leaf = name + '_' + kind + '_1k'
    path = folder + '/' + leaf
    if not assets.does_asset_exist(path):
        task = u.AssetImportTask()
        task.set_editor_property('automated', True)
        task.set_editor_property('filename', os.path.join(root, leaf + '.jpg'))
        task.set_editor_property('destination_path', folder)
        task.set_editor_property('save', True)
        tools.import_asset_tasks([task])
    tex = assets.load_asset(path)
    if not tex:
        raise RuntimeError(path)
    tex.set_editor_property('compression_settings', {
        'diff':u.TextureCompressionSettings.TC_DEFAULT,
        'rough':u.TextureCompressionSettings.TC_MASKS,
        'nor_dx':u.TextureCompressionSettings.TC_NORMALMAP}[kind])
    tex.set_editor_property('srgb', kind == 'diff')
    assets.save_loaded_asset(tex, False)
    return tex


def make(source, name, scale):
    if assets.does_asset_exist(folder + '/' + name):
        return
    maps = [sample(source, kind) for kind in ('diff','rough','nor_dx')]
    mat = tools.create_asset(name,folder,u.Material,u.MaterialFactoryNew())
    texcoord = edit.create_material_expression(mat,u.MaterialExpressionTextureCoordinate,-800,0)
    texcoord.set_editor_property('u_tiling',scale)
    texcoord.set_editor_property('v_tiling',scale)
    p = u.MaterialProperty
    modes = u.MaterialSamplerType
    for i,(prop,mode) in enumerate(((p.MP_BASE_COLOR,modes.SAMPLERTYPE_COLOR),
                                    (p.MP_ROUGHNESS,modes.SAMPLERTYPE_MASKS),
                                    (p.MP_NORMAL,modes.SAMPLERTYPE_NORMAL))):
        node=edit.create_material_expression(mat,u.MaterialExpressionTextureSample,-450,300*i-280)
        node.set_editor_property('texture',maps[i])
        node.set_editor_property('sampler_type',mode)
        assert edit.connect_material_expressions(texcoord,'',node,'UVs')
        assert edit.connect_material_property(node,'R' if i==1 else '',prop)
    edit.recompile_material(mat)
    assert assets.save_loaded_asset(mat, False)


make('rock_wall_05','M_Quay',.45)
make('weathered_brown_planks','M_Boards',.56)
u.log('SALT_QUARTER_MATERIALS_READY')
