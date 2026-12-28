"""Build Lin's single weighted skeleton and tailored field kit in Blender 2.93.
Blender units are centimetres. Shape functions use gameplay axes in metres.
"""
import bpy, gzip, json, math, random
from pathlib import Path
from mathutils import Vector
from math import sin, cos, pi
from collections import defaultdict

root=Path(__file__).resolve().parents[1]
src=root/'Art'/'Surveyor'
out=root/'Saved'/'Surveyor'
out.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
rand=random.Random(4261)
# Retarget anchors, plus flexible spine, collar, instrument and digits.
bones={}
def bone(name,parent,xyz):
    bones[name]=(parent,Vector(xyz))
    return name
body=bone('Root',None,(0,0,0))
hips=bone('Pelvis',body,(0,0,.906))
chest=bone('Chest',hips,(0,0,1.126))
neck=bone('Neck',chest,(.011,0,1.451))
head=bone('Head',neck,(.025,0,1.504))
tail=bone('Tie',head,(-.079,0,1.588))
pack=bone('Harness',chest,(-.166,0,1.321))
optic=bone('Transit',hips,(.031,.174,.932))
for side,s in [('L',-1),('R',1)]:
    for name,parent,dy,z in [('Thigh',hips,.103,.906),('Shin','Thigh'+side,.103,.506),
        ('Foot','Shin'+side,.103,.125),('Clavicle',chest,.072,1.408),
        ('Arm','Clavicle'+side,.215,1.405),('Forearm','Arm'+side,.215,1.111),
        ('Palm','Forearm'+side,.215,.838),('Digits','Palm'+side,.229,.754)]:
        bone(name+side,parent,(0,s*dy,z))
    bone('Gore'+side,hips,(.039,s*.103,.915))
    for k in range(5):
        bone('Tip%d'%k+side,'Digits'+side if k else 'Palm'+side,
             ((k-2.5)*.018 if k else .042,s*.222,.734 if k else .795))
palette={'storm':'CA5827','rust':'85321A','hem':'DE7834','dark':'292625','thread':'C1A471',
         'duck':'88765B','strap':'494434','olive':'66634C','panel':'484836','suede':'513E31',
         'boot':'302C28','rubber':'1D2020','brass':'BD874D','alloy':'77756B','lens':'2C5C64',
         'salt':'B7AB8E','hair':'241B19','shine':'42302A','skin':'B77B60','lip':'874937','eye':'3C2820'}
slots=['Shell','Canvas','Hide','Metal','Skin','Hair']
def slot(dye):
    if dye in ['storm','rust','hem']:return 0
    if dye in ['brass','alloy','lens']:return 3
    if dye in ['suede','rubber','boot','dark']:return 2
    if dye in ['skin','eye','lip']:return 4
    if dye in ['hair','shine']:return 5
    return 1
points=[];weights=[];faces=[];colors=[];uv=[];dyes=[]
def add(p,b):
    points.append((p[0]*100,-p[1]*100,p[2]*100))
    weights.append(b if isinstance(b,dict) else {b:1.})
    return len(points)-1
def face(ids,dye,value=1,coords=None):
    # Reflect Y for Blender and reverse winding.
    faces.append(tuple(ids[::-1]));dyes.append(slot(dye))
    rgb=bytes.fromhex(palette[dye])
    colors.append(tuple(min(1,(c/255)**2.2*value) for c in rgb)+(1.,))
    uv.append(coords[::-1] if coords else [(0,0),(1,0),(1,1),(0,1)][:len(ids)])
def mix(a,b,t):
    t=max(0,min(1,t));t=t*t*(3-2*t)
    return {a:1-t,b:t}
def curve(a,n):
    return math.copysign(abs(a)**n,a)
