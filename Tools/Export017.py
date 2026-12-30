"""Blender 4.3. Export the visible C environment. No UE editor or FBX triangulation required."""
import bpy, sys, json, hashlib
from pathlib import Path
import numpy as np

regions = ('Strand','Landing','Lock','Berths','Coast','Kunlun','Brine')
record=np.dtype([('xyz','<f4',(3,3)),('tone','<i4'),('shade','<f4')])

def export(scene,folder):
    folder=Path(folder)
    folder.mkdir(parents=True,exist_ok=False)
    bpy.context.window.scene=scene
    bpy.context.view_layer.update()
    graph=bpy.context.evaluated_depsgraph_get()
    index={}
    for region in regions:
        path=folder/(region+'.sem')
        parts={}
        with path.open('wb') as out:
            for source in scene.objects:
                if source.hide_render or source.get('region')!=region:continue
                obj=source.evaluated_get(graph)
                mesh=obj.to_mesh()
                try:
                    mesh.calc_loop_triangles()
                    verts=np.empty(len(mesh.vertices)*3,'f')
                    mesh.vertices.foreach_get('co',verts)
                    m=np.asarray(obj.matrix_world)
                    xyz=(verts.reshape((-1,3))@m[:3,:3].T+m[:3,3])*[1,-1,1]
                    n=len(mesh.loop_triangles)
                    indices=np.empty(n*3,np.int32)
                    poly=np.empty(n,np.int32)
                    mesh.loop_triangles.foreach_get('vertices',indices)
                    mesh.loop_triangles.foreach_get('polygon_index',poly)
                    data=np.empty(n,record)
                    order=[0,2,1] if np.linalg.det(m[:3,:3])>0 else [0,1,2]
                    data['xyz']=xyz[indices.reshape((-1,3))[:,order]]
                    slots=np.array([mat['salt_id'] for mat in mesh.materials])
                    ix=np.empty(len(mesh.polygons),np.int32)
                    mesh.polygons.foreach_get('material_index',ix)
                    data['tone']=slots[ix[poly]]
                    attr=mesh.attributes.get('Exposure')
                    if attr:
                        v=np.empty(len(mesh.polygons),'f')
                        attr.data.foreach_get('value',v)
                        data['shade']=v[poly]
                    else:data['shade']=1
                    assert np.isfinite(data['xyz']).all() and (data['tone']<18).all()
                    assert ((data['shade']>=0)&(data['shade']<=4)).all(),source.name
                    data.tofile(out)
                    parts[source.name]=n
                finally:obj.to_mesh_clear()
        assert path.stat().st_size>0,region
        index[region]=dict(triangles=sum(parts.values()),objects=parts,sha256=hashlib.sha256(path.read_bytes()).hexdigest())
        print('REGION',region,sum(parts.values()),flush=True)
    (folder/'manifest.json').write_text(json.dumps(index,indent=2,ensure_ascii=False))

if __name__=='__main__':
    export(next(s for s in bpy.data.scenes if s.name.startswith('C |')),sys.argv[sys.argv.index('--')+1])
