"""Blender 4.3.2. Retain the four comparison scenes and build a separate E master."""
import bpy, math, random, sys, hashlib, json
import numpy as np
from math import pi, cos, sin, exp, atan2
from pathlib import Path
from mathutils import Vector
tools=Path(__file__).resolve().parent
sys.path.insert(0,str(tools))
from Export017 import export
from ShorePrimitives import primitives

args=sys.argv[sys.argv.index('--')+1:]
out=Path(args[0]).resolve()
out.mkdir(parents=True,exist_ok=False)
base,=[s for s in bpy.data.scenes if s.name.startswith('D |')]
scene=bpy.data.scenes.new('E | 岁月的痕迹  •  北岸盐迹')
bpy.context.window.scene=scene
scene.unit_settings.system='METRIC'
scene.world=base.world.copy()
r=random.Random(190129).uniform
mats,folder,mesh,solid,finish,beam,box,extrude,tor,band=primitives(scene,'E',r)

def wear_treads(data):
    # Deform all coincident seam vertices by the same amount. Leave
    # the four wooden repairs and both kerbs on the surveyed datums.
    for v in data.vertices:
        x,y,z=v.co
        if not (-7.2<x<14. and abs(y-28.97)<1.26 and z>0):continue
        i=round(z*40/9.55)-1
        if i<0 or i>=40 or i in (16,17,31,32):continue
        start=-7.2+.475*i+1.1*((i>12)+(i>25))
        d=.475+1.1*(i in (12,25))
        if start<x<start+d and abs(z-.23875*(i+1))<.054:
            path=y-28.97-.17*sin(.64*i)
            v.co.z-=(.012+.014*exp(-8*(x-start)))*exp(-2.8*path*path)

# D was a survey of the volume. Keep the base and all collision datums.
# Work only on the detached copies. Soften peaks to leave sky in the 62° frame.
for obj in base.objects:
    key=obj.get('region')
    if not key:continue
    e=obj.copy()
    e.data=obj.data.copy()
    e.name='E '+obj.name[2:]
    folder(key).objects.link(e)
    if 'glacial fans' in obj.name:
        data=e.data
        for v in data.vertices:
            x,y,z=v.co
            a=atan2(-y,x)
            k=max(0,z/355.)
            t=sin(5*a+z*.026)+.39*cos(14*a+z*.028)+.22*sin(47*a-z*.04)
            v.co.z=z*(1.-.092*max(0,cos(a+.17))**8+.032*t)+k*1.65*sin(146*a+.12*z)
            v.co.x+=k*(12*t+3*cos(124*a+.077*z))
        data.update()
        # Dark rock spurs interrupt the ice instead of a flat white cap.
        val=data.attributes['Exposure'].data
        for p in data.polygons:
            x,y,z=p.center
            a=atan2(-y,x)
            bare=.59*sin(82*a+z*.03)+.28*cos(235*a-.11*z)+.25*sin(387*a+z*.047)
            if p.material_index==7:
                if bare>.45 and z<274:p.material_index=8
                val[p.index].value=max(.26,.78-.23*bare)
    if 'sedimentary crown' in obj.name or 'jointed south' in obj.name:
        for v in e.data.vertices:
            x,y,z=v.co
            if z<12:continue
            v.co.z-=max(0,z-23)*(.51+.22*sin(.37*y+.212*x))
            v.co.x+=.48*sin(.8*y+z*.19)
    if 'Forty risers' in obj.name:
        wear_treads(e.data)

# CC0 photogrammetry. Local FBX +Y recedes into the rock. Use authored
# LODs only, and instance fitted duplicates in the construction view.
library=tools.parent/'Art'/'Patina'
assets=json.loads((library/'manifest.json').read_text())
templates={}
for stem,item in assets.items():
    f=library/(stem+'.fbx')
    assert hashlib.sha256(f.read_bytes()).hexdigest()==item['sha256'],stem
    bpy.ops.import_scene.fbx(filepath=str(f),use_image_search=False)
    for o in list(bpy.context.selected_objects):
        if o.type=='MESH' and (o.name.endswith('LOD3') or stem=='rock_face_01'):
            m=o.data
            v=np.array([q.co[:] for q in m.vertices])
            v=(v-v.min(axis=0))/np.ptp(v,axis=0)
            fcs=[tuple(q.vertices[:]) for q in m.polygons]
            templates[stem]=v,fcs
        bpy.data.objects.remove(o,do_unlink=True)