# Fold ridges follow the bias between the hip belt and the shoulder seams.
def crease(p):
    x,y,z=p
    if .91<z<1.36:
        h=z-.95
        tension=.5+.5*sin(19*y+3*z)
        ripple=sin(102*h+9*y+1.7*sin(18*y+5*z))
        return (.003+.006*tension)*ripple*(.4+.6*abs(y)*5)
    return 0.
def stack(b,dye,rows,n=20,sq=1,wr=0,texture=1):
    rings=[];m=len(rows)
    for i,(z,x,y,r,w,*opt) in enumerate(rows):
        ring=[]
        for j in range(n):
            a=2*pi*j/n
            t=1+wr*(.6*sin(a*5+i*.9)+.45*sin(a*8-i*.57)+.31*sin(a*3+i))
            p=(x+r*curve(cos(a),sq)*t,y+w*curve(sin(a),sq)*t,z+wr*.11*sin(2*a+i*.86))
            if dye=='storm':
                dx=crease(p)
                p=(p[0]+dx*cos(a),p[1]+dx*sin(a),p[2])
            ring.append(add(p,b(p) if callable(b) else b))
        rings.append(ring)
        if i:
            prev=rings[i-1]
            for j in range(n):
                k=(j+1)%n
                q,r0=j/n*texture,(j+1)/n*texture
                f=opt[0] if opt else dye
                face([prev[j],prev[k],ring[k],ring[j]],f,.97+.028*sin(j*1.6+i*.27),
                     [(q,rows[i-1][0]*3),(r0,rows[i-1][0]*3),(r0,z*3),(q,z*3)])
    for i in (0,-1):
        z,x,y=rows[i][:3]
        center=add((x,y,z),b((x,y,z)) if callable(b) else b)
        for j in range(n):
            edge=[rings[i][j],rings[i][(j+1)%n]]
            face([center]+(edge if i else edge[::-1]),dye)
def shape(b,dye,c,dim,corner=.48,n=12):
    x,y,z=c
    r,w,h=[v*.5 for v in dim]
    stack(b,dye,[(z+h*t,x,y,r*s,w*s) for t,s in [(-1,.73),(-.81,.98),(0,1),(.81,.98),(1,.73)]],n,corner)
def tube(b,dye,pts,r,n=8):
    pts=list(map(Vector,pts));u=None
    for i,p in enumerate(pts):
        d=(pts[min(i+1,len(pts)-1)]-pts[max(0,i-1)]).normalized()
        if u is None:u=d.orthogonal().normalized()
        v=d.cross(u).normalized();u=v.cross(d)
        rad=r[i] if isinstance(r,list) else r
        ring=[add(p+rad*(cos(j*2*pi/n)*u+sin(j*2*pi/n)*v),b(p) if callable(b) else b) for j in range(n)]
        for j in range(n):
            k=(j+1)%n
            if i:face([prev[j],prev[k],ring[k],ring[j]],dye)
            if i==0 or i==len(pts)-1:
                if j>0 and k:face([ring[0],ring[j],ring[k]] if i else [ring[0],ring[k],ring[j]],dye)
        prev=ring
def bead(b,dye,c,r):
    x,y,z=c
    stack(b,dye,[(z+r[2]*sin(t*.39),x,y,r[0]*cos(t*.39),r[1]*cos(t*.39)) for t in range(-4,5)],14)
# Use the CC0 MPFB adult Asian female macro on the actual body topology.
# Only visible skin above the covered neck is carried into the exported mesh.
verts=[];polys=[];group=''
for line in (src/'base.obj').read_text().splitlines():
    if line.startswith('v '):verts.append(Vector(tuple(map(float,line.split()[1:4]))))
    if line.startswith('g '):group=line[2:].strip()
    if group=='body' and line.startswith('f '):polys.append([int(k.split('/')[0])-1 for k in line.split()[1:]])
for line in gzip.open(src/'head.target.gz','rt'):
    i,*ds=line.split();verts[int(i)]+=Vector(tuple(map(float,ds)))
def hp(p):
    x,y,z=p
    return Vector((.022+.104*(z-.47),-.108*x,1.51+.11*(y-4.82)))
