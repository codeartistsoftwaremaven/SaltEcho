"""Build an independently editable third version alongside the supplied studies."""
import bpy,sys,random,math
import numpy as np
from pathlib import Path
from math import pi,sin,cos,sqrt,atan2
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Export017 import export,record
args=sys.argv[sys.argv.index('--')+1:]
out=Path(args[0])
out.mkdir(parents=True,exist_ok=False)
detail='detail' in args
tall='tower' in args
rng=random.Random(1747)
r=rng.uniform
a=next((i for i in bpy.data.scenes if i.name.startswith('A ')),None)
scene=bpy.data.scenes.new('C |  巨门初见   •   昆仑北麓')
bpy.context.window.scene=scene
scene.unit_settings.system='METRIC'
scene.world=bpy.data.worlds.new('C | High plateau')
scene.world.color=(.30,.39,.54)
names='Bed Sandstone Shale Basalt Salt Patina Bronze Snow Granite Light Hull Silk Lake Foam Rope Ink Timber Coursed'.split()
palette=['d8cfc2','a65b42','743e30','392f2a','ffefd7','496859','ca9046','f0f6ff','706c74','57cbef','24565a','76bdbf','3b87ae','91e6ff','9b6a42','323a40','603c28','99533e']
mats=[]
for i,h in enumerate(palette):
    mat=bpy.data.materials.new('C • '+names[i])
    mat['salt_id']=i
    mat.diffuse_color=tuple((v/255)**2.2 for v in bytes.fromhex(h))+(1.,)
    if i in (5,6,15):
        mat.metallic=.56
        mat.roughness=.36 if i!=15 else .12
    mats.append(mat)
groups={}
def folder(key):
    if key not in groups:
        group=bpy.data.collections.new('C | '+key)
        scene.collection.children.link(group)
        groups[key]=group
    return groups[key]

def mesh(region,name,xyz,faces,tones,shade):
    me=bpy.data.meshes.new(name)
    me.from_pydata(xyz,[],faces)
    for m in mats:me.materials.append(m)
    me.polygons.foreach_set('material_index',np.ascontiguousarray(tones,dtype=np.int32))
    me.attributes.new('Exposure','FLOAT','FACE').data.foreach_set('value',np.ascontiguousarray(shade,dtype='f'))
    me.update()
    ob=bpy.data.objects.new(name,me)
    folder(region).objects.link(ob)
    ob['region']=region
    return ob

for region in ('Strand','Landing'):
    data=np.fromfile(region+'.seed',record)
    xyz=data['xyz']
    if region=='Landing':
        # Pull back the cantilever at the bend. Preserve the low masonry, mark and the footprint.
        x0,y0,z0=xyz.transpose((2,0,1))
        mask=(x0>50)&(x0<55.6)&(y0>15)&(y0<35)&(z0>6)
        x0[mask]+=np.minimum(1.22,(55.6-x0[mask])*.38)*np.minimum(1,(z0[mask]-6)*.8)

    x,y,z=xyz.mean(axis=1).T
    free=np.ones(len(data),bool)
    areas=([('Salt pan',data['tone']==0),('Wreck',(x<3)&(x>-23)&(y>10)&(y<23)),('Forecourt · bell',(x>17)&(x<37)&(abs(y)<6)),('Canal & dock',x>52),('Lake edges',free)] if region=='Strand' else [('Forty risers',x<14),('Tally rooms',(x<31)&(y< -31)),('Winches & promenade',free)])
    for label,keep in areas:
        ii=np.where(keep&free)[0]
        free[ii]=False
        if not len(ii):continue
        vs,ix=np.unique(xyz[ii].reshape((-1,3)),axis=0,return_inverse=True)
        vs[:,1]*=-1
        mesh(region,label,vs.tolist(),ix.reshape((-1,3))[:,[0,2,1]].tolist(),data['tone'][ii],data['shade'][ii])

# Geometry is described in gameplay metres. Author in local cross sections, then turn the shore.
points=[];faces=[];tones=[];shade=[]
def solid(v,polys,mat,value=1.):
    start=len(points)
    points.extend((x,-y,z) for x,y,z in v)
    for p in polys:
        faces.append(tuple(j+start for j in reversed(p)))
        tones.append(mat)
        shade.append(value)