def bank(stem,name,x,y,z,width,depth,height,angle,flip=False):
    # Turn normals toward the salt pan. Wall toes are buried inside the
    # existing shelf rather than covering the paths with unwalkable debris.
    v,fac=templates[stem]
    along=(v[:,0]-.5)*width*(-1 if flip else 1)
    h=v[:,2]
    b=(v[:,1]-.3)*depth
    t=math.radians(angle)
    xyz=np.array([x+cos(t)*b+sin(t)*along,-y-sin(t)*b+cos(t)*along,z+h*height]).T
    mids=xyz[np.asarray(fac)].mean(axis=1)
    phase=mids[:,2]+.13*mids[:,0]+.048*mids[:,1]
    exposure=np.clip(.75+.095*np.sin(phase*1.4)+.043*np.cos(phase*4.7)+.05*np.sin(phase*.49),.49,1.)
    level=np.abs(mids[:,2]-8+.08*np.sin(mids[:,0]))
    tones=np.where(level<.22,4,2)
    ob=mesh('Coast','E • '+name,xyz.tolist(),fac if flip else [p[::-1] for p in fac],tones,exposure)
    ob['CC0']=assets[stem]['source']
    ob['lod']=3 if stem=='mountainside' else 0

# Station, angle and silhouette are individually fitted to the masonry.
for i,location in enumerate([
    (71,-32,15,24,12,24,8),(72,-19,22,20,10,15,-11),
    (72,17,17,19,11,20,2),(58.9,23,14,12,6,19,12),
    (69,48,4,18,12,29,9),(33,49,3,26,12,30,89),
    (6,50,4,34,12,24,74),(-22,49,4,28,10,28,99),
    (-41,-45,5,27,10,25,-77),(-13,-44,22,25,10,13,-98),
    (16,-44,26,32,11,18,-90),(45,-45,27,25,10,12,-83)]):
    bank('mountainside','scarp %02d'%i,*location,flip=i%3==1)
for i,location in enumerate([
    (-27,46,-1.14,30,18,16,87),(-1,47,-1.2,32,15,18,98),
    (32,47,-1.5,27,13,21,78),(-43,-42,-1,20,14,15,-73),
    (54,44,-1,22,11,15,114),(56,20,13.5,10,5,13,10)]):
    bank('rock_face_01','talus %02d'%i,*location,flip=i%2==0)

# Tide witnesses. Each bracket carries a counterweight, tie plates,
# streaks of mineral wash and a fragmentary carved ferry register.
def curtain(x,y,z,width,drop,tone,value):
    # Make paired edges rather than a single triangle to keep curved runs.
    q=y
    for t in [0,.18,.37,.69,1]:
        q+=r(-.20,.20)*width
        w=(1.-t*.97)*width
        now=[(x,q+sign*w*.5,z-drop*t) for sign in (-1,1)]
        if t:solid(prev+now,[(0,2,3,1)],tone,value)
        prev=now

def stamp(x,y,z,scale,weather):
    def chisel(line,d,m):
        path=[(x,y+u*scale,z+v*scale) for u,v in line]
        for i,(a,b) in enumerate(zip(path,path[1:])):
            if not (weather and i==0):beam(a,b,d*scale,d*scale,m,.68 if m==2 else .86)
    chisel([(-1,.09),(-.68,-.21),(.61,-.21),(1,.09)],.088,2)
    chisel([(-.8,-.013),(.77,-.013)],.055,1)
    chisel([(0,.044),(0,.92),(-.57,.17),(0,.17)],.067,1)
    chisel([(.34,.42),(.51,.61),(.68,.42),(.51,.23),(.34,.42)],.05,2)
    for i in range(2):
        chisel([(-.84,-.35-i*.14),(-.25,-.31-i*.14),(.18,-.383-i*.14),(.84,-.31-i*.14)],.041,2)

for idx,(xp,c,z,d) in enumerate([(-9.19,-34.6,9.77,2.14),(63.44,-31,11.57,1.86),
                                  (63.44,-20,11.57,1.86),(63.44,19,11.57,1.86)]):
    house=xp+.945
    for side in [-1,1]:
        edge=c+side*d*.992
        for k in range(3):
            box(house-.048,edge,z+.6+k*.29,.125,.21,.07,6,.47)
        for i in range(16):
            q=r(-.85,.85)
            curtain(house-.019-i*.00024,edge+q*.265,z+1.02,
                    r(.04,.16),r(.55,1.6)*(2-abs(q)),5 if i%5 else 3,r(.19,.43))
        for k in range(6):
            y=c+side*(.54+.197*k)
            curtain(house-.028-k*.0004,y,z-d+.48,.145,r(.34,1.21),5,r(.36,.69))
    # Narrow break, brine crystals and a rust streak at the missing dowel.
    for i in range(37):
        q=c+r(-2.,2.)
        curtain(house-.174-i*.0007,q,8.14,r(.038,.16),.33+r(0,1)**3*.97,4,r(.44,.92))
    for i in range(9):
        y0=c-1.17+.214*i
        beam((house-.071,y0,8.11),(house-.08,y0+.13,8.17),.17,.11,4,.71)
    finish('Lock' if idx else 'Berths','E • oxidised bracket %02d'%idx)