indices={}
for f in polys:
    if min(verts[k].y for k in f)<4.34:continue
    for k in f:
        if k not in indices:indices[k]=add(hp(verts[k]),mix(neck,head,(verts[k].y-4.37)/.55))
    q=sum((verts[k] for k in f),Vector())/len(f)
    lip=q.z>1.218 and abs(q.x)<.214 and 5.06<q.y<5.21
    # MPFB to game (Z,-X,Y) reverses the original basis.
    face([indices[k] for k in f[::-1]],'lip' if lip else 'skin',.88 if abs(q.y-5.785)<.1 else 1.)
for s in (-1,1):
    bead(head,'salt',hp((.276*s,5.793,1.101)),(.0131,.0137,.0123))
    tube(head,'dark',[hp((s*x,y,z)) for x,y,z in [(.18,5.79,1.18),(.265,5.837,1.235),(.38,5.804,1.13)]],[.0008,.0016,.0006],6)
    bead(head,'eye',hp((.276*s,5.793,1.218)),(.003,.0055,.0058))
    tube(head,'hair',[hp((s*x,y,z)) for x,y,z in [(.115,5.986,1.28),(.28,6.02,1.23),(.415,6,1.147),(.52,5.944,1.03)]],[.002,.004,.003,.0007])
# Comb the cap into the tie. Individual locks turn back at the temples.
stack(head,'hair',[(1.545,-.035,0,.018,.046),(1.578,-.032,0,.041,.069),(1.627,-.002,0,.083,.084),
    (1.661,.017,0,.108,.083),(1.69,.018,0,.088,.073),(1.719,.021,0,.057,.05),(1.731,.02,0,.012,.012)],34,1,.038)
for s in [-1,1]:
    for i in range(22):
        t=i/21
        tube(head,'shine' if i%5==0 else 'hair',[(.112-.06*t,s*(.035+.034*t),1.665-.048*t),
             (.053-.03*t,s*(.064+.015*t),1.709-.087*t),(-.018,s*(.072+.008*t),1.697-.10*t),
             (-.079,s*.045,1.63-.05*t),(-.102,s*.012,1.586)],[.001,.005,.008,.007,.003],7)
tube(tail,'dark',[(-.075,0,1.591),(-.105,0,1.585)],.022)
for i in range(29):
    a=i*2*pi/29;dy=.018*sin(a);dx=.015*cos(a)
    tube(tail,'shine' if i%5==0 else 'hair',[(-.10,dy*.7,1.59),(-.134+dx,dy-.012,1.59+dx),
        (-.148+dx*1.4,dy*1.5-.039,1.535),(-.136+dx,dy-.068,1.48),
        (-.154+dx*1.4,dy-.10,1.426+rand.uniform(-.025,.022))],[.005,.012,.011,.008,.001],7)
