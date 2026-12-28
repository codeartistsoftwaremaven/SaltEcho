"""Blender 2.93 offline turntable. Input surfaces in clay, fitted field clothing in pigment."""
import bpy,math
from mathutils import Vector
from pathlib import Path
root=Path(__file__).resolve().parents[1]
bpy.ops.wm.open_mainfile(filepath=str(root/'Saved/Surveyor/Lin.blend'))
scene=bpy.context.scene
lin=bpy.data.objects['Lin']
lin.hide_render=True
# Recreate a set of separate exhibits from the unmodified OBJ files, then
# compare to the actual weighted mesh in the blend (without editing it).
def material(name,rgb=None):
    m=bpy.data.materials.new(name)
    m.use_nodes=True
    n=m.node_tree.nodes.get('Principled BSDF')
    n.inputs['Roughness'].default_value=.68
    if rgb:n.inputs['Base Color'].default_value=(*rgb,1)
    else:
        p=m.node_tree.nodes.new('ShaderNodeVertexColor')
        p.layer_name='Pigment'
        m.node_tree.links.new(p.outputs[0],n.inputs[0])
    return m

def exhibit(obj,pos,H):
    v=[x.co for x in obj.data.vertices]
    lo,hi=[Vector(tuple(fn(t) for t in zip(*v))) for fn in (min,max)]
    obj.scale=(H/(hi.z-lo.z),)*3
    obj.rotation_euler.z=.59
    bpy.context.view_layer.update()
    obj.location=Vector(pos)-obj.matrix_world.to_3x3()@((lo+hi)*.5)

for k,(title,x) in enumerate([('pants_wool',-4.45),('boots_ankle',-1.93),('gloves_hand',.73)]):
    verts=[];faces=[];visible={}
    for line in (root/'Art/Field12'/(title+'.obj')).read_text().splitlines():
        v=line.split()
        if not v:continue
        if v[0]=='v':
            u,h,f=map(float,v[1:4])
            if k==0 or u>0:visible[len(verts)]=len(visible)
            verts.append((u,-f,h))
        elif v[0]=='f':
            q=[int(i.split('/')[0])-1 for i in v[1:]]
            if all(i in visible for i in q):faces.append([visible[i] for i in q])
    mesh=bpy.data.meshes.new(title)
    mesh.from_pydata([verts[i] for i in visible],[],faces)
    mesh.update()
    obj=bpy.data.objects.new(title,mesh)
    scene.collection.objects.link(obj)
    mesh.materials.append(material('Kaolin'+str(k),(.49,.43,.36)))
    exhibit(obj,(x,0,0),[3.75,1.55,2.24][k])
# Apply the saved bind shape as seen before export.
copy=bpy.data.objects.new('Field surveyor',lin.data.copy())
scene.collection.objects.link(copy)
copy.data.materials.clear()
copy.data.materials.append(material('Dyed canvas'))
for p in copy.data.polygons:p.material_index=0
exhibit(copy,(3.92,0,0),4.86)
def add_light(p,watts,radius,color):
    bpy.ops.object.light_add(type='AREA',location=p)
    o=bpy.context.object
    o.rotation_euler=(-Vector(p)).to_track_quat('-Z','Y').to_euler()
    o.data.energy=watts;o.data.shape='DISK';o.data.size=radius;o.data.color=color
add_light((-4,-6,7),1250,6,(1,.86,.64))
add_light((5,-4,2),385,4,(.65,.8,1))
add_light((1,3,5),1650,4,(.92,.91,1))
bpy.ops.object.camera_add(location=(0,-16,3))
cam=bpy.context.object
cam.rotation_euler=(-cam.location).to_track_quat('-Z','Y').to_euler()
cam.data.type='ORTHO';cam.data.ortho_scale=11.9
scene.camera=cam
scene.world=bpy.data.worlds.new('Gallery')
scene.world.color=(.018,.032,.043)
scene.render.engine='CYCLES'
scene.cycles.samples=12
scene.cycles.max_bounces=2
scene.render.resolution_x=1500
scene.render.resolution_y=704
scene.render.resolution_percentage=100
scene.render.image_settings.file_format='JPEG'
scene.render.image_settings.quality=94
scene.render.filepath=str(root/'Saved/Surveyor/tailoring.jpg')
bpy.ops.render.render(write_still=True)