# Chip and patch a shallow relief in the broad west spandrel. Inlaid prow,
# broken rhombus and tide steps follow the signs from the gauge.
for side in (-1,1):
    q=side*20.37
    for i in range(6):
        if side<0 and i==1:continue
        y=q-4.55+(i+.5)*1.515
        box(64.86+r(-.034,.018),y,19.42,.71,1.498,2.88,17,r(.56,.84))
        if i==4:box(64.465,y,20.34,.15,.55,.32,1,.67)
    for z in (17.87,20.96):
        box(64.72,q,z,.86,9.34,.24,1,.87)
    for k in range(3):stamp(64.493,q+side*(k-1)*2.86,19.1,1.19,k==0)
    for k in range(29):
        y=q+r(-4.4,4.4)
        curtain(64.433-k*.0004,y,20.86,r(.04,.25),r(.17,.68),2,.42)
    for y in (11.7,14.11):
        for k in range(12):
            u=side*y+r(-.59,.69)
            curtain(63.158-k*.00051,u,8.22,r(.17,.34),r(.5,1.27),4,r(.47,.84))
    # Long diagonal structural shear under a cracked bonding stone.
    path=[(q-3.83,20.84),(q-3.79,20.37),(q-3.55,20.06),(q-3.72,19.75),
          (q-3.66,19.37),(q-3.23,19.11),(q-2.81,18.36),(q-2.69,18.02)]
    for a,b in zip(path,path[1:]):beam((64.45,*a),(64.45,*b),.052,.058,3,.44)
    for y,z in (path[2],path[5]):
        box(64.414,y,z,.18,.454,.084,5,.56)
        for k in (-1,1):box(64.318,y+.19*k,z,.093,.114,.16,6,.42)
finish('Lock','E • shipwright frieze and bronze repairs')

# Lower third of the stair pier and parapet. The boat carving is large
# enough to read from the ground, beside the start of the worn treads.
stamp(-8.49,-34.6,3.18,1.43,True)
for i in range(52):
    q=r(-37.,-32.2)
    curtain(-8.526-i*.0002,q,5.51,r(.03,.13),r(.14,1.01),2,r(.29,.64))
for z in (1.95,4.88):
    for j in range(3):
        box(-8.539,-36.25+j*1.63,z,.18,1.605,.101,1,.67)
finish('Berths','E • labourers pier • low relief')

# Splinters and radial checks follow the axis of the spar, including two
# loose tongues peeling away from the band. The grip is outboard of Lin.
U=Vector((.65,-5.1,3.51))
V=U.cross(Vector((0,0,1))).normalized()
N=U.normalized().cross(V)
def rind(t,a,offset=0.):
    return Vector((-10.29,17.66,1.47))+t*U+(.166-.039*t+offset)*(cos(a)*V+sin(a)*N)
for i in range(32):
    a=i*.77
    t=r(.13,.88)
    end=min(.941,t+r(.03,.35))
    for j in range(3):
        k=t+(end-t)*j/3
        beam(rind(k,a,.003),rind(k+(end-t)/3,a+.028,.005),.007,r(.006,.019),3 if i%4 else 14,.51)
        a+=.028
for i in range(19):
    a=i*.62
    p=r(.35,.87)
    solid([rind(p,a),rind(p,a+.22),rind(p+.05,a+.1,.032),rind(p+.145,a+.14,r(.045,.122))],
          [(0,1,2),(0,2,3),(1,3,2),(0,3,1)],16 if i%3 else 14,r(.38,.81))
for i in range(16):
    a=i*2*pi/16
    pt=lambda z:(-10.91+.174*cos(a),20.13+.174*sin(a),z)
    beam(pt(3.34),pt(r(3.46,3.66)),.012,.018,3,.34)
    v=Vector((cos(a),sin(a),0))
    beam(Vector(pt(3.679))+v*.026,Vector(pt(3.679))+v*.054,.027,.032,5,.55)
for j in range(11):
    # Fractured end grain, outboard end of the sprung bow planks.
    x=-11.03+j*.222
    z=2.2-.055*j
    for i in range(6):
        a=x+i*.032
        b=19.77+r(-.1,.12)
        solid([(a,b,z),(a+.052,b,z),(a,b,z-.102),(a+.024,b+r(.15,.6),z+r(-.1,.05))],
              [(0,2,1),(0,1,3),(1,2,3),(2,0,3)],16,r(.42,.88))
finish('Berths','E • ripped scarf and exposed end grain')

