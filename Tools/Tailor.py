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
palette={'storm':'BB5225','rust':'85321A','hem':'DE7834','dark':'292625','thread':'C1A471',
         'duck':'6D624D','strap':'363328','olive':'66634C','panel':'484836','suede':'513E31',
         'boot':'302C28','rubber':'1D2020','brass':'BD874D','alloy':'77756B','lens':'2C5C64',
         'salt':'B7AB8E','hair':'241B19','shine':'382820','skin':'B77B60','lip':'874937','eye':'241914','glint':'F8EEDE','iris':'60402A','ivory':'CAB59E','cheek':'AD6551','umber':'30211B'}
slots=['Shell','Canvas','Hide','Metal','Skin','Hair','Brow','Lash','Eye']
def slot(dye):
    if dye in ['storm','rust','hem']:return 0
    if dye in ['brass','alloy','lens']:return 3
    if dye in ['suede','rubber','boot','dark']:return 2
    if dye in ('eye','glint','iris','ivory'):return 8
    if dye in ['skin','lip','cheek']:return 4
    if dye in ['hair','shine','umber']:return 5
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
        return (.001+.002*tension)*ripple*(.4+.6*abs(y)*5)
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
# The historic head.target.gz contains the full-body morph.
verts=[];polys=[];group=''
for line in (src/'base.obj').read_text().splitlines():
    if line.startswith('v '):verts.append(Vector(tuple(map(float,line.split()[1:4]))))
    if line.startswith('g '):group=line[2:].strip()
    if group=='body' and line.startswith('f '):polys.append([int(k.split('/')[0])-1 for k in line.split()[1:]])
for line in gzip.open(src/'head.target.gz','rt'):
    i,*ds=line.split();verts[int(i)]+=Vector(tuple(map(float,ds)))
# CC0 MPFB expression and anatomy targets share the macro's vertex IDs.
for name,rec in sorted(json.loads((src/'manifest.json').read_text()).items()):
    if 'strength' not in rec:continue
    for line in gzip.open(src/name,'rt'):
        if not line.strip() or line.startswith('#'):continue
        i,*ds=line.split()
        verts[int(i)]+=Vector(tuple(map(float,ds)))*rec['strength']
def hp(p):
    x,y,z=p
    return Vector((.022+.104*(z-.47),-.108*x,1.51+.11*(y-4.82)))
# Use the complete MPFB body. Fit elbow/wrist, thigh and ankle landmarks to
# the game rig before taking a garment surface. The hidden fit model stays
# editable in the blend; only the dressed mesh is selected for export.
import numpy as np
def smooth(x):
    t=max(0.,min(1.,x))
    return t*t*(3.-2.*t)
def grade(t,nodes):
    for a,b in zip(nodes,nodes[1:]):
        if t<=b[0]:return a[1]+(b[1]-a[1])*max(0.,(t-a[0])/(b[0]-a[0]))
    return nodes[-1][1]
def fitted(p):
    u,h,f=p; side='L' if u>0 else 'R'; sign=-1 if u>0 else 1
    w=abs(u)
    if h>=4.34:
        return hp(p),mix(neck,head,(h-4.37)/.55),0.
    if h<-.15:
        z=grade(h,[(-8.17,.015),(-7.35,.125),(-4.,.506),(-.45,.906),(-.15,.93)])
        span=grade(h,[(-8.,1.59),(-4.,1.23),(-2.,.992),(-.15,.845)])
        x=(f-grade(h,[(-7.6,.33),(-4.,.51),(-1.,.23),(0.,.15)]))*.098
        y=w*.101+(.103-span*.101)*smooth((-h-.25)/2)
        if z<.2:wt=mix('Foot'+side,'Shin'+side,(z-.11)/.085)
        elif z>.79:wt=mix('Thigh'+side,hips,(z-.79)/.132)
        else:wt=mix('Shin'+side,'Thigh'+side,(z-.42)/.167)
        return Vector((x,y*sign,z)),wt,0.
    # Forearms in the source reach forward. Unbend about the centreline of
    # each cross section rather than scaling the hands into cylinders.
    lift=grade(h,[(-.15,.93),(1.,1.046),(2.,1.166),(3.1,1.303),(3.9,1.409),(4.34,1.457)])
    cx=grade(h,[(0.,.15),(1.55,.55),(2.1,.54),(3.,.33),(3.92,.22),(4.34,.26)])
    z=lift
    x=.104*(f-cx)
    y=w*.109
    armFactor=smooth((w-1.24-.17*smooth((h-2.5)/.7))/.48)*smooth((4.27-h)/.74)
    if h>2.82 and w<1.68:armFactor*=smooth((w-1.23)/.49)
    if armFactor>.0001:
        centre=grade(h,[(0.,4.32),(.7,4.),(1.6,3.27),(2.4,2.56),(3.2,1.98),(4.2,1.71)])
        reach=grade(h,[(0.,2.22),(.7,1.84),(1.5,.735),(2.3,.213),(3.9,.11)])
        az=grade(h,[(-.15,.684),(.76,.838),(1.54,1.016),(2.2,1.111),(3.15,1.289),(4.22,1.446)])
        az-=(w-centre)*.058+(f-reach)*.053*smooth((2.5-h)/1.3)
        z+=(az-z)*armFactor
        x+=((f-reach)*.089-.006-x)*armFactor
        y+=(.215+(w-centre)*.081-y)*armFactor
    if armFactor:
        local=mix('Forearm'+side,'Arm'+side,(z-1.029)/.166)
        if z<.879:local=mix('Palm'+side,'Forearm'+side,(z-.795)/.084)
        wt={k:v*armFactor for k,v in local.items()}
        wt[chest]=1.-armFactor
    else:wt=mix(hips,chest,(z-1.065)/.153)
    return Vector((x,sign*y,z)),wt,armFactor
