"""Blender, metre blockout in the playable salt-bed frame. No game exports."""
import bpy, math, random, json
from pathlib import Path
from mathutils import Vector
root=Path(__file__).resolve().parents[1]
cfg=json.loads((root/'Art/AncientHarbor/section.json').read_text())
dst=root/'Saved/AncientHarbor'
dst.mkdir(exist_ok=True,parents=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
s=bpy.context.scene
s.render.engine='CYCLES'
s.cycles.samples=4
s.render.resolution_x=1088;s.render.resolution_y=612;s.render.resolution_percentage=100
s.world=bpy.data.worlds.new('Sunlit haze');s.world.color=(.33,.45,.6)
rng=random.Random(912)
def mass(label,x,y,h,d,w,z=0,color=(.5,.19,.085)):
 bpy.ops.mesh.primitive_cube_add(size=1,location=(x,-y,z+h/2))
 o=bpy.context.object;o.name=label;o.dimensions=(d,w,h)
 m=bpy.data.materials.new(label);m.diffuse_color=(*color,1);o.data.materials.append(m)
mass('Salt bed',60,0,1,600,600,-1,(.74,.72,.64))
with bpy.data.libraries.load(str(dst/'GaugeGate.blend'),link=False) as (src,targets):
 targets.objects=src.objects
for ob in targets.objects:
 s.collection.objects.link(ob);ob.scale=(.01,)*3;ob.location.x=cfg['origin']
mass('Lock',68,0,28,6,91)
mass('Wharf',36,-34,9.55,44,17)
mass('Bell',27,0,4.2,1.1,3.8,0,(.1,.21,.18))
for i in range(40):mass('Tread',-7.2+.53*i,-28.97,9.55*(i+1)/40,.53,3.14)
for x,y,w,h in cfg['watch']:mass('Tower',x,y,h,w,w)
for x,y,n,w,h in cfg['precincts']:
 for j in range(n):mass('Houses',x,y+j*w,h+rng.uniform(-5,5),w,w-.2)
for x,y,n,w,h,cut in cfg['spillways']:
 for j in range(n):
  mass('Pier',x,y+j*w,h,5,2.4)
  if cut!=j:mass('Waterway',x,y+(j+.5)*w,2.1,6,w,h-2.1)
for i in range(92):
 a=-1.6+i*.035
 ht=max(h-abs(a-t)*v for t,h,v in cfg['massif'])
 mass('Ridge',490*math.cos(a),490*math.sin(a),ht+rng.uniform(-7,7),22,22,0,(.58,.65,.75))
bpy.ops.object.light_add(type='SUN')
sun=bpy.context.object;sun.data.energy=5;sun.rotation_euler=Vector((.64,.43,-.42)).to_track_quat('-Z','Y').to_euler()
bpy.ops.object.camera_add()
s.camera=bpy.context.object
s.camera.data.clip_end=1800
for name,pos,eye,lens in [('design',(-28,-13,2.2),(66,3,11),19.3),('axial',(-39,50,46),(62,1,18),26)]:
 s.camera.location=pos;s.camera.data.lens=lens
 s.camera.rotation_euler=(Vector(eye)-s.camera.location).to_track_quat('-Z','Y').to_euler()
 s.render.filepath=str(dst/(name+'.png'))
 bpy.ops.render.render(write_still=True)
bpy.ops.wm.save_as_mainfile(filepath=str(dst/'Blockout.blend'))
