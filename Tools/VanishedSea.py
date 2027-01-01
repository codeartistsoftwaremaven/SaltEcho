"""Blender 4.3: evolve an intact C study into D, in gameplay metres."""
import bpy, math, sys, random
from math import pi, cos, sin, atan2, sqrt
from pathlib import Path
import numpy as np
from mathutils import Vector
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Export017 import export
from Survey017 import register_guides
args=sys.argv[sys.argv.index('--')+1:]
out=Path(args[0]).resolve()
out.mkdir(parents=True, exist_ok=False)
base=next(s for s in bpy.data.scenes if s.name.startswith('C |'))
scene=bpy.data.scenes.new('D | 消失的海  •  昆仑北岸')
bpy.context.window.scene=scene
scene.unit_settings.system='METRIC'
scene.world=base.world.copy()
rng=random.Random(18002)
r=rng.uniform
from ShorePrimitives import primitives
mats,folder,mesh,solid,finish,beam,box,extrusion,tor,band=primitives(scene,'D',r)

# Separate datablocks keep C directly comparable after editing D.
for original in base.objects:
    part=original.get('region')
    if not part or part=='Kunlun':continue
    if part=='Coast' and not original.name.startswith('15 |'):continue
    if original.name.startswith('16 |'):continue
    ob=original.copy()
    ob.data=original.data.copy()
    ob.name='D '+original.name
    folder(part).objects.link(ob)
    if original.name.startswith(('Lake edges','Wreck','Canal & dock','15 |')):
        import bmesh
        bm=bmesh.new()
        bm.from_mesh(ob.data)
        discard=[]
        for f in bm.faces:
            x,y,z=f.calc_center_median()
            y=-y
            if part=='Coast':
                if x < -10:discard.append(f)
            elif any(v.co.x< -39 for v in f.verts) or x< -39 or (x< -9 and y>38) or (y< -42 and x< -21):
                discard.append(f)
            elif 15.85<x<18.14 and abs(y+3.77)<3.1 and z<3.9:
                # The cargo ledger remains readable up close. Oxidise its
                # frame rather than giving it the contrast of the central dial.
                if f.material_index==5:f.material_index=3
                elif f.material_index==6 and z>2.81:f.material_index=2
            elif original.name.startswith('Wreck') and f.material_index in (2,3):
                f.material_index=16
        bmesh.ops.delete(bm,geom=discard,context='FACES')
        bm.to_mesh(ob.data)
        bm.free()

# Inclined bedding, shelf break and fault scarps. Keep the crests uncorrelated
# with the cadence of the masonry. Coordinates below follow its BACK edge.
def bluff(x,y,rx,ry,h,base=-1.,salt=True,near=True):
    count=11 if near else 8
    lean,roll,grade=r(-.36,.36),r(-.23,.23),r(-.18,.18)
    phase=r(0,6)
    cut=[((i+r(-.21,.21))*2*pi/count,r(.87,1.06)) for i in range(count)]
    levels=[base]
    for i in range(1,12 if near else 6):
        a=base+(h-base)*(i+r(-.32,.32))/(12 if near else 6)
        if salt and abs(a-8)<1.4:continue
        levels.append(a)
    wet=salt and base<5 and h>10
    if wet:levels.extend([7.75,8.21])
    levels.append(h)
    rows=[]
    for j,z in enumerate(sorted(levels)):
        p=(z-base)/(h-base)
        lip=r(-.045,.082)
        bed=r(.73,.97)
        for edge in range(1 if z in (base,h,7.75,8.21) or not near else 2):
            now=[]
            for a,b in cut:
                scale=(1-.27*p**3+lip-.058*edge)*b
                X=rx*(p*lean+cos(a)*scale)
                Y=ry*(p*roll+sin(a)*scale)
                offset=(cos(a*2+phase)*.42+sin(a*3+phase)*.35+grade*X)*(.33+.6*p)
                if z==h:offset+=h*.048*sin(a+phase)+r(-.72,.72)
                if wet and z in (7.75,8.21):offset=r(-.093,.074)
                now.append((x+X,y+Y,z+offset+edge*.13))
            if rows:
                for k,v in enumerate(now):
                    prev=rows[-1]
                    face=[prev[k-1],prev[k],v,now[k-1]]
                    m=4 if wet and z==8.21 else (3 if edge else 2 if j%4 else 1)
                    solid(face,[(0,1,2),(0,2,3)],m,bed*r(.89,1.08))
            rows.append(now)
    solid(rows[-1],[tuple(range(count))],2)
    solid(rows[0],[tuple(reversed(range(count)))],2)