fit={k:fitted(verts[k]) for k in sorted({j for row in polys for j in row})}
assert len(fit)==13380
# Covered body and visible skin share indices from the original CC0 topology.
def fit_object():
    lookup={k:n for n,k in enumerate(fit)}
    base=bpy.data.meshes.new('MPFB_Fitted')
    base.from_pydata([(100*p.x,-100*p.y,100*p.z) for p,w,a in fit.values()],[],
                     [[lookup[k] for k in row] for row in polys])
    base.update()
    obj=bpy.data.objects.new('Lin_Fitting_Form',base)
    scene.collection.objects.link(obj)
    refs={k:obj.vertex_groups.new(name=k) for k in bones}
    for i,(p,wt,_) in enumerate(fit.values()):
        for k,w in wt.items():
            if w>0:refs[k].add([i],w,'REPLACE')
    obj.parent=arm
    obj.modifiers.new('Fit pose','ARMATURE').object=arm
    obj.hide_render=True
    obj.hide_set(True)
    print('FIT_REFERENCE',len(fit),len(polys))

indices={}
for f in polys:
    if min(verts[k].y for k in f)<4.34:continue
    for k in f:
        if k not in indices:indices[k]=add(hp(verts[k]),mix(neck,head,(verts[k].y-4.37)/.55))
    face([indices[k] for k in f[::-1]],'skin',1.,[(verts[k].x*.55,verts[k].y*.53) for k in f[::-1]])
# Blend pigment at shared corners instead of painting hard-edged face groups.
skin_color={}
for k,i in indices.items():
    x,y,z=verts[k];a=abs(x)
    def fall(h,w,r,s):return math.exp(-((a-h)/w)**2-((y-r)/s)**2)
    front=smooth((z-.59)/.49)
    cheek=fall(.474,.264,5.495,.167)*smooth((z-.49)/.43)
    eyes=fall(.282,.215,5.775,.11)*front
    seam=5.137+.014*math.exp(-((a-.065)/.04)**2)-.018*a
    lip=smooth((.233-a)/.088)*math.exp(-((y-seam)/.056)**2)*front
    line=math.exp(-((y-seam+.006)/.012)**2)*lip
    warmth=fall(0.,.153,5.42,.097)*front
    side=.89+.11*smooth((z-.06)/.72)
    rgb=(.739+.048*cheek-.18*lip-.062*eyes,
         .503-.048*cheek-.203*lip-.058*eyes-.044*warmth,
         .398-.027*cheek-.115*lip-.029*eyes-.027*warmth)
    # Darken the roots gradually beneath the transparent hair cards.
    hairline=6.405-.208*a+.023*sin(15*x+.71)+.012*sin(37*x)
    rootshade=max(smooth((y-hairline)/.37),smooth((.34-z)/.62)*smooth((y-5.43)/.71))
    side*=1.-.72*rootshade
    skin_color[i]=tuple((max(.01,c)*side*(1.-.34*line))**2.2 for c in rgb)+(1.,)
