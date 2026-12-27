"""Blender 2.93, headless. Extract the original coursed masonry, without importing vendor materials."""
import bpy
from pathlib import Path

base=Path(__file__).resolve().parents[1]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=str(base/'Art/Field12/fort.fbx'),use_image_search=False)
wall=bpy.data.objects['modular_fort_01_wall_thick_straight_01']
mesh=wall.data
mesh.calc_loop_triangles()
v=[wall.matrix_world@a.co for a in mesh.vertices]
bounds=[(min(a),max(a)) for a in zip(*v)]
out=base/'Plugins/SaltEcho/Source/SaltEcho/Private/FortCoping.inl'
with out.open('w') as f:
    print('// Tools/Quarry.py | Poly Haven Modular Fort 01 / straight thick wall, CC0',file=f)
    print('static const unsigned short Rubble[][3]={',file=f)
    for p in v:
        print('    {%d,%d,%d},'%tuple(round(65535*(t-a)/(b-a)) for t,(a,b) in zip(p,bounds)),file=f)
    print('};\nstatic const unsigned short Facets[][3]={',file=f)
    for t in mesh.loop_triangles:print('    {%d,%d,%d},'%tuple(t.vertices),file=f)
    print('};',file=f)
print('QUARRY',len(v),len(mesh.loop_triangles),bounds)