# Fit licensed garment surfaces to the game's calf, wrist and shoulder landmarks.
# Native MakeHuman axes are left, up, forward, in decimetres.
def wear(name):
    ids=[];coords=[]
    for line in (root/'Art/Field12'/(name+'.obj')).read_text(errors='replace').splitlines():
        a=line.split()
        if not a or a[0].startswith('#'):continue
        if a[0]=='vt':coords.append(tuple(map(float,a[1:3])))
        if a[0]=='f':
            ps=[t.split('/') for t in a[1:]]
            ii=[ids[int(t[0])-1] for t in ps]
            uv0=[coords[int(t[1])-1] for t in ps] if len(ps[0])>1 and ps[0][1] else None
            z=sum(points[j][2] for j in ii)/len(ii)
            dye=('rubber' if z<3.6 else 'suede' if z>14 else 'boot') if name=='boots_ankle' else (
                ('panel' if 45<z<55 else 'olive') if name=='pants_wool' else ('dark' if z<75 else 'suede'))
            face(ii[::-1],dye,1.,uv0[::-1] if uv0 else None)
        if a[0]!='v':continue
        u,h,f=map(float,a[1:4])
        side,s=('R',1) if u<0 else ('L',-1)
        u=abs(u)
        if name=='pants_wool':
            z=.146+.747*(h+7.52)/10.032
            # Centre the two tapered legs over the pivot pair. Leave room under rain shell.
            transition=max(0,min(1,(z-.61)/.145))
            tuck=max(0,min(1,(z-.763)/.076))
            x=(f-.29)*.074-.008
            y=(1-transition)*(.103+(u-(1.80-.32*(h+7.52)/6))*.087)+transition*u*.097
            ripple=1+.036*sin(z*162+s*14*x)+.022*sin(93*z+15*y)
            x*=ripple
            y=.103+(y-.103)*ripple
            x*=1-.15*tuck
            y*=1-.15*tuck
            if z>.82:wt=mix('Thigh'+side,hips,(z-.82)/.058)
            elif z<.205:wt=mix('Foot'+side,'Shin'+side,(z-.111)/.08)
            else:wt=mix('Shin'+side,'Thigh'+side,(z-.407)/.177)
        elif name=='boots_ankle':
            z=.006+(h+8.3623)*.118
            x=(f+.1581)*.134-.086
            y=.103+.141*(u-1.74)
            wt='Foot'+side
        else:
            # Undo the splayed bind pose. The palm plane is vertical in the field rig.
            a=.58*(u-4.18)-.815*(h-1.52)
            b=.815*(u-4.18)+.58*(h-1.52)
            z=.836-.108*a
            x=.065*(f-2.045-.31*a)
            y=.215+.067*b
            wt=mix('Palm'+side,'Digits'+side,(.787-z)/.047)
        ids.append(add((x,s*y,z),wt))
    print('FITTED',name,len(ids))
for garment in ('boots_ankle','pants_wool','gloves_hand'):wear(garment)
# Taped seams, side gores, reinforced yoke and double folded hood.
# The shell rises over each thigh independently. The centre zip is shared.
def torso(p):
    x,y,z=p
    if z>=1.064:return mix(hips,chest,(z-1.064)/.188)
    a=max(0,min(1,(1.064-z)/.222))*max(0,min(1,(x+.073)/.113))
    r=max(0,min(1,.5+y/.095))
    return {hips:1-a,'GoreL':a*(1-r),'GoreR':a*r}

stack(torso,'storm',[(z,x,0,r,w,*d) for z,x,r,w,*d in [
    (.842,-.011,.151,.208),(.856,-.01,.154,.209,'rust'),(.871,-.01,.14,.202),(.885,-.012,.151,.204),(.907,-.008,.14,.197),(.918,-.008,.146,.192),
    (.946,-.006,.135,.178),(.99,-.009,.123,.167),(1.021,-.007,.117,.163),
    (1.035,-.01,.113,.159),(1.071,-.008,.13,.158),(1.086,-.016,.123,.154),
    (1.142,-.011,.125,.158),(1.235,.003,.138,.165),(1.3,.006,.135,.172),
    (1.355,-.004,.126,.192),(1.397,-.008,.114,.205,'rust'),
    (1.435,0,.103,.177,'rust'),(1.46,0,.075,.095)]],32,.93,.041)
stack(chest,'rust',[(1.395,-.042,0,.132,.143),(1.432,-.06,0,.121,.154),
                    (1.485,-.032,0,.116,.12),(1.506,-.011,0,.101,.091)],28,1,.05)
for i in range(2):
    tube(chest,'storm' if i==0 else 'hem',[(.064,.076,1.47),(-.03,.122,1.464),(-.133,.123,1.419+i*.035),
        (-.177,0,1.374+i*.041),(-.13,-.121,1.42+i*.035),(-.028,-.122,1.47),(.071,-.076,1.49)],.019 if not i else .011)