for i in range(26):
    x=-52+i*5.65
    bluff(x,-54+r(-1,1),r(5,9),8.4,34+6*cos(i*.67)+r(-4,5)+.069*x)
    if x> -7:bluff(x,55+r(-1,2),r(6,8),8.1,29+5*sin(i*.51)+r(-5,4))
finish('Coast','D 01 • sedimentary crown')
for y,h in [(-43,38),(-38,34),(-33,41),(-28,36),(-22,34),(-17,40),(-13,33),(15,34),(19,39),(23,32),(40,31),(45,34)]:
    bluff(73,y,r(5,7),3.7,h)
for i in range(6):
    bluff(57,17+2.72*i,1.85,1.68,25+sin(i)*3+r(-2,1))
finish('Coast','D 02 • jointed south spillway')
# Salt lake. A dry, continuous apron with wet channels. Remain below
# the original walkable top; no double surfaces in the playable rectangle.
for i in range(144):
    def shore(j,d):
        t=j*pi/72
        return (d*cos(t),d*sin(t),-.048 if d<100 else -.29)
    solid([shore(i,27),shore(i,810),shore(i+1,810),shore(i+1,27)],[(0,1,2,3)],4,.72)
finish('Kunlun','D 03 • playa, far reach')
def pool(x,y,length,width,phi,z):
    def lift(u,v,h):
        return (x+cos(phi)*u-sin(phi)*v,y+sin(phi)*u+cos(phi)*v,h)
    prev=None
    for i in range(101):
        f=i/100
        u=length*(f*2-1)
        v=width*(.16*sin(f*9)+.11*cos(f*21)+.02*sin(f*114))
        w=width*(.001+sin(f*pi)**.68*(.73+.22*sin(13*f)+.09*cos(33*f)+r(-.055,.055)))
        row=[lift(u,v+w*k,z) for k in (-1,1)]
        if prev:solid(prev+row,[(0,2,3,1)],15)
        prev=row
for i in range(32):
    pool(r(-479,-87),r(-200,285),r(15,79),r(2,11),r(-.6,.8),-.036+.0007*i)
pool(-51,4,25,3.6,1.26,.011)
pool(-33,15,9,.88,.43,.012)
pool(39,-1.9,11.1,3.28,-.19,.014)
pool(17,10,9.9,2.8,-.32,.015)
finish('Brine','D 04 • receding tide')

# A line of split levees marks the historical limit of the walkable pan.
for x,lo,hi in [(-41,-43,-21),(-45.5,11,37),(-52,-21,11)]:
    for j in range(lo,hi,2):
        bluff(x-1.75,j+1,1.62,2.28,r(.39,.82),-.54,False,False)
    for j in range(lo,hi,4):
        h=r(.59,1.92)
        beam((x-.29,j,0),(x-.4,j+.11,h),.26,.24,16)
        if j+4<hi and r(0,1)>.37:
            beam((x-.41,j,.59),(x-.4,j+4,.74),.16,.19,16,.76)
for x in range(-45,-9,3):
    bluff(x,47.81,3.2,1.89,r(.64,1.35),-.4,False,False)
finish('Berths','D 05 • breached salt levees')
# Ruined offshore jetties, not copies of the front facade.
for x,y,n,scale in [(-78,-29,4,1.),(-142,-39,7,1.15),(-251,-44,6,1.5),
                     (-397,-70,9,1.62),(-127,54,6,1.14),(-316,100,6,1.33)]:
    for j in range(n):
        X=x-j*8*scale
        Y=y-(j**1.2)*.7*scale
        intact=r(0,1)>.34
        h=9.2 if intact else r(1.8,6.67)
        box(X,Y,h*.5-1,3.65*scale,5.38,h+2,1)
        if intact:
            box(X,Y,8,3.81*scale,5.47,.43,4)
            box(X,Y,h,4.53*scale,5.84,1.11,17)
        if j and intact and last:
            beam((X,Y,h+1),(X+8*scale,oldY,h+1),4.88,1.49,2)
            if j==2:
                beam((X,Y,h),(X-.6,Y,22.3),.77,1.18,16)
                beam((X+.71,Y,16),(X-5.6,Y,21.8),.56,.67,16)
        elif j and last:
            beam((X+6*scale,oldY,9.69),(X+1.7,Y,h*.76),2.72,.73,2)
        last,oldY=intact,Y
    # Intact end anchorage and broken hoist, silhouetted against the lake.
    box(x,y,5.74,4.8,7.3,13.1,17)
    box(x,y,8,4.86,7.38,.43,4)
    if n>4:
        top=13+6*scale
        beam((x,y,11),(x-.23,y,top),1.09,1.19,16)
        beam((x,y,top-5),(x-.4,y-8,top+2),.61,.88,16)
        beam((x,y,top),(x-.4,y-8,top+2),.16,.19,14)
        beam((x-.4,y-8,top+2),(x-.4,y-8,top-5),.13,.14,14)
    for j in range(n*2):
        bluff(x+r(-n*8*scale,9),y+r(-12,12),r(1,5),r(2,7),r(.51,3.17),-2,False,False)