# Halite grows in cubic clusters on damp lee edges. Lower, flaking skirts
# and two drag scars fan out toward the grounded forefoot, not the player.
def halite(x,y,z,scale,count):
    for i in range(count):
        a=r(-pi,pi)
        u=scale*r(.18,1.12)
        w=scale*r(.033,.125)*(1.2-u*.5/scale)
        c=x+u*cos(a)
        d=y+.52*u*sin(a)
        h=w*r(.6,1.8)
        beam((c,d,z-.018),(c+.34*h*cos(a),d+.32*h*sin(a),z+h),w,w*.96,
             4 if i%5 else 8,r(.68,.99))
for x,y,s in [(-10.5,19.84,1.6),(-9,19.71,1.1),(-14.6,18.31,2.),(-9.2,16.32,.94),
              (-9.,-32.8,1.34),(-9.2,-35.8,1.57),(-7.33,-30.96,.84),
              (-4.4,-26.98,1.01),(1.2,-26.83,.8),(6,-26.99,.63)]:
    halite(x,y,.005,s,68)
for k in (-1,1):
    for i in range(104):
        def drag(t,y,z):
            return (-14.7-9*t,17.3+1.32*t+.51*k*(1.-.71*t)+y*k+.04*sin(17*t),z)
        t=i/104
        if r(0,1)<.08+.43*t:continue
        w=r(.043,.159)*(1.-t*.72)
        end=t+r(.004,.00955)
        h=.03+r(.006,.063)*(1.-t)
        solid([drag(t,.0,.009),drag(end,.0,.009),drag(end,w,.016),drag(t,w,.012)],
              [(0,1,2,3)],8,r(.53,.83))
        solid([drag(t,w,.004),drag(end,w,.005),drag(end,w*1.4,h),drag(t,w*1.4,h*.8),
               drag(end,w*2.9,-.012),drag(t,w*2.9,-.014)],[(0,1,2,3),(3,2,4,5)],4,r(.6,.98))
finish('Strand','E • grounding scars and lee halite')

# A hairline tongue of brine behind the wreck, with irregular caustic edges.
for i,(x,y,l,w,z) in enumerate([(-20,10.3,6,.82,.016),(-3.,11.04,6.4,1.87,.0221),
                                (10,6.6,8.3,1.11,.0175),(34,-6.5,4,.81,.0162)]):
    for j in range(110):
        t=j/109
        a=x+l*(2*t-1)
        b=y+w*.18*sin(t*21)-.27*l*(2*t-1)
        d=w*(.004+sin(pi*t)**.75*(.59+.19*sin(t*19)+.12*cos(t*52)+r(-.109,.125)))
        row=[(a,b+k*d,z+r(-.0012,.0012)) for k in (-1,1)]
        if j:solid(prev+row,[(0,2,3,1)],15,r(.85,.98))
        prev=row
finish('Brine','E • capillary tongues')

# Copy D's camera transforms, never its experimental hidden reference planes.
rig=folder('Photometry')
for src in base.objects:
    if src.type=='LIGHT':
        l=src.copy()
        l.data=src.data.copy()
        rig.objects.link(l)
for m in base.timeline_markers:
    if not m.camera or not 1<=m.frame<=9:continue
    cam=m.camera.copy()
    cam.data=cam.data.copy()
    cam.name='E • %02d • '%m.frame+m.name
    rig.objects.link(cam)
    if m.frame==2:
        yaw,tilt=map(math.radians,(18.96,3.3))
        cam.rotation_euler=Vector((cos(tilt)*cos(yaw),cos(tilt)*sin(yaw),sin(tilt))).to_track_quat('-Z','Y').to_euler()
    scene.timeline_markers.new(m.name,frame=m.frame).camera=cam
scene.frame_end=9
scene.frame_set(2)
scene.camera=next(m.camera for m in scene.timeline_markers if m.frame==2)
scene.render.engine='CYCLES'
scene.cycles.samples=4
scene.cycles.max_bounces=2
scene.cycles.use_denoising=False
scene.render.resolution_x,scene.render.resolution_y=1440,810
scene.render.resolution_percentage=100
scene.render.image_settings.file_format='JPEG'
scene.render.image_settings.quality=94
scene.view_settings.view_transform='AgX'
export(scene,out/'Harbor019')
if 'final' in args:
    bpy.ops.wm.save_as_mainfile(filepath=str(out/'SaltEcho_Master019.blend'),compress=True)
    for frame in [2,3,9,4,5,6,1,7,8]:
        scene.frame_set(frame)
        scene.camera=next(m.camera for m in scene.timeline_markers if m.frame==frame)
        scene.render.filepath=str(out/('view-%d.jpg'%frame))
        bpy.ops.render.render(write_still=True,scene=scene.name)