def finish(region,name):
    if not points:return
    o=mesh(region,name,points,faces,tones,shade)
    points.clear();faces.clear();tones.clear();shade.clear()
    return o
def beam(a,b,width,height,mat,level=1):
    x,y,z=a
    dx,dy,dz=(u-v for u,v in zip(b,a))
    h=atan2(dy,dx)
    angle=atan2(dz,math.hypot(dx,dy))
    u=(-sin(h)*width/2,cos(h)*width/2,0)
    v=(-cos(h)*sin(angle)*height/2,-sin(h)*sin(angle)*height/2,cos(angle)*height/2)
    knots=[tuple(t+i*s+j*k for t,s,k in zip(p,u,v)) for p in (a,b) for i,j in [(-1,-1),(1,-1),(1,1),(-1,1)]]
    solid(knots,[(3,2,1,0),(4,5,6,7)]+[(i,(i+1)%4,(i+1)%4+4,i+4) for i in range(4)],mat,level)
def box(x,y,z,w,d,h,m=1,l=1.):
    beam((x-w*.5,y,z),(x+w*.5,y,z),d,h,m,l)
def extrusion(x,width,cross,m,l=1.,side=False):
    n=len(cross)
    verts=[(x+d,y,z) if not side else (y,-x-d,z) for d in (-width/2,width/2) for y,z in cross]
    polys=[tuple(reversed(range(n))),tuple(range(n,n*2))]+[(i,(i+1)%n,(i+1)%n+n,i+n) for i in range(n)]
    solid(verts,polys,m,l)
def tor(x,y,z,radius,tube,m,side=False,n=48,g=8):
    v=[]
    for i in range(n):
        a=2*pi*i/n
        for j in range(g):
            b=2*pi*j/g
            h=radius+tube*cos(b)
            p=x+tube*sin(b)
            q=y+h*cos(a)
            v.append((p,q,z+h*sin(a)) if not side else (q,-p,z+h*sin(a)))
    solid(v,[(i*g+j,(i+1)%n*g+j,(i+1)%n*g+(j+1)%g,i*g+(j+1)%g) for i in range(n) for j in range(g)],m)
def band(x,y,w,d):
    box(x,y,8,w+.043,d+.042,.49,4,.82)
    box(x,y,8.49,w+.022,d+.021,.096,4,.55)
    if detail:
        for j in range(int(d*4)):
            h=r(.025,.27)**2*10
            box(x-w/2-.017,y+r(-d/2,d/2),7.8-h*.5,.035,r(.026,.119),h,4,r(.37,.9))

# Great lock. Deep arch, lintel, narrow calibrated meridian. The valve stays readable at 80 m.
H=30 if not tall else 35
spring=14 if not tall else 18
box(71,0,H*.5,7.4,20,H,2,.64)
for j in (-1,1):
    box(67,j*4.92,12.9,.94,9.81,25.8,3,.95)
    box(66.49,j*.09,12,.08,.11,24,6)
    box(66.32,j*9.68,7,1.92,.85,14,3)
    box(65.18,j*9.52,7,.52,.24,14,6)
    box(70,j*18,H/2,9.1,16,H,17)
    band(70,j*18,9.1,16)
box(70,-35,12,9.5,18,24,17)
band(70,-35,9.5,18)
band(66.49,0,.13,19.6)
box(69,0,(H+spring+10)*.5,7,20,H-spring-10,17)
for k in range(40):
    a1=k*pi/40;a2=(k+1)*pi/40
    def pt(a,h):
        return (h*cos(a),spring+h*sin(a))
    arch= [pt(a2,10),pt(a1,10),(10*cos(a1),spring+10.25),(10*cos(a2),spring+10.25)]
    extrusion(66.6,2.4,arch,17,.94)
    for i,(ra,rb,x,d) in enumerate([(9.05,9.4,65.54,1.96),(9.4,10.74,65.31,2.19),(10.74,11.18,65.04,2.65)]):
        extrusion(x+r(-.04,.04),d,[pt(a1+.001,ra),pt(a1+.001,rb),pt(a2-.001,rb),pt(a2-.001,ra)],1,r(.72,1))