finish('Berths','D 06 • salt road and deserted piers')
for k in range(26):
    ratio=1+k*.062
    bluff(-57-16*k,-59-5.6*k,18*ratio,12*ratio,(29+sin(k*.86)*9+r(-3,4))*ratio,-6,True,False)
finish('Coast','D 07 • vanishing shore')

# Braided gullies on continuous slopes. The foot and crest vary independently,
# and the two ends taper into a hanging valley rather than a row of cones.
def escarpment(origin,axis,normal,span,height,width,phase):
    count=max(72,int(span*.64))
    for k in range(25):
        t=k/24
        h=sin(pi*t)**1.65
        row=[]
        for j in range(count+1):
            u=j/count
            m=u*span
            bend=.29*sin(11*u+phase)+.144*cos(32*u)+.078*sin(53*u+phase)
            a=m+3.1*sin(u*18+t*4)+sin(47*u-t*7)
            g=.095*abs(sin(.29*a))+.037*sin(a*.91+2*t)+.027*cos(a*1.6)
            lifetime=min(1.,(u*12)**.67,((1.-u)*10)**.67)
            b=(t+(g-.1)*.39+.021*sin(39*u))*width
            z=(.85+bend+g+r(-.027,.027))*h*height*lifetime-.63
            row.append((origin[0]+m*axis[0]+b*normal[0],origin[1]+m*axis[1]+b*normal[1],z))
        if k:
            for j in range(1,count+1):
                quad=[prev[j-1],prev[j],row[j],row[j-1]]
                if axis[0]*normal[1]<axis[1]*normal[0]:quad.reverse()
                solid(quad,[(0,1,2),(0,2,3)],8 if k<4 or k>21 else 2,r(.56,.81))
        prev=row
escarpment((-74,-55),(1,0),(0,-1),220,36,97,2)
escarpment((-29,54),(1,0),(0,1),175,42,86,1)
escarpment((105,-127),(0,1),(1,0),292,39,102,3)
escarpment((-33,-46),(-1,-.26),(0,-1),505,73,146,.21)
escarpment((2,75),(-1,.28),(0,1),350,16,116,1.1)
finish('Coast','D 11 • alluvial apron')
# Individual detached ledges and small salt escarpments. Stay behind
# the collision limits, without forming a second parapet at the horizon.
for x,y,n in [(-12,47,10),(-47,-32,7),(-50,29,8),(-18,-48,11)]:
    for j in range(n):
        X=x+r(-1.3,1.5) if x<-30 else x+j*r(-1.1,1.1)
        Y=y+r(-6,6)
        bluff(X,Y,r(1.38,3.9),r(1.3,3.5),r(.78,3.69),-2,False,False)
finish('Coast','D 12 • detached blocks')
# Angular profiles are continuous across the west seam. Warp the horizontal
# coordinate across ridges to let several gullies converge in the snowfields.
def fold(t):
    return 2*abs(t-math.floor(t)-.5)-.5
def ridge(t,layer):
    c=cos(t+.135)
    main=max(0,1-abs(sin(t+.185))*3.05) if c>0 else 0
    return (.105+.155*max(0,c)**3+.194*main+.018*sin(6*t+layer)+
            sum(fold(t*i/(2*pi)+layer*1.7+i*.21)*a for i,a in [(19,.037),(39,.027),(93,.012),(181,.006),(413,.003)]))
for layer,n,slices in [(0,920,27),(1,480,12)]:
    row=None
    for j in range(slices+1):
        u=j/slices
        rim=[]
        for i in range(n):
            t=2*pi*i/n
            depth=813 if not layer else 490
            d=depth*(.59+.41*u+.041*cos(7*t+layer)+.016*sin(24*t+u*4)+.006*sin(61*t+u*9)+r(-.004,.004))
            heading=t+(.043*cos(13*t+u*3)+.009*sin(36*t+u*3))*(1-u)
            height=ridge(heading,layer)*(.37 if layer else 1)
            ice=height+(.021*fold(t*21+u*.3)+.009*fold(t*49+u*.5)+r(-.004,.004))
            rim.append((d*cos(t),d*sin(t),depth*(ice*u**1.64-.009)))
        if row:
            for i,p in enumerate(rim):
                a,b,c,d=row[i-1],row[i],p,rim[i-1]
                snow=(not layer and u>.815+.114*sin(i*.394+u*3)+.038*cos(i*.146)+r(-.055,.055))
                tone=7 if snow else 8
                solid([a,b,c,d],[(0,3,2),(0,2,1)],tone,r(.65,.95) if snow else .31+u*.36)
        row=rim
    finish('Kunlun','D 08.%d • glacial fans'%layer)

