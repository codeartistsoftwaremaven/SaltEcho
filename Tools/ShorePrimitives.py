"""Shared, scene-local mesh writers for the two static shore passes."""
import bpy, math
import numpy as np
from math import atan2, cos, sin, pi

def primitives(scene, tag, r, detail=True):
    names='Bed Sandstone Shale Basalt Salt Patina Bronze Snow Granite Light Hull Silk Lake Foam Rope Ink Timber Coursed'.split()
    palette=['d8cfc2','a65b42','743e30','392f2a','ffefd7','496859','ca9046','f0f6ff','706c74','57cbef','24565a','76bdbf','3b87ae','91e6ff','9b6a42','323a40','603c28','99533e']
    mats=[]
    for i,h in enumerate(palette):
        mat=bpy.data.materials.new(tag+' • '+names[i])
        mat['salt_id']=i
        mat.diffuse_color=tuple((v/255)**2.2 for v in bytes.fromhex(h))+(1.,)
        if i in (5,6,15):
            mat.metallic=.56
            mat.roughness=.36 if i!=15 else .12
        mats.append(mat)
    groups={}
    def folder(key):
        if key not in groups:
            group=bpy.data.collections.new(tag+' | '+key)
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

    return mats,folder,mesh,solid,finish,beam,box,extrusion,tor,band