for j in (-1,1):
    for k in range(2):
        y=j*(11.7+k*2.41)
        h=H+.91+(.7 if k==0 else -.3)+ (4 if tall else 0)
        box(65.27,y,h/2,3.12,2.11,h,1)
        box(64.61,y,h-.71,3.51,2.32,1.2,2)
        for g in (-1,0,1):
            box(63.69,y+g*.6,h*.47,.66,.39,h*.94,1)
        band(64.98,y,3.42,2.11)
    box(65.05,j*10.04,spring/2,2.74,1.83,spring,1)
    box(66,j*21.51,H-.35,2.68,12,1.09,2)
box(65.7,0,H-.36,2.44,23,1.08,1)
box(65.4,0,H-2.06,1.29,23,.38,2)
finish('Lock','01 | radial voussoirs • west shoulder & gnomon')
for radius,t in [(2.45,.061),(2.94,.157),(3.41,.061)]:
    tor(66.25,0,12.9,radius,t,6,n=90)
for i in range(32):
    ang=2*pi*i/32
    vec=lambda k:(66.19,k*cos(ang),12.9+k*sin(ang))
    beam(vec(3.44),vec(3.64 if i%4 else 3.98),.063,.078,6)
finish('Lock','02 | twin leaves • tide dial')
def hawse(x,y,zc,rd,side=False):
    tor(x,y,zc,rd,rd*.166,5,side)
    def support(t,u,v,w,d,h,m):
        if not side:box(t,u,v,w,d,h,m)
        else:box(u,-t,v,d,w,h,m)
    support(x+1.66,y,zc+.44,1.43,rd*2.37,rd*3.46,2)
    support(x+1.61,y,zc+rd*2.21,1.92,rd*2.63,.55,1)
    support(x+.59,y,zc+rd,1.35,.79,1.33,6)
    support(x+.21,y,zc+rd,.88,1.01,.94,5)
    support(x+.91,y,8,.12,rd*2.38,.49,4)
for y in [-31.,-20.,19.]:
    hawse(63.44,y,11.57,1.86)
finish('Lock','03 | three counterweighted anchors')
# Tally quay and caverns. Use a pointed profile with deep shadow pockets along the whole rock cut.
box(-4,-34.6,7,6,6.6,14,17)
band(-4,-34.6,6,6.6)
hawse(-9.19,-34.6,9.77,2.14)
finish('Berths','04 | foot of stair • high water')
def cavern(c,w,s,base,crest,depth):
    box(c,-depth-6,crest/2,2*w+3.1,3,crest,2,.68)
    box(c,-depth-4,s/2,2*w,1.7,s,3,.49)
    for sign in [-1,1]:
        box(c+sign*(w+.68),-depth-1,s/2,1.45,7,s,1)
        for i in range(13):
            def arch(f,d=0):
                return (c+sign*(w*cos(f*1.04)-w*f**4*cos(1.04)+d),s+w*(1.34*f+.18*f**2))
            p,q=arch(i/13),arch((i+1)/13)
            poly=[q,p,(p[0],crest),(q[0],crest)]
            banding=[q,p,arch(i/13,1.31),arch((i+1)/13,1.31)]
            for shape,center,wide,m in [(poly,depth+1,5.04,2),(banding,depth-.41+r(-.09,.09),4.23,1)]:
                extrusion(center,wide,shape if sign==1 else shape[::-1],m,r(.7,1),True)
        box(c+sign*(w+1),-depth+2.38,crest/2,.96,1.53,crest,2)
    box(c,-depth-.21,crest-.16,2*w+2.83,4.4,.66,1)
for k,(c,w,s,top,d) in enumerate([(-34,6.8,14,29,42),(-17,7.3,17,32,41.2),(1,8.1,18,36,40.4),(20.6,8.8,21,39,40.6),(41.3,9.1,20,37,41.9),(59,5.55,19,31,41)]):
    cavern(c,w,s,9,top,d)
    finish('Berths','05.%d | vaulted dry dock'%k)
