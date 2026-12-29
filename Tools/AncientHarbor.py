"""Blender 2.93+. Tide calculator, segmented load rings and paired gatehouses.
Metres in the design frame. The FBX is centimetres, mirrored into UE +Y.
"""
import bpy, bmesh, math, random, sys
from math import sin,cos,pi
from mathutils import Vector
from pathlib import Path
root=Path(__file__).resolve().parents[1]
dst=root/'Saved/AncientHarbor'
dst.mkdir(exist_ok=True,parents=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
rng=random.Random(1106)
mat=[]
for name,c in [('Ashlar',(.42,.164,.076)),('Copper',(.07,.215,.184)),('Brass',(.45,.222,.056)),('Coursed',(.35,.12,.063)),('Shadow',(.052,.043,.032))]:
 m=bpy.data.materials.new(name)
 m.diffuse_color=(*c,1)
 mat.append(m)
V,F,M=[],[],[]
def prism(front,depth,tone):
 n=len(front);k=len(V)
 for off in [0,depth]:
  V.extend(((x+off)*100,-y*100,z*100) for x,y,z in front)
 F.extend([tuple(k+i for i in range(n)),tuple(k+n+i for i in reversed(range(n)))])
 for j in range(n):
  h=(j+1)%n;F.append((k+j,k+h,k+n+h,k+n+j))
 M.extend([tone]*(n+2))
def block(x,y,z,d,w,h,tone=0,rot=0):
 prism([(x,y+a*cos(rot)-b*sin(rot),z+b*cos(rot)+a*sin(rot)) for a,b in ((-w/2,-h/2),(w/2,-h/2),(w/2,h/2),(-w/2,h/2))],d,tone)
def ring(x,y,z,r,w,d,n,tone,start=0,end=2*pi,cut=.01,warp=0,broken=()):
 for i in range(n):
  if i in broken: continue
  a=start+(end-start)*(i+cut)/n;b=start+(end-start)*(i+1-cut)/n
  def at(t,v):return (x,y+cos(t)*v,z+sin(t)*v*(1.-warp*abs(cos(t))))
  prism([at(a,r),at(a,r+w),at(b,r+w),at(b,r)],d,tone)
def diamond(x,y,z,r,t):
 for i in range(4):
  a=pi*(i+.5)/2
  block(x,y+r*.707*cos(a),z+r*.707*sin(a),.142,r*1.45,r*.136,t,a+pi/2)
def bearing(x,y,z,r,teeth):
 ring(x,y,z,r*.78,r*.22,.44,teeth,1)
 ring(x-.068,y,z,r*.93,r*.032,.12,teeth,2)
 ring(x-.104,y,z,r*.16,r*.24,.66,24,2)
 for i in range(teeth):
  a=2*pi*i/teeth
  block(x+.04,y+r*cos(a),z+r*sin(a),.305,r*.17,r*2.64/teeth,1,a)
  if i%(teeth//8)==0:block(x+.05,y+r*.57*cos(a),z+r*.57*sin(a),.305,r*.6,.11*r,2,a)
 block(x-.22,y,z,.77,r*.32,r*.32,1,pi/4)
import json
cfg=json.loads((root/'Art/AncientHarbor/section.json').read_text())
def finish(name):
 mesh=bpy.data.meshes.new(name)
 mesh.from_pydata(V,[],F)
 for m in mat:mesh.materials.append(m)
 for p,t in zip(mesh.polygons,M):p.material_index=t
 bm=bmesh.new();bm.from_mesh(mesh)
 bmesh.ops.recalc_face_normals(bm,faces=bm.faces[:])
 bm.to_mesh(mesh);bm.free()
 obj=bpy.data.objects.new(name,mesh)
 scene.collection.objects.link(obj)
 bpy.context.view_layer.objects.active=obj
 bpy.ops.object.select_all(action='DESELECT')
 obj.select_set(True)
 mod=obj.modifiers.new('Hand dressed arrises','BEVEL')
 mod.width=1.48;mod.segments=2;mod.limit_method='ANGLE';mod.use_clamp_overlap=False
 # Keep the bevel smaller than relief and pointer widths.

 bpy.ops.object.modifier_apply(modifier=mod.name)
 uv=obj.data.uv_layers.new(name='BlockMeters')
 for poly in obj.data.polygons:
  n=poly.normal
  for j in poly.loop_indices:
   x,y,z=obj.data.vertices[obj.data.loops[j].vertex_index].co*.01
   uv.data[j].uv=((x if abs(n.x)<.71 else y),y if abs(n.z)>.71 else z)
 assert not obj.data.validate()
 if hasattr(obj.data,'use_auto_smooth'): obj.data.use_auto_smooth=True
 mod=obj.modifiers.new('Weighted corner normals','WEIGHTED_NORMAL')
 mod.keep_sharp=True
 bpy.ops.object.modifier_apply(modifier=mod.name)
 obj.data.calc_loop_triangles()
 print(name,len(obj.data.vertices),len(obj.data.loop_triangles),list(obj.dimensions))
 V.clear();F.clear();M.clear()
def wing(side,count,deck,cut):
    # Restart every bay from the same support spacing. Lintels survive
    # only when both springers remain. Faces look towards the dry lake.
    pitch=5*cfg['module']
    for i in range(count+1):
        y=side*(14.4+i*pitch)
        z=deck+3.21
        base=23.62 if side==1 else (17.89 if i>=2 else 24.07)
        if i==cut and side==-1:continue
        block(-.14,y,(base+z)*.5,6.87,1.86,z-base,3)
        for j in range(3):
            block(-.38-j*.151,y,z-.88+.328*j,6.92+.33*j,2.15+.32*j,.31,1 if j==1 else 0)
        for offset in (-.5,0,.5):
            block(-.51,y+offset,(base+z-.96)*.5,1.3,.38,z-base-.96)
        if side<0 and i==cut-1:
            # One fractured springer remains on the south end.
            for j in range(3):
                block(.04,y-1.25-.32*j,deck+2.97+.439*j,5.84,.95,.47,0,-.2*j)
            continue
        if i<count:
            partial=i==cut or (i==cut-1 and side==-1)
            center=y+side*pitch*.5
            if side<0 and i in (2,3):
                for j in range(4):
                    block(.93+j*.39,center,18.71+1.48*j,5.96,pitch-.035,1.445,3)
            else:
                block(.44,center,deck-1.78,6.81,pitch-.03,3.43,3)
            block(-.23,center,deck,7.63,pitch-.016,.48)
            if partial:
                gap=(range(0,12) if i==cut else range(4,15)) if side<0 else range(3,12)
            else:gap=[]
            ring(-.21,center,deck+3.,2.26,.87,6.9,15,0,0,pi,.019,.036,gap)
            ring(-.44,center,deck+3.,2.23,.146,.27,15,1,0,pi,.019,.036,gap)
            if not partial:
                block(-.44,center,deck+6.29,7.62,pitch-.02,.46)
                block(-.74,center,deck+6.66,8.07,pitch-.02,.24,1)
                for j in range(3):
                    block(-.32,center+(j-1)*2.125,deck+7.12,1.3,2.09,.64+rng.uniform(-.19,.12))
                if (i+side)%2:diamond(-.67,center,deck+5.6,.62,2)
            else:
                for j in range(5):
                    block(-.51+1.4*j,center+rng.uniform(-1.39,1.45),deck+.44,1.1,1.55,.52,0,rng.uniform(-.59,.37))
            for j in range(4):
                block(-.29,center-2.39+1.6*j,deck+.646,.43,.264,.86,1)
            block(-.31,center,deck+1.15,.51,pitch,.21,2)
    finish('West_Damaged' if side<0 else 'East_Spillway')

def court():
    # Funeral landing around the bell is left empty. Flush radial slabs
    # record water soundings, with a long inlay marking each half fathom.
    for i in range(48):
        a=2*pi*i/48;b=a+2*pi*.975/48
        if i in (7,8,19,29,30,31,37):continue
        for r,w,m in [(3.69,.72,0),(4.43,.09,1),(4.55,.11 if i%4 else .47,2)]:
            k=len(V)
            for z in [-.127,.033+rng.uniform(0,.008)]:
                for t,s in [(a,r),(b,r),(b,r+w),(a,r+w)]:
                    V.append(((27-64+cos(t)*s)*100,-sin(t)*s*100,100*z))
            F.extend((tuple(k+j for j in face) for face in [(0,1,2,3),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)]))
            M.extend([m]*6)
    finish('Bell_SoundingRing')
    # Stair repair sockets sit in the outsides of the course, leaving the
    # whole walking width free. Separate clamps and kick stones per tread.
    x=-7.2
    for i in range(40):
        run=.475+(1.1 if i in (12,25) else 0.)
        z=(i+1)*cfg['unloading']/40
        for side in [-1,1]:
            if i in (6,7,8,21,30,32,33) and side==1: continue
            y=-28.97+side*1.63
            block(x-64+.019,y,z-.113,run-.038,.242,.294,0)
            if i%4==0:
                block(x-64+.055,y,z+.055,.342,.246,.07,1)
                block(x-64+.116,y,z+.101,.09,.096,.044,2)
        x+=run
    assert abs(x-14.)<1e-6
    finish('Stair_KerbAndClamp')

# Origin X=64, base Z=0. The keystones carry a suspended spillway.
for j in range(4):
 ring(-.49-.22*j,0,14.3,8.94+.724*j,.71,2.44+.18*j,35+4*j,[0,3,0,0][j],0,pi,.016,.173,
      [29,30,31] if j==3 else [])
for j,r in enumerate([8.88,10.32,11.81]):
 ring(-1.24,0,14.3,r,.144,.187,54,1 if j!=1 else 2,0,pi,.006,.173)
for i in range(23):
 a=(i+.5)*pi/23
 y=11.21*cos(a);z=14.3+11.21*sin(a)*(1.-.173*abs(cos(a)))
 if i not in (14,15):diamond(-1.32,y,z,.339,1)
finish('Voussoirs')
# Rise out of a backplate embedded just inside the existing portal.
block(2.88,0,12.91,.20,16.28,11.54,4)
# Recessed bronze calendar. Teeth occupy separate depths from the original central disc.
bearing(1.46,0,12.92,4.74,64)
ring(1.24,0,12.92,5.294,.157,.32,72,2)
for j in range(48):
 a=j*pi/24
 block(1.076,5.58*cos(a),12.92+5.58*sin(a),.24,.43 if j%4==0 else .235,.077,2,a)
finish('Calendar')
for sign in [-1,1]:
 for j in range(7):
  y=sign*(1.08+j*1.17)
  for z,h in [(2.51,4.96),(6.03,1.95),(18.84,1.35)]:
   if z>18 and j>2:continue
   block(2.85,y,z,.28,1.13,h,1)
 finish('BronzeLeaves'+str(sign))
 for i in range(12):
  z=2.63+i*.95
  block(.18,sign*9.44,z,3.02,1.39,.923,0)
  block(.01,sign*8.96,z,.31,.198,.921,1)
  block(-.076,sign*9.42,z,.25,.74 if i%4==1 else .37,.085,2)
 y=sign*11.92
 # Each water tower rises from a battered buttress. West one lost its lantern.
 for k in range(11):
  z=15.21+1.58*k
  block(-1.17,y,z,7.6,4.35-.071*k,1.55,3)
  for j in [-1,0,1]:
   block(-1.71+.1*abs(j),y+.88*j,z,1.18,.614,1.574,0)
 for k in range(4):
  block(-1.65-.22*k,y,31.94+.42*k,7.9+.32*k,4.1+.45*k,.39,[0,1,0,0][k])
 for i in [-1,1]:
  for j in [0,1]:
   block(-1.64+5.25*j,y+i*1.775,35.29,1.07,1.15,3.86 if sign==1 else 3.12-.87*i)
 if sign==1:
  ring(-1.79,y,36.57,1.21,.63,6.68,13,0,0,pi)
  block(-2.08,y,38.73,7.39,5.74,.69)
  block(-1.69,y,39.29,6.27,4.62,.37,1)
  block(-1.36,y,39.87,5.66,3.51,.78)
  diamond(-1.84,y,41.37,1.42,2)
 else:
  for k in range(3):block(-1.28+k*1.38,y-1.678,37.23-k*.132,1.33,1.275,.524,0,-.19)
 bearing(-2.07,y,26.43,1.578,24)
 for j in range(8):
  block(-1.95,y,15.24+j*1.19,.4,.259,.99,1)
  block(-2.,y,15.24+j*1.19,.436,.71,.176,2)
 finish("GaugeTower"+str(sign))
 # Clamps and ceremonial water gauges bound the axis.
 for j in range(5):
  block(-1.44,sign*(3.68+1.13*j),27.82,1.794,1.079,2.48,0)
  diamond(-1.68,sign*(3.68+1.13*j),27.82,.497,1)
for i in range(3):
 block(-1.64-i*.17,0,29.27+i*.49,7.35+i*.21,20.89+i*.31,.47,[0,1,0][i])
for j in range(-4,5):
 if j%2==0:block(-1.43,j*2.22,31.42,6.37,1.14,2.22,0)
for j in range(-3,4,2):
 ring(-1.47,2.22*j,32.22,1.57,.67,6.57,12,0,0,pi)
block(-1.75,0,34.63,7.33,21.33,.49)
block(-2.07,0,35.03,7.69,21.94,.26,1)
for j in range(-7,8):
 block(-1.87,j*1.414,35.52,1.51,1.35,.683+rng.uniform(-.24,.26))
diamond(-2.29,0,27.28,2.12,2)
diamond(-2.31,0,27.28,1.41,1)
bearing(-2.53,0,27.28,.78,24)
finish('Lock_Crown')
def lanterns():
    # The viaduct keepers' lanterns occupy separate ridges. One open frame,
    # one roofed instrument gallery, one damaged annular transit.
    for i,(cx,y,w,h) in enumerate(cfg['watch']):
        x=cx-cfg['origin'];r=w*.345
        if i==4: continue
        high=6.3 if i%3==1 else 10.1
        z=h+3.2
        for side in [-1,1]:
            for k in [-1,1]:
                d=x+k*r
                block(d-.65,y+side*r,z+high*.45,1.3,1.64,high+1.,3)
                block(d-.91,y+side*r,z+high-.3,1.91,2.24,.72,0)
                block(d-.78,y+side*r,z+high+1.42,1.83,.49,2.5,1)
                block(d-.82,y+side*r,z+high+2.84,1.92,.67,.4,2)
        block(x-r-1.,y,z+high+.44,2*r+2,2*r+2.26,.84,0)
        block(x-r-1.47,y,z+high+1.13,2*r+2.64,2*r+3.18,.4,1)
        if i%3==1:
            for j in range(3):
                a=r-j*.68
                block(x-a,y,z+high+1.68+j*.84,2*a,a*2,.83,3)
        else:
            ring(x-.55,y,z+high*.48,r*.68,.51,1.1,24,2)
            block(x-.44,y,z+high*.52,.88,.19,high,1)
            diamond(x-1.1,y,z+high*.53,1.24,2)
        # Long drainage channels and bronze shoes interrupt the flat towers.
        for side in [-1,1]:
            for j in range(4):
                block(x-w*.555,y+side*w*.379,h-10.-3.61*j,.49,1.27,3.5,0)
                block(x-w*.577,y+side*w*.379,h-10.-3.61*j,.29,.232,3.57,1)
        finish('Watch_'+str(i))

def braces():
    for side in [-1,1]:
        for i in range(4):
            y=side*(1.12+2.11*i)
            for z in (1.13,4.54,6.59):
                block(2.71,y,z,.16,2.09,.175,4)
                for s in [-1,1]:
                    block(2.644,y+s*.773,z,.075,.102,.102,2,pi*.25)
            diamond(2.61,y,3.,.582,1)
        for j in range(3):
            y=side*(.29+.28*j)
            block(2.48+j*.062,y,3.97,.34,.19,7.5,4 if j else 1)
    finish('Sill_BronzeStraps')

lanterns()
braces()
for row in cfg['wings']:wing(*row)
court()
bpy.ops.object.select_all(action='SELECT')
bpy.ops.wm.save_as_mainfile(filepath=str(dst/'GaugeGate.blend'))
bpy.ops.export_scene.fbx(filepath=str(dst/'GaugeGate.fbx'),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',add_leaf_bones=False)
if '--preview' in sys.argv:
 scene.render.engine='CYCLES';scene.cycles.samples=5
 scene.render.resolution_x=760;scene.render.resolution_y=760;scene.render.resolution_percentage=100
 scene.world=bpy.data.worlds.new('Dawn')
 scene.world.color=(.39,.48,.68)
 bpy.ops.object.light_add(type='SUN')
 sun=bpy.context.object;sun.data.energy=4;sun.rotation_euler=Vector((.68,-.45,-.61)).to_track_quat('-Z','Y').to_euler()
 bpy.ops.object.camera_add(location=(-5680,1900,1160))
 scene.camera=bpy.context.object
 scene.camera.rotation_euler=(Vector((0,0,2080))-scene.camera.location).to_track_quat('-Z','Y').to_euler()
 scene.camera.data.lens=34;scene.camera.data.clip_end=20000
 scene.render.filepath=str(dst/'preview.png')
 bpy.ops.render.render(write_still=True)

 for name,eye,look in [('west',(-1760,3160,3050),(0,2630,2940)),('crown',(-690,-430,2510),(0,0,2840)),('front',(-8050,930,720),(0,0,1800))]:
  scene.camera.location=eye
  scene.camera.rotation_euler=(Vector(look)-scene.camera.location).to_track_quat('-Z','Y').to_euler()
  scene.render.filepath=str(dst/(name+'.png'))
  bpy.ops.render.render(write_still=True)