# A sprung rail, three-strand hemp around a copper-headed bitt, and a
# splintered spar. Do not cross the line of sight to the survey mark.
def spar(a,b,d,e,m,n=12):
    v=Vector(b)-Vector(a)
    w=v.orthogonal().normalized()
    t=v.cross(w).normalized()
    loop=[w*cos(2*pi*j/n)+t*sin(2*pi*j/n) for j in range(n)]
    solid([Vector(p)+k*side for p,k in ((a,d),(b,e)) for side in loop],
          [(i,(i+1)%n,(i+1)%n+n,i+n) for i in range(n)]+
          [tuple(reversed(range(n))),tuple(range(n,n*2))],m)
def hawser(fn,steps,twists,width):
    for j in range(3):
        for i in range(steps+1):
            t=i/steps
            p=Vector(fn(t))
            axis=(Vector(fn(t+.0001))-p).normalized()
            tangent=axis.cross(Vector((0,0,1))).normalized()
            up=axis.cross(tangent)
            phi=2*pi*(twists*t+j/3)
            v=p+width*(cos(phi)*tangent+sin(phi)*up)
            if i:spar(prev,v,width*.93,width*.93,14,5)
            prev=v
X,Y=-10.91,20.13
spar((X,Y,1.12),(X,Y,3.77),.191,.159,16)
for z in (2.43,3.28,3.65):
    spar((X,Y,z),(X,Y,z+.082),.202,.214,6)
spar((X,Y,3.734),(X,Y,3.792),.236,.231,3)
hawser(lambda t:(X+.22*cos(t*8*pi),Y+.22*sin(t*8*pi),2.94+t*.34),320,29,.022)
hawser(lambda t:(X+.19-2.29*t,Y-.14-1.45*t,3.12-1.23*t+.75*t*t),120,11,.024)
for j in range(5):
    beam((-13.62,18.54,2.02+j*.133),(-9.31+.19*j,20.49,2.45+j*.144),.114,.125,16,.78+.052*j)
for j in range(4):
    beam((-10.84+j*.48,19.61+j*.16,1.47),(-10.78+j*.44,19.94+j*.16,2.87+r(-.2,.32)),.14,.117,16)
def mast(t):
    return (-10.29+.65*t,17.66-5.1*t,1.47+3.51*t)
box(-10.22,17.18,1.84,.52,.85,.55,16)
for side in (-1,1):
    beam((-10.18+side*.61,17.27,1.77),mast(.21),.09,.12,16)
    beam((-10.24+side*.22,17.22,.23),(-10.25+side*.22,17.22,1.88),.18,.2,16)
spar(mast(0),mast(.92),.165,.128,16)
for t in (.26,.51,.73,.84):
    spar(mast(t),mast(t+.025),.177,.177,6)
for j in range(11):
    a=2*j*pi/11
    def chip(t):
        x,y,z=mast(t)
        return x+.086*cos(a),y+.086*sin(a),z
    spar(chip(.91),chip(r(.939,1.067)),.041,.008,16,5)
finish('Berths','D 09 • hawser and foremast')
# A frayed fall laid across the gunwale, treenails and a cropped deck,
# with a lip of salt on the sheltered edge. Kept outside the descent spline.
for i in range(10):
    x=-11.03+i*.239
    start=16.02+i*.23+r(-.041,.039)
    end=19.88+r(-.21,.17)
    base=2.202-.056*i
    beam((x,start,base-.085),(x+.071,end,base-.13),.232,.15,16,r(.64,.88))
    for j in range(2):
        y=end-.13-j*.1
        spar((x+.077,y,base-.06),(x+.077,y,base-.035),.021,.02,3,7)
for i in range(39):
    t=r(0,1)
    x,y=-12.84+1.86*t,18.54+(.78+1.86*t)*.45
    h=2.66+.22*t
    box(x,y,h,.081,.071,r(.027,.093),4)
for i in range(3):
    def strand(t):
        a=t*2*pi
        return X+.06+(.37+.055*i)*cos(a),Y-.2+(.23+.043*i)*sin(a),2.92+.05*i+.068*sin(a)+.05*sin(2*a)
    hawser(strand,90,8,.016)