for s in (-1,1):
    key='LookL' if s==1 else 'LookR'
    lid='LidL' if s==1 else 'LidR'
    target=hp((.274*s,5.79,1.204))
    bone(key,head,target);bone(lid,head,target)
    bead(head,'ivory',hp((.274*s,5.79,1.110)),(.0137,.0138,.011))
    bead(key,'iris',target+Vector((.0033,0,.0001)),(.0027,.0052,.0052))
    bead(key,'eye',target+Vector((.0051,.0002,.0001)),(.0018,.00275,.003))
    bead(key,'glint',target+Vector((.0069,.0018,.0017)),(.0008,.001,.00092))
    # Upper eyelid and lashes close together. Low inner corners remain anchored.
    lidline=[];lower=[]
    for n in range(11):
        t=n/10
        a=.146+.264*t
        arc=sin(pi*t)
        lidline.append(hp((s*a,5.772+.027*t+.053*arc,1.205-.097*t+.081*arc)))
        lower.append(hp((s*a,5.772+.027*t-.032*arc,1.196-.098*t+.082*arc)))
    tube(lid,'skin',lidline,[.0007+.0013*sin(n*pi/10) for n in range(11)],8)
    tube(head,'cheek',lower,.00083,6)

# CC0 MakeHuman hair cards. Evaluate the hm08 barycentric attachment on
# the morphed head before shortening the tail to clear the rolled hood.
def cards(tag,slotno):
    scale=Vector((1.,1.,1.))
    remap=[];tex=[]
    for line in (src/(tag+'.mhclo')).read_text().splitlines():
        row=line.split()
        if not row:continue
        if row[0].endswith('_scale'):
            i='xyz'.index(row[0][0])
            scale[i]=abs(verts[int(row[1])][i]-verts[int(row[2])][i])/float(row[3])
        if not row[0].isdigit():continue
        if len(row)==1:q=verts[int(row[0])].copy()
        elif len(row)==9:
            q=sum((verts[int(row[i])]*float(row[3+i]) for i in range(3)),Vector())
            q+=Vector(tuple(float(row[i+6])*scale[i] for i in range(3)))
        else:raise ValueError(row)
        p=hp(q);bind=head
        if slotno==5:
            gather=smooth((-.26-q.z)/.28)
            fall=gather*smooth((6.13-q.y)/1.35)
            p.x-=.060*fall
            p.z+=.046*fall+.069*gather*max(0.,4.96-q.y)
            p.y-=fall*(.037+.085*smooth((5.31-q.y)/1.28))
            bind=mix(head,tail,gather*smooth((6.24-q.y)/.72))
        elif slotno==6:p.x+=.00065
        else:
            p.x+=.0005
            if q.y>5.788:bind='LidL' if q.x>0 else 'LidR'
        remap.append(add(p,bind))
    nv=0
    for line in (src/(tag+'.obj')).read_text().splitlines():
        row=line.split()
        if not row:continue
        if row[0]=='v':nv+=1
        if row[0]=='vt':tex.append(tuple(map(float,row[1:3])))
        if row[0]=='f':
            f=[v.split('/') for v in row[1:]]
            face([remap[int(v[0])-1] for v in f[::-1]],'hair',1.,[tex[int(v[1])-1] for v in f[::-1]])
            dyes[-1]=slotno
    assert len(remap)==nv
    print('CARDS',tag,nv)
for tag,slotno in [('ponytail01',5),('eyebrow005',6),('eyelashes01',7)]:cards(tag,slotno)
# Fit licensed garment surfaces to the game's calf, wrist and shoulder landmarks.
# Native MakeHuman axes are left, up, forward, in decimetres.
def wear(name):
    ids=[];coords=[]
    # Fitted to pants_wool.obj, zero-based garment indices, not scene/FBX indices.
    gusset=json.loads((src/'Gusset.json').read_text()) if name=='pants_wool' else {}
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
            if z>.62:wt=mix('Thigh'+side,hips,(z-.62)/.18)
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
        if str(len(ids)) in gusset:
            # Blend both inner thighs across the seam. Keep the pelvis as residual.
            l,r=gusset[str(len(ids))]
            assert .586<z<.80 and 0<=l<=1 and 0<=r<=1 and l+r<=1.000001
            wt={key:v for key,v in [('ThighL',l),('ThighR',r),(hips,1.-l-r)] if v>1e-6}
        ids.append(add((x,s*y,z),wt))
    print('FITTED',name,len(ids))