tube(torso,'dark',[(.129,0,.861),(.132,0,.938),(.116,.005,1.034),(.124,.01,1.16),(.149,.018,1.267),(.119,.031,1.36),(.096,.034,1.445)],.005)
tube(chest,'rust',[(.142,-.052,1.264),(.116,-.114,1.342)],.006)
shape(chest,'brass',(.14,.067,1.282),(.014,.048,.068))
for i in range(7):shape(chest,'dark',(.148,.056,1.258+.007*i),(.002,.008+.006*(i%2),.002))
stack(hips,'strap',[(.975,-.008,0,.129,.17),(1.005,-.009,0,.137,.176),(1.032,-.008,0,.121,.17)],26,.82)
shape(hips,'alloy',(.132,0,1.002),(.021,.057,.04))
for side,s in [('L',-1),('R',1)]:
    thigh,shin,foot,arm,fore,palm,digits=[k+side for k in ('Thigh','Shin','Foot','Arm','Forearm','Palm','Digits')]
    shape(thigh,'panel',(.004,s*.164,.658),(.123,.033,.127))
    shape(thigh,'olive',(.009,s*.18,.702),(.143,.024,.056))
    shape(thigh,'strap',(.034,s*.193,.691),(.023,.007,.029))
    # Keep the MakeHuman ankle and fit a continuous last under its heel and arch.
    # The lugs share a single ground plane, 12.5 cm under the ankle pivot.
    def last(z,c,length,width,mat):
        return (z,c,s*.103,length,width,mat)
    stack(foot,'rubber',[last(*a) for a in [
        (.007,.049,.139,.061,'rubber'),(.021,.050,.141,.063,'rubber'),
        (.028,.050,.141,.063,'suede'),(.038,.050,.140,.062,'rubber'),
        (.060,.049,.137,.062,'rubber'),(.079,.045,.127,.060,'boot'),
        (.085,.038,.118,.058,'suede')]],24,.63)
    for j in range(7):
        for k in (-1,1):
            shape(foot,'rubber',(-.063+j*.0375,s*.103+k*.029,.006),(.027,.045,.012),.42,8)
    stack(foot,'boot',[(.065,.011,s*.103,.093,.065),(.113,.004,s*.103,.08,.064,'suede'),
                       (.165,-.009,s*.103,.069,.066),(.182,-.007,s*.103,.073,.066,'boot'),
                       (.202,-.006,s*.103,.070,.068,'suede')],19,.82,.021)
    shape(foot,'dark',(.068,s*.103,.137),(.025,.073,.132),.6)
    for k in range(5):
        z=.09+k*.019
        x=.104-.005*k
        tube(foot,'thread',[(x-.018,s*.103-.038,z),(x,s*.103,z+.006),(x-.018,s*.103+.038,z+.011)],.0025,6)
    for k in range(8):
        tube(foot,'salt',[(.014*k+.030,s*.165,.033),(.014*k+.034,s*.165,.034+.002*(k%3))],.0014,5)
    def sleeve(p):
        z=p[2]
        if z>1.32:return mix(arm,chest,.6*(z-1.32)/.135)
        return mix(fore,arm,(z-1.03)/.159)
    stack(sleeve,'storm',[(z,x,y*s,r,w,*d) for z,x,y,r,w,*d in [
        (.825,0,.215,.05,.046),(.846,0,.215,.052,.046,'dark'),(.861,0,.215,.057,.049,'rust'),
        (.879,.006,.215,.064,.058),(.896,-.003,.215,.058,.049),(.909,-.008,.215,.061,.055),(.915,-.006,.215,.054,.052),(.927,.005,.215,.064,.059),(.943,.001,.215,.057,.055),(.961,.002,.215,.063,.061),
        (1.015,0,.217,.069,.063),(1.077,-.01,.22,.072,.063),(1.094,0,.221,.063,.061),
        (1.123,-.011,.222,.071,.065,'rust'),(1.148,-.008,.22,.078,.068),
        (1.165,-.002,.218,.066,.059),(1.189,.003,.214,.078,.073),(1.211,-.003,.215,.067,.064),(1.251,0,.215,.072,.07),(1.322,0,.209,.082,.073),
        (1.373,0,.19,.086,.081,'rust'),(1.415,-.005,.17,.073,.076,'rust'),
        (1.446,-.005,.143,.05,.056,'storm')]],22,1,.044)
    shape(arm,'rust',(-.004,s*.283,1.285),(.086,.009,.081))
    shape(arm,'hem',(-.004,s*.289,1.302),(.055,.005,.009))
    tube(torso,'strap',[(-.151,.106*s,1.286),(-.101,.113*s,1.404),(-.042,.119*s,1.444),
        (.044,.117*s,1.438),(.111,.113*s,1.341),(.115,.102*s,1.24),(.084,.125*s,1.149),(-.113,.133*s,1.036)],.021)
    shape(chest,'dark',(.122,.104*s,1.223),(.022,.051,.047))
    shape(chest,'alloy',(.135,.104*s,1.225),(.008,.033,.014))