# Limestone faults. Jagged horizontal slips repeat the lake level across a continuous wall.
def crag(x,y,t,w,d,h):
    n=15
    ang=[i*2*pi/n+r(-.08,.08) for i in range(n)]
    seed=[r(.89,1.08) for a0 in ang]
    levels=[-.6,3.4,7.72,8.28,h*.51,h*.79,h*.92,h]
    rows=[]
    for j,v in enumerate(levels):
        f=j/(len(levels)-1)
        scale=[1.13,1,.988,1,.94,.98,.81,.63][j]
        ring=[(x+t*f+w*(r(-.025,.025)+scale*g*cos(u)),y+d*(r(-.045,.045)+scale*g*sin(u)),v+(r(-.12,.13) if j in (2,3) else r(-.6,.63)*(1+f*1.67))) for u,g in zip(ang,seed)]
        if rows:
            for k in range(n):
                b=(k+1)%n
                solid([rows[-1][k],rows[-1][b],ring[b],ring[k]],[(0,1,2),(0,2,3)],4 if j==3 else 2 if k%4 else 1,r(.69,.96))
        rows.append(ring)
    solid(rows[-1],[tuple(range(n))],2)
for j in range(25):
    x=-52+5.56*j
    crag(x,-52,r(-1.5,2),6.5,9,r(34,49) if x>0 else r(24,42))
    crag(x,54,r(-2,2),7.3,9,r(25,43))
finish('Coast','06 | folded canyon • upper & lower contact')
for y in (-42,-37,-32,-28,-24,-19,-15,16,20,23,39,43):
    crag(71 if y<27 else 72.2,y,r(-1.6,1.6),5.14 if abs(y)<21 else 6.1,3.44,r(31,39)+(7 if tall else 0))
for j in range(6):
    crag(57,16.9+j*2.8,-.61,2.03,1.71,r(22,32))
finish('Coast','07 | split headland • north passage')
# Exposed glacial ridges with branching ravines
for layer in range(2):
    N=612
    rings=[]
    for k in range(24):
        f=k/23
        row=[]
        for i in range(N):
            ang=i*2*pi/N
            g=ang+layer*.31
            high=74+13*cos(g*7)+10*sin(g*15)+8*cos(g*34)+4*sin(g*63)+1.3*cos(g*179)+r(-1.4,1.4)
            high+=max(0,42-abs((ang-.101+pi)%(2*pi)-pi)*210,27-abs((ang+.227+pi)%(2*pi)-pi)*124)
            length=100+f*125+layer*116+8*cos(g*31+f)+4*sin(g*101-f*7)+r(-1.2,1.2)
            row.append((18+length*cos(ang),length*sin(ang),-14+(high+layer*64)*f+r(-3,3)))
        if rings:
            for i in range(N):
                b=(i+1)%N
                solid([rings[-1][i],row[i],row[b],rings[-1][b]],[(0,1,2),(0,2,3)],7 if row[i][2]>81+layer*50+11*sin(i*.75)+r(-10,13) else 8,r(.6,1))
        rings.append(row)
    finish('Kunlun','08.%d | snow line'%layer)
# Chain of shallow salt pans, away from the signal path.
for j in range(7):
    x0=-26+13*j
    old=None
    for i in range(154):
        x=x0+i*.083
        y=16-j*2.04+2.11*cos(x*.34)+.17*sin(x*2)+.08*sin(x*5.22)
        width=(.012+(2.84+1.18*sin(.091*i+j)+.33*cos(x*1.46)+.12*sin(i*.41))*sin(pi*i/154)**.64)*r(.973,1.036)
        h=.019+.0008*sin(2.14*x)
        row=[(x,y-width,h),(x,y+width,h+.001*sin(x))]
        if old:
            solid(old+row,[(0,2,3),(0,3,1)],15)
            for side in (1,0):
                t=side*2-1
                u,v=old[side],row[side]
                d=r(.036,.178)
                solid([u,v,(x,v[1]+d*t,.021),(u[0],u[1]+.059*t,.018)],[(0,1,2,3) if side else (3,2,1,0)],4,r(.41,1))
        old=row