for garment in ('boots_ankle','pants_wool','gloves_hand'):wear(garment)
# Taped seams, side gores, reinforced yoke and double folded hood.
# The shell rises over each thigh independently. The centre zip is shared.
def torso(p):
    x,y,z=p
    if z>=1.064:return mix(hips,chest,(z-1.064)/.188)
    a=max(0,min(1,(1.064-z)/.222))*max(0,min(1,(x+.45)/.49))
    r=max(0,min(1,.5+y/.095))
    return {hips:1-a,'GoreL':a*(1-r),'GoreR':a*r}

stack(torso,'storm',[(z,x,0,r,w,*d) for z,x,r,w,*d in [
    (.842,-.011,.151,.208),(.856,-.01,.154,.209,'rust'),(.871,-.01,.14,.202),(.885,-.012,.151,.204),(.907,-.008,.14,.197),(.918,-.008,.146,.192),
    (.946,-.006,.135,.178),(.99,-.009,.123,.167),(1.021,-.007,.117,.163),
    (1.035,-.01,.113,.159),(1.071,-.008,.13,.158),(1.086,-.016,.123,.154),
    (1.121,-.011,.123,.148),(1.155,-.009,.111,.137),(1.182,-.009,.101,.125)]],32,.93,.041)
# Cut and drape one connected upper shell directly over the retargeted
# shoulder/arm topology. The separate skirt tucks behind it at the belt.
def field_shell():
    from math import exp
    loops=[]
    for f in polys:
        if min(verts[i].y for i in f)>4.4:continue
        if max(verts[i].y for i in f)>4.55:continue
        if any(fit[i][0].z<(.845 if fit[i][2]>.4 else 1.055) for i in f):continue
        loops.append(f[::-1])
    support={k for row in loops for k in row}
    pos={};skin={};sleeves={}
    for k in support:
        p,wt,a=fit[k];x,y,z=p; side=1 if y>=0 else -1
        # Thicker rain cloth bridges the small hollows of the torso, but
        # compresses where the webbing loads the clavicles.
        center=.215*side*a
        dx=x+.003
        dy=y-center
        length=math.hypot(dx,dy)+.00001
        u=dx/length;v=dy/length
        radial=.026+.005*sin(z*18)+.009*exp(-((z-1.10)/.09)**2)
        ease=radial*(1-a)+a*(.021+.009*exp(-((z-1.17)/.11)**2))
        tension=exp(-((abs(y)-.109)/.031)**2)*smooth((z-1.22)/.14)
        x+=u*ease-.009*tension-.006*smooth((z-1.205)/.18)
        y+=v*ease
        z+=.014*smooth((z-1.345)/.118)-.012*tension
        if a>.96:
            # Pull the elbow crease away from the inside of the sleeve.
            r=max(.046,.055+.01*smooth((z-.86)/.25))
            dr=max(0.,r-math.hypot(x,y-side*.215))
            x+=u*dr;y+=v*dr
        pos[k]=Vector((x,y,z));skin[k]=wt;sleeves[k]=a
    nextId=len(verts)
    def soften(strength):
        graph=defaultdict(set)
        for row in loops:
            for i,j in zip(row,row[1:]+row[:1]):
                graph[i].add(j);graph[j].add(i)
        avg={i:sum((pos[j] for j in ids),Vector())/len(ids) for i,ids in graph.items()}
        for i in avg:pos[i]=pos[i].lerp(avg[i],strength)
    soften(.31)
    # Subdivide the actual garment surface, retaining a shared underarm seam.
    for iteration in range(2):
        edges={};children=[]
        def mid(keys):
            nonlocal nextId
            key=tuple(sorted(keys))
            if key in edges:return edges[key]
            i=nextId;nextId+=1;edges[key]=i
            pos[i]=sum((pos[j] for j in keys),Vector())/len(keys)
            sleeves[i]=sum(sleeves[j] for j in keys)/len(keys)
            w=defaultdict(float)
            for j in keys:
                for name,t in skin[j].items():w[name]+=t/len(keys)
            skin[i]=w
            return i
        for row in loops:
            c=mid(row)
            e=[mid([i,j]) for i,j in zip(row,row[1:]+row[:1])]
            for n,i in enumerate(row):children.append([i,e[n],c,e[n-1]])
        loops=children
        soften(.53);soften(.27)
    ids={};tex={}
    for k,p in pos.items():
        x,y,z=p; t=sleeves[k]
        sign=1 if y>=0 else -1
        a=math.atan2(y-.215*sign*t,x+.004)
        # Cut on the bias. Only the inside of the bend, cuff and webbing
        # gather material. Long forearm sections remain under tension.
        def pleat(d,width):
            r=d/width
            return .54*exp(-((r-1.25)/1.15)**2)-exp(-r*r)
        inside=.13+.87*max(0.,cos(a-.23*sign))**2
        underarm=exp(-((z-1.303)/.048)**2)*max(0.,-sign*sin(a))
        sleeve=.0057*inside*pleat(z-1.115-.017*sin(a+sign),.009)
        sleeve+=.0044*inside*pleat(z-1.085+.016*sin(a),.008)
        sleeve+=.0037*pleat(z-.901+.013*cos(2*a+sign),.009)
        sleeve+=.0029*underarm*sin(59*z+2*a)
        strap=exp(-((abs(y)-.114)/.034)**2)*smooth((z-1.22)/.11)
        waist=pleat(z-1.132-.28*abs(y)-.016*sin(2*a),.015)
        folds=t*sleeve+(1.-t)*(.0036*waist-.008*strap)
        pt=(x+folds*cos(a),y+folds*sin(a),z)
        ids[k]=add(pt,skin[k]);tex[k]=(a/pi,z*3.)
    for row in loops:
        p=sum((pos[k] for k in row),Vector())/len(row)
        t=sum(sleeves[k] for k in row)/len(row)
        edge=1.442-.315*abs(p.y)+.081*p.x
        dye='rust' if p.z>edge and p.x<.04 else 'storm'
        if t>.82 and p.x<-.031 and abs(p.z-1.112)<.068:dye='rust'
        val=.94+.018*sin(p.z*29+12*p.y)-.14*max(0.,-p.x*6)
        face([ids[k] for k in row],dye,val,[tex[k] for k in row])
    print('MPFB_SHELL',len(support),len(pos),len(loops))
