"""Validate the saved, editable module assembly in Blender before UE import."""
from pathlib import Path
import bpy,bmesh,json,math
base=Path(__file__).resolve().parents[1]
cfg=json.loads((base/'Art/AncientHarbor/section.json').read_text())
bpy.ops.wm.open_mainfile(filepath=str(base/'Saved/AncientHarbor/GaugeGate.blend'))
parts={p.name:p for p in bpy.context.scene.objects if p.type=='MESH'}
assert {'West_Damaged','East_Spillway','Sill_BronzeStraps','Stair_KerbAndClamp',
        'Lock_Crown','Voussoirs','Calendar','Bell_SoundingRing'}<=set(parts)
assert len([s for s in parts if s.startswith('Watch_')])==len(cfg['watch'])-1
tris=0
for name,obj in parts.items():
    mesh=obj.data
    assert [mat.name for mat in mesh.materials]==['Ashlar','Copper','Brass','Coursed','Shadow']
    assert not mesh.validate()
    uv=mesh.uv_layers['BlockMeters'].data
    assert len(uv)==len(mesh.loops) and all(math.isfinite(c) for point in uv for c in point.uv)
    bm=bmesh.new()
    bm.from_mesh(mesh)
    assert all(e.is_manifold for e in bm.edges),name
    bm.free()
    mesh.calc_loop_triangles()
    tris+=len(mesh.loop_triangles)
    if name=='West_Damaged':
        for tri in mesh.loop_triangles:
            # The gap behind the west quay must be visible from the path.
            p=tri.center*.01
            assert not (65.<p.x+cfg['origin']<69.99 and 26.35<p.y<28.79 and p.z>22.)
def bounds(part,axis):
    values=[p[axis]*.01 for p in parts[part].bound_box]
    return min(values),max(values)
endpoints=bounds('Stair_KerbAndClamp',0)
assert max(abs(a+cfg['origin']-b) for a,b in zip(endpoints,(-7.2,14.)))<.03
assert abs(bounds('Stair_KerbAndClamp',2)[1]-cfg['unloading'])<.15
assert abs(sum(bounds('Bell_SoundingRing',0))*.5+cfg['origin']-27.)<.05
assert bounds('Bell_SoundingRing',2)[1]<.045
assert cfg['tide']==8. and cfg['module']==1.28
print('PASS: editable modules',len(parts),'triangles',tris,'closed edges, finite UV, court, stair and breach')