for i in range(13):
    p=r(0,.8)
    a=r(.005,.061)
    x,y,z=mast(p)
    beam((x-.141,y,z),(x-.141,y-.24,z+.165),a*.19,.012,3,.44)
finish('Berths','D 13 • tarred planks and standing rigging')
# Water damage is concentrated beneath the cornice and drain stones.
for j in (-1,1):
    for i in range(45):
        y=j*r(15.6,25.92)
        length=r(.3,2.14)
        x=65.423
        solid([(x,y,28.98),(x,y+.21,28.97),(x,y+.03,28.98-length)],[(0,1,2)],2,.49)
    for k in range(10):
        y=j*(15.7+k*1.07)
        box(65.12,y,28.91,.86,.84,.43,1,r(.76,.91))
        if k in (1,6):
            box(64.74,y,28.86,.28,.45,.21,3)
            box(64.57,y,28.78,.55,.68,.11,2)
    for y in [11.7,14.11]:
        for k in range(3):
            box(64.4,j*y,30.13+k*.46,3.65-k*.22,2.48-.16*k,.43,1,.93)
        if j<0 and y>12:continue
        for k in range(5):
            box(64.34,j*y+k*.43-.86,31.19,3.22,.38,.95+r(-.24,.41),17)
finish('Lock','D 14 • broken caps and rainwater chutes')
# Old boot compressions, crystalline ridges left by the falling water.
for i in range(68):
    x=-28+.685*i
    y=13-(x+25)*.25+.12*sin(x*.34)+(-.109 if i%2 else .109)
    for d in [-.1,.053]:
        beam((x+d,y,.004),(x+d+.105,y-.026,.004),.094,.006,4,r(.29,.43))
    for j in range(7):
        a=r(-.15,.15)
        box(x+a,y+r(-.094,.094),.008,.016,.024,.016,4)
finish('Strand','D 10 • tracks in the pan')
register_guides(scene,'D')
cameras=folder('Photometry')
light=bpy.data.lights.new('Evening • clear','SUN')
light.energy=4.6
light.angle=.052
light.color=(1,.812,.667)
lamp=bpy.data.objects.new('Raking light',light)
cameras.objects.link(lamp)
lamp.rotation_euler=Vector((1,.404,-.37)).to_track_quat('-Z','Y').to_euler()
for i,key in enumerate(('start','bow','coast','mooring','overlook','atlas','bow','passage','salt'),1):
    view=bpy.data.objects['D UE • '+('start' if key in ('salt','atlas') else key)]
    if i in (2,6,9):
        view=view.copy()
        view.data=view.data.copy()
        view.name='D • '+str(i)+' '+key
        cameras.objects.link(view)
        view.data.angle=math.radians({2:62,6:65,9:86}[i])
        if i==6:
            view.location=(-74,-86,127)
            view.rotation_euler=(Vector((24,0,7.4))-view.location).to_track_quat('-Z','Y').to_euler()
        if i==9:
            view.location=(-29,-12,2.6)
            view.rotation_euler=Vector((-1,.4,.055)).to_track_quat('-Z','Y').to_euler()
    if i==2:
        view.location=(-15.144,-19.9892,4.2315)
        yaw,tilt=map(math.radians,(18.96,6.7))
        view.rotation_euler=Vector((cos(tilt)*cos(yaw),cos(tilt)*sin(yaw),sin(tilt))).to_track_quat('-Z','Y').to_euler()
    view.data.clip_end=1450
    scene.timeline_markers.new(key,frame=i).camera=view
    if i==2:scene.camera=view
scene.frame_end=9
scene.frame_set(2)
scene.render.engine='CYCLES'
scene.cycles.samples=5 if 'final' in args else 2
scene.cycles.max_bounces=2
scene.cycles.use_denoising=False
scene.render.resolution_percentage=100
scene.render.resolution_x,scene.render.resolution_y=(1440,810) if 'final' in args else (800,450)
scene.render.image_settings.file_format='JPEG'
scene.render.image_settings.quality=94
scene.view_settings.view_transform='AgX'
export(scene,out/'Harbor018')
if 'final' in args:
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(out/'SaltEcho_Master018.blend'),compress=True)
for frame in ([2,3,9,7,4,5,6,1,8] if 'final' in args else [2,3,9]):
    scene.frame_set(frame)
    scene.camera=next(m.camera for m in scene.timeline_markers if m.frame==frame)
    scene.render.filepath=str(out/('view-%d.jpg'%frame))
    bpy.ops.render.render(write_still=True,scene=scene.name)