field_shell()
stack(chest,'rust',[(1.395,-.042,0,.132,.143),(1.432,-.06,0,.121,.154),
                    (1.485,-.032,0,.116,.12),(1.506,-.011,0,.101,.091)],28,1,.05)
for i in range(2):
    tube(chest,'storm' if i==0 else 'hem',[(.064,.076,1.47),(-.03,.122,1.464),(-.133,.123,1.419+i*.035),
        (-.177,0,1.374+i*.041),(-.13,-.121,1.42+i*.035),(-.028,-.122,1.47),(.071,-.076,1.49)],.019 if not i else .011)
# Cloth tape, staggered teeth and a metal slider. Stitch the short tape
# sections separately to keep the curved front aligned under arm motion.
zipline=[(.140,0,.863),(.136,0,.938),(.117,.004,1.034),(.124,.006,1.16),(.149,.009,1.267),(.119,.018,1.36),(.096,.022,1.445)]
tube(torso,'dark',zipline,.0043)
for s in (-1,1):
    tube(torso,'rust',[(x,y+s*.006,z) for x,y,z in zipline],.0027,6)
    for a,b in zip(zipline,zipline[1:]):
        count=max(1,round((b[2]-a[2])/.011))
        for n in range(count):
            p=Vector(a).lerp(Vector(b),(n+.5+.21*s)/count)
            tube(torso,'brass',[p+Vector((.004,.003*s,0)),p+Vector((.004,0,.0009))],.00087,4)
shape(chest,'alloy',(.105,.021,1.43),(.009,.012,.016))
tube(chest,'brass',[(.108,.021,1.434),(.115,.022,1.422),(.114,.028,1.403)],.0021,6)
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
    # Sealed knitted cuffs with a narrow adjustment tab.
    stack(fore,'storm',[(.821,0,.215*s,.049,.047),(.839,0,.215*s,.051,.047,'dark'),
        (.854,0,.215*s,.057,.054,'rust'),(.893,0,.215*s,.066,.058),(.903,0,.215*s,.049,.045)],24,.88,.03)
    for z in (.848,.865):
        cuff=[(.055*cos(j*pi/14),.215*s+.052*sin(j*pi/14),z) for j in range(29)]
        tube(fore,'thread',cuff,.00072,4)
    shape(arm,'rust',(-.009,s*.265,1.285),(.073,.016,.086))
    shape(arm,'hem',(-.009,s*.272,1.302),(.055,.005,.009))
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
# Field chart roll. The cloth wraps the tube, its open selvage curls
# around the two ends. Webbing returns to the lower frame behind the bag.
tube(pack,'salt',[(-.319,y,1.047+.16*y*y) for y in (-.168,-.159,-.114,-.087,0,.083,.112,.158,.166)],
     [.048,.053,.054,.048,.057,.048,.054,.053,.05],24)
