"""Non-rendering guide layer. Keep C++ movement and ferry paths authoritative."""
import bpy
from pathlib import Path
from math import radians,cos,sin
from mathutils import Vector

def register_guides(scene,prefix='C'):
    group=bpy.data.collections.new(prefix+' | Survey • movement envelopes   [toggle]')
    group.hide_render=True
    group.hide_viewport=True
    scene.collection.children.link(group)
    route=[]
    n=0
    for line in Path('Reference.seed').read_text().splitlines():
        tag,*data=line.split()
        x,y,z,*extent=map(float,data)
        if tag=='point':
            route.append((x,-y,z))
            continue
        obj=bpy.data.objects.new('Capsule • %03d'%n,None)
        obj.empty_display_type='CUBE'
        obj.empty_display_size=.5
        obj.scale=extent
        obj.location=(x,-y,z)
        group.objects.link(obj)
        n+=1
    assert n==428 and len(route)==17
    curve=bpy.data.curves.new('Old water • 8 m',type='CURVE')
    curve.dimensions='3D'
    curve.bevel_depth=.078
    spl=curve.splines.new('POLY')
    spl.points.add(len(route)-1)
    for point,p in zip(spl.points,route):point.co=(*p,1)
    obj=bpy.data.objects.new('Ferry • centre line',curve)
    group.objects.link(obj)
    for label,x,y,z in [('Start',-25,13,.94),('Foredeck',-12.42,17.70,2.2),('First bell',27,0,0),('Echo',94,31,0),('Landing',18.66,-29,9.55),('Gate',64,0,0)]:
        obj=bpy.data.objects.new(label,None)
        obj.location=(x,-y,z)
        obj.empty_display_type='ARROWS'
        group.objects.link(obj)
        recovered=(obj.location.x,-obj.location.y,obj.location.z)
        assert max(abs(v-w) for v,w in zip(recovered,(x,y,z)))<1.e-4
    cameras=bpy.data.collections.new(prefix+' | UE • replay cameras')
    scene.collection.children.link(cameras)
    for name,x,y,z,heading,tilt,hfov in [
            ('start',-28.6962,14.7075,1.8715,-14.036,5,86),
            ('bow',-15.1794,19.9465,4.2315,-18.066,6.015,78),
            ('mooring',-15.56,-20.8,1.8715,-34.96,15.005,86),
            ('lock',20.68,2.28,1.8715,.069,9.93,86),
            ('coast',51.03,5.26,1.8715,-154.95,8.04,86),
            ('passage',43.46,2.4,1.8715,37.958,11.955,86),
            ('overlook',27.8,-31.25,11.91,40.989,-7.035,86)]:
        lens=bpy.data.cameras.new(name)
        lens.sensor_fit='HORIZONTAL'
        lens.angle=radians(hfov)
        lens.clip_end=1400
        eye=bpy.data.objects.new(('' if prefix=='C' else prefix+' ')+'UE • '+name,lens)
        eye.location=(x,-y,z)
        h,t=radians(-heading),radians(tilt)
        eye.rotation_euler=Vector((cos(t)*cos(h),cos(t)*sin(h),sin(t))).to_track_quat('-Z','Y').to_euler()
        cameras.objects.link(eye)
    print('GUIDES',n,len(route),len(cameras.objects),flush=True)
if __name__=='__main__':
    import sys
    scene=next(s for s in bpy.data.scenes if s.name.startswith('C |'))
    register_guides(scene)
    dest=Path(sys.argv[sys.argv.index('--')+1])
    if dest.exists():raise FileExistsError(dest)
    bpy.context.window.scene=scene
    bpy.ops.wm.save_as_mainfile(filepath=str(dest.absolute()),compress=True)