# Waxed canvas rolltop, separate leather toe, bellows pocket, tension straps.
stack(pack,'duck',[(z,x,0,r,w,*d) for z,x,r,w,*d in [
    (.99,-.179,.063,.125),(1.015,-.189,.084,.155,'suede'),(1.049,-.19,.083,.157),(1.068,-.196,.09,.156,'suede'),
    (1.142,-.198,.081,.144),(1.176,-.202,.091,.158),(1.27,-.195,.085,.155),
    (1.323,-.187,.087,.148),(1.345,-.178,.076,.143),(1.372,-.171,.07,.138)]],32,.59,.064)
for s in [-1,1]:
    tube(pack,'strap',[(-.262,s*.095,1.31),(-.298,s*.097,1.256),(-.314,s*.092,1.194),(-.313,s*.09,1.098)],.009)
    shape(pack,'brass',(-.316,s*.092,1.171),(.014,.032,.023))
    tube(pack,'thread',[(-.268,s*.10,1.33),(-.28,s*.051,1.335),(-.272,0,1.321)],.002)
shape(pack,'duck',(-.278,0,1.164),(.063,.227,.167),.32,20)
shape(pack,'strap',(-.305,0,1.205),(.02,.224,.062))
shape(pack,'duck',(-.295,0,1.221),(.047,.232,.057))
shape(pack,'thread',(-.318,.003,1.217),(.006,.058,.027))
tube(pack,'duck',[(-.191,-.17,1.375),(-.189,0,1.386),(-.19,.167,1.375)],[.037,.048,.037],18)
for s in (-1,1):
    tube(pack,'strap',[(-.163,s*.113,1.401),(-.244,s*.117,1.366),(-.277,s*.104,1.31),
         (-.294,s*.098,1.253),(-.305,s*.098,1.14),(-.29,s*.098,1.045),(-.246,s*.098,1.005)],.013)
    for z in (1.081,1.293):
        shape(pack,'dark',(-.301,s*.102,z),(.025,.041,.053))
        shape(pack,'alloy',(-.314,s*.102,z),(.009,.029,.035))
        shape(pack,'strap',(-.32,s*.102,z),(.005,.02,.022))
    tube(pack,'thread',[(-.261,s*.139,1.056),(-.279,s*.145,1.181),(-.263,s*.139,1.327)],.0023)
shape(pack,'strap',(-.188,.157,1.162),(.129,.047,.184))
shape(pack,'duck',(-.192,.173,1.175),(.106,.054,.129))
# Tripod is secured to the wearer's left.
for i in range(3):
    x=-.202+.022*cos(i*2*pi/3);y=-.177+.022*sin(i*2*pi/3)
    tube(pack,'alloy',[(x-.04,y-.013,.945),(x,y,1.419)],.011,10)
    tube(pack,'dark',[(x-.042,y-.013,.924),(x-.038,y-.012,.973)],.014)
    tube(pack,'dark',[(x-.015,y,1.301),(x,y,1.397)],.013)