for s in (-1,1):
    def wrap(a,d,y):
        return (-.319-d*cos(a),s*y,1.05+d*sin(a))
    tube(pack,'strap',[wrap(j*pi/16,.051,.09) for j in range(33)],.0085)
    tube(pack,'suede',[wrap(j*.27,.046-.00087*j,.167) for j in range(47)],.0037,6)
    tube(pack,'duck',[wrap(j*pi/16,.052,.151) for j in range(33)],.0025,6)
    tube(pack,'strap',[(-.32,.09*s,1.15),(-.351,.09*s,1.096),(-.374,.09*s,1.063),
                       (-.367,.09*s,1.013),(-.316,.09*s,.992),(-.22,.09*s,1.011)],.009)
    shape(pack,'brass',(-.377,.09*s,1.053),(.007,.03,.02))
    shape(pack,'strap',(-.382,.09*s,1.053),(.005,.017,.009))
    # Adjustable taped cuffs with contrasting pull loops, articulated with the forearm.
    armkey='Forearm'+('L' if s<0 else 'R')
    shape(armkey,'dark',(-.038,.25*s,.855),(.032,.024,.025))
    tube(armkey,'hem',[(-.045,.25*s,.86),(-.057,.266*s,.851),(-.045,.25*s,.846)],.003,6)
    tube(pack,'suede',[(-.284,.091*s,1.312),(-.3,.062*s,1.276),(-.317,.089*s,1.234)],.007)
    tube(pack,'thread',[(-.321,.096*s,1.227),(-.325,.06*s,1.231),(-.323,0,1.226)],.0013)
# Overlapping contour seams and a keeper for a worn copper belay clip.
for k in range(3):
    tube(pack,'strap',[(-.317,.092*j/6,1.119+.021*k-.007*cos(j*.28)) for j in range(-6,7)],.004,6)
tube(pack,'brass',[(-.306,.13+.019*cos(t*.24),1.235+.039*sin(t*.24)) for t in range(25)],.004)
tube(pack,'alloy',[(-.306,.149,1.218),(-.306,.149,1.249)],.005)
tube(pack,'strap',[(-.264,.123,1.295),(-.307,.13,1.276),(-.28,.135,1.251)],.007)
# Pivoted brass optical instrument. Its origin follows belt or palm.
for a,b,r,dye in [(-.066,.049,.037,'dark'),(-.064,-.042,.041,'brass'),(.025,.053,.047,'brass'),(.053,.057,.038,'lens')]:
    tube(optic,dye,[(.031+a,.174,.932),(.031+b,.174,.932)],r,24)
for j in range(28):
    a=j*pi/14
    tube(optic,'thread',[(.063,.174+.047*cos(a),.932+.047*sin(a)),(.076,.174+.047*cos(a),.932+.047*sin(a))],.0016,5)
# One mesh and one armature. UVs and vertex pigments survive FBX import.
# Loaded canvas settles against the waist. All attached fittings follow
# the same field so their relative locations survive the deformation.
for i,(x,y,z) in enumerate(points):
    if pack not in weights[i]:continue
    depth=max(0.,min(1.,(-x-13.)/18.))
    t=(z-115.)/25.
    x+=.87*t+.24*sin(.91*z+.14*y)*depth+.6*sin(.33*y-.3*z)
    y+=.72*sin(.12*z)+.56*t
    z-=1.65*depth+.064*y+1.09*math.exp(-(y/7)**2)*depth
    points[i]=(x,y,z)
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
        tone=skin_color.get(mesh.loops[i].vertex_index,colors[p.index]) if p.material_index==4 else colors[p.index]
        col.data[i].color=tone
        tex.data[i].uv=uv[p.index][j]
        # UVs carry linear colour even when the GPU skin factory drops vertex colours.
        r,g,b,_=tone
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
fit_object()
obj.select_set(True)
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Lin.blend'),compress=True)
bpy.ops.export_scene.fbx(filepath=str(out/'Lin.fbx'),object_types={'MESH','ARMATURE'},add_leaf_bones=False,
    use_selection=True,use_armature_deform_only=False,use_mesh_modifiers=False,bake_anim=False,axis_forward='-Y',axis_up='Z',
    apply_unit_scale=True,mesh_smooth_type='FACE',use_tspace=True)
print('LIN_BIND',len(points),sum(len(f)-2 for f in faces),len(bones),slots)