for cx,cy,w,d in [(-1,7,4,.56),(21,-8,7.5,1.53),(38,-12,5,.72),(6,16,6,1.17),(35,14,10,1.53),(15,3,2,.67),(-17,9.1,3,.79)]:
    bank=[]
    for k in range(92):
        t=k*pi/46
        m=1+.089*sin(t*6)+.07*cos(t*13)+r(-.04,.04)
        bank.append((cx+w*m*cos(t),cy+d*m*sin(t),.021))
    solid([(cx,cy,.019)]+bank,[(0,j+1,(j+1)%92+1) for j in range(92)],15)
finish('Brine','09 | cut-off meanders')

if detail:
    from Stone017 import dress
    dress(globals())

# Fan deposits under the backs of the coastal scans. Do not span the playable pan.
for j in range(80):
    u=2*pi*j/80
    crag(28+105*cos(u)/max(abs(cos(u)),abs(sin(u))),64*sin(u)/max(abs(cos(u)),abs(sin(u))),-1,10.1,8.6,18.5+5.4*sin(3*u)+r(4,10))
finish('Kunlun','17 | outer foothills')
# Close the survey outside the physical coast. This inner talus apron is visible from above.
for i in range(150):
    u,v=(i*2*pi/150,(i+1)*2*pi/150)
    def ground(t,c):
        return (22+(78+c*73)*cos(t),(42+c*96)*sin(t),-1.9-c*13)
    solid([ground(u,0),ground(u,1),ground(v,1),ground(v,0)],[(0,1,2),(0,2,3)],8,.72)
finish('Kunlun','10 | piedmont apron')

# CAMERAS
from mathutils import Vector
rig=folder('Witness')
for m in (a.timeline_markers if a else []):
    if not m.camera:continue
    c=m.camera.copy()
    c.data=c.data.copy()
    c.animation_data_clear()
    rig.objects.link(c)
    marker=scene.timeline_markers.new(m.name,frame=m.frame)
    marker.camera=c
sun=bpy.data.lights.new('Apricot key','SUN')
sun.energy=4
sun.angle=.047
sun.color=(1,.774,.563)
lamp=bpy.data.objects.new('NW key',sun)
rig.objects.link(lamp)
lamp.rotation_euler=Vector((1,.55,-.54)).to_track_quat('-Z','Y').to_euler()
scene.render.engine='CYCLES'
scene.cycles.samples=10 if detail else 3
scene.cycles.max_bounces=2
scene.cycles.use_denoising=False
scene.render.resolution_percentage=100
scene.render.resolution_x,scene.render.resolution_y=(1536,864) if detail else (768,432)
scene.render.image_settings.file_format='JPEG'
scene.render.image_settings.quality=95
scene.view_settings.view_transform='AgX'
scene.frame_end=7
scene.frame_set(7)
bpy.context.view_layer.update()
print('Cameras',[(m.frame,m.camera.name) for m in scene.timeline_markers],flush=True)
if 'noexport' not in args:export(scene,out/'Harbor017')
if 'save' in args:
    from Survey017 import register_guides
    register_guides(scene)
    if a is None:
        # The private studies contribute only camera markers. Public previews use the replay rig.
        def witness(key,frame,hfov=None):
            cam=bpy.data.objects['UE • '+key]
            if hfov is not None:
                cam=cam.copy()
                cam.data=cam.data.copy()
                cam.data.angle=math.radians(hfov)
                rig.objects.link(cam)
            scene.timeline_markers.new(key,frame=frame).camera=cam
            return cam
        witness('start',1)
        witness('bow',2,62)
        witness('coast',3)
        witness('mooring',4)
        witness('overlook',5)
        atlas=witness('start',6,65)
        atlas.name='UE • atlas'
        atlas.location=(-74,-86,127)
        atlas.rotation_euler=(Vector((24,0,7.4))-atlas.location).to_track_quat('-Z','Y').to_euler()
        scene.camera=witness('bow',7)
        scene.frame_set(7)
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str((out/'SaltEcho_Master017.blend').absolute()),compress=True)
for frame in ([7,3,4,6,5,1,2] if detail else [7,3,6]):
    scene.frame_set(frame)
    scene.render.filepath=str((out/f'view-{frame}.jpg').absolute())
    bpy.ops.render.render(write_still=True,scene=scene.name)