for z,x in [(1.071,-.233),(1.286,-.214),(1.402,-.202)]:
    tube(pack,'dark',[(x,-.184,z-.018),(x,-.18,z+.018)],.044,13)
    shape(pack,'brass',(x-.043,-.184,z),(.009,.022,.013))
tube(pack,'alloy',[(-.202,-.178,1.39),(-.202,-.178,1.45)],.016)
shape(pack,'dark',(-.202,-.178,1.46),(.075,.064,.032))
tube(pack,'brass',[(-.221,-.178,1.477),(-.182,-.178,1.477)],.008)
# Pivoted brass optical instrument. Its origin follows belt or palm.
for a,b,r,dye in [(-.066,.049,.037,'dark'),(-.064,-.042,.041,'brass'),(.025,.053,.047,'brass'),(.053,.057,.038,'lens')]:
    tube(optic,dye,[(.031+a,.174,.932),(.031+b,.174,.932)],r,24)
for j in range(28):
    a=j*pi/14
    tube(optic,'thread',[(.063,.174+.047*cos(a),.932+.047*sin(a)),(.076,.174+.047*cos(a),.932+.047*sin(a))],.0016,5)
# One mesh and one armature. UVs and vertex pigments survive FBX import.
mesh=bpy.data.meshes.new('Lin')
mesh.from_pydata(points,[],faces)
mesh.update()
obj=bpy.data.objects.new('Lin',mesh)
scene.collection.objects.link(obj)
mesh.uv_layers.new(name='UVMap')
mesh.uv_layers.new(name='PigmentRG')
mesh.uv_layers.new(name='PigmentB')
col=mesh.vertex_colors.new(name='Pigment')
tex,rg,blue=mesh.uv_layers
for name in slots:obj.data.materials.append(bpy.data.materials.new(name))
for p in mesh.polygons:
    p.material_index=dyes[p.index]
    p.use_smooth=True
    for j,i in enumerate(p.loop_indices):
        col.data[i].color=colors[p.index]
        tex.data[i].uv=uv[p.index][j]
        # UVs carry linear colour even when the GPU skin factory drops vertex colours.
        r,g,b,_=colors[p.index]
        rg.data[i].uv=(r,1.-g)
        blue.data[i].uv=(b,1.)
rig=bpy.data.armatures.new('SurveySkeleton')
arm=bpy.data.objects.new('Armature',rig)
scene.collection.objects.link(arm)
bpy.context.view_layer.objects.active=arm
arm.select_set(True)
bpy.ops.object.mode_set(mode='EDIT')
for name,(parent,loc) in bones.items():
    b=rig.edit_bones.new(name)
    b.head=(loc.x*100,-loc.y*100,loc.z*100)
    b.tail=b.head+Vector((0,0,3))
    if parent:b.parent=rig.edit_bones[parent]
bpy.ops.object.mode_set(mode='OBJECT')
groups={k:obj.vertex_groups.new(name=k) for k in bones}
for i,wt in enumerate(weights):
    assert abs(sum(wt.values())-1)<1.e-5
    for k,w in wt.items():
        if w>0:groups[k].add([i],w,'REPLACE')
obj.parent=arm
obj.modifiers.new('Skin','ARMATURE').object=arm
obj.select_set(True)
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Lin.blend'),compress=True)
bpy.ops.export_scene.fbx(filepath=str(out/'Lin.fbx'),object_types={'MESH','ARMATURE'},add_leaf_bones=False,
    use_armature_deform_only=False,use_mesh_modifiers=False,bake_anim=False,axis_forward='-Y',axis_up='Z',
    apply_unit_scale=True,mesh_smooth_type='FACE',use_tspace=True)
print('LIN_BIND',len(points),sum(len(f)-2 for f in faces),len(bones),slots)
