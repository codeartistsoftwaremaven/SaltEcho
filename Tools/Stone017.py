"""Construction details for the 017 edit. Coordinates come from Harbor17's site grid."""
from math import pi,cos,sin,sqrt

def dress(api):
    box,beam,solid,finish,band,extrusion,tor,r,crag=[api[v] for v in
        'box beam solid finish band extrusion tor r crag'.split()]
    # A clipped voussoir, battered outside, with a larger stone core.
    def ashlar(x,y,z,w,d,h,m=1,side=False):
        a=d*.5;b=h*.5
        t=min(a,b)*r(.08,.26)
        shape=[(-a+t,-b),(a-t*.54,-b),(a,-b+t),(a,b-.78*t),
               (a-t,b),(-a+.82*t,b),(-a,b-t),(-a,-b+t*1.17)]
        rings=[]
        lip=r(.019,.046)
        for hat,dx in [(lip,-w*.5),(0,-w*.5+lip),(0,w*.5)]:
            for u,v in shape:
                q=y+u*(1-hat/a)+r(-.009,.009)
                c=z+v*(1-hat/b)+r(-.01,.01)
                rings.append((q,-x-dx,c) if side else (x+dx,q,c))
        solid(rings,[tuple(reversed(range(8))),tuple(range(16,24))]+
              [(j+i,j+(i+1)%8,j+(i+1)%8+8,j+i+8) for i in range(8) for j in (0,8)],m,r(.72,1))
    def course(x,y,z,span,h,step,side=False):
        a=y-span*.5
        b=a+span
        while b-a>.1:
            d=min(r(.58,1.19)*step,b-a)
            if b-a-d<.64:d=b-a
            ashlar(x+r(-.036,.036),a+d/2,z,.46,d-.022,h-.022,1 if r(0,1)>.046 else 17,side)
            a+=d
    # Irregular joint lengths are confined to masonry infill. The vertical pier rhythm remains intact.
    for sign in [-1,1]:
        for i in range(25):
            course(65.41,sign*20.53,.58+i*1.15,10.55,1.15,2.43)
        for y in [11.7,14.11]:
            for i in range(19):
                for j in [-1,0,1]:
                    ashlar(63.38,sign*y+j*.6,.738+i*1.489,.39,.44,1.47)
            for i in [0,1,2,3]:
                ashlar(64.57,sign*y,28.54+i*.492,3.29+i*.157,2.16+.09*i,.48,2 if i==1 else 1)
            for i in range(4):
                ashlar(64.09,y*sign,.39+i*.79,2.19,2.43,.78)
            band(64.18,y*sign,2.07,2.24)
        for i in range(11):
            ashlar(64.21,sign*10.08,.643+i*1.269,.84,1.68,1.23)
    for k in range(4):
        course(65.44,0,25.65+k*.77,21.26,.765,2.5)
    for j in range(11):
        box(64.8,0,28.41+j*.135,1.1+.056*j,21.4,.11,1 if j%5 else 2)
    finish('Lock','10 | quarry beds • dressed returns')
    # A pair of recessed bronze-faced gate leaves, dark copper rivets and vertical rails.
    for sign in [-1,1]:
        for i in range(14):
            z=.86+1.62*i
            span=9.22 if z<=14 else sqrt(max(.1,9.21**2-(z-13.3)**2))
            for j in range(3):
                box(66.48,sign*(.16+(j+.5)*(span-.16)/3),z,.065,(span-.16)/3-.036,1.59,3,r(.63,.91))
            for j in [.43,span-.29]:
                box(66.396,j*sign,z,.095,.091,.103,6)
        for y in [4.76,8.57]:
            box(66.413,sign*y,7.08,.058,.071,14.16,2,.41)
        for i in range(2):
            for j in range(22):
                box(63.84,sign*(15.8+j*.43),22+i*1.66,.1,.043,.24 if j%5 else .56,2)
            box(64.5,sign*20.57,22.65+.69*i,1.56,10.9,.28,1)
    for j in range(6):
        course(65.18,-35.3,16.72+j*.94,16,.94,3.91)
    for k in range(3):
        box(69.5,0,30.15+k*.32,9.35-k*.71,52-k*2,.34,2)
    for k in range(13):
        y=26.67+.26*k
        x=66.95+1.3*sin(.6*k)
        ht=r(22.8,27.91)
        # Mineral wash on the deep back of the cleft, above the 14 m clearance.
        box(x,y,(ht+15.2)*.5,1.96,.28,ht-15.2,8,.7)
    for k in range(11):
        crag(59.2+r(-.2,1.5),16.9+k*.69,-.61,2.63,1.24,r(24,34))
    for y in [-31,-20,19]:
        for j in range(9):
            ashlar(64.49,y,5.85+j*1.15,.43,4.58,1.14,2)
        for i in range(3):
            ashlar(64.13,y,15.73+i*.41,1.2+.18*i,4.82+i*.26,.39)
        for i in range(6):
            beam((63.45,y-1.18+i*.44,9.6),(63.36,y-.98+i*.41,7.48-r(.01,1.31)),.04,.031,14)
        # Weathering builds down from the old splash zone.
        for j in range(38):
            ht=r(.05,.85)
            box(64.24,y+r(-2.12,2.12),7.94-ht*.5,.071,r(.013,.081),ht,4,.65)
    finish('Lock','11 | tide registers and tenons')
    # Broken salt crust, drips, spray shadow.
    for x,y,w in [(65.11,-35.4,17.8),(65.08,-20.5,10),(65.08,20.46,10),(66.36,0,18.8),(63.13,-11.7,2.3),(63.13,11.7,2.3)]:
        box(x,y,8,.078,w,.29,4,.69)
        for j in range(int(w*8)):
            q=r(-w/2,w/2)
            h=r(.17,.47)+.087*sin(q*6.1)
            box(x-.026,y+q,8+r(-.15,.15),.061,r(.045,.34),h,4,r(.6,.92))
    finish('Lock','12 | halite veins')
    # Build out the tall western pier all the way to the bed, with erosion grooves below the hawser.
    for k in range(18):
        course(-7.015,-34.6,.39+k*.765,6.58,.765,1.91)
        course(31.29,-4,.39+k*.765,5.88,.765,2.41,True)
    for j in range(4):
        ashlar(-7.62,-34.6,.68+j*1.39,1.72,5.28,1.37,2)
    box(-7.62,-34.6,6.83,1.42,5.05,3.62,2)
    for j in range(26):
        h=r(.03,.75)
        box(-8.4,-34.6+r(-2.12,2.12),7.85-h*.5,.08,r(.022,.112),h,4,.85)
    for j in range(3):
        ashlar(-4.3,-34.6,13.38+j*.39,6.99+j*.36,6.57+j*.15,.38)
    finish('Berths','13 | battered foot • rope wear')
    # Broken parallel beds and pilaster flutes tie the excavated vaults to their natural crowns.
    for i,(x,height) in enumerate([(-42,29),(-26,31),(-8,34),(10.2,38),(31,40),(51.6,38),(66,36)]):
        for k in range(3):
            dx=x+(k-1)*.61
            box(dx,-37.8,height/2,.46,1.74,height,2 if k==0 else 1)
            for j in range(int(height//2)):
                ashlar(37.05,dx,1+j*2,.46,.53,1.967,1,True)
        for j in range(5):
            ashlar(37.68,x,height-2.1+j*.364,2+j*.22,2.23+j*.17,.34,1,True)
        for k in range(4):
            crag(x+r(-2.13,2.17),-42.2,r(-1,1),1.83,3.61,height+r(.25,5.33))
    # Collapsed inclined timber ties beneath the northernmost openings.
    for x in [-36.,-20.,54.]:
        for dx in [-4.2,4.2]:
            box(x+dx,-38.47,5,1.3,3.04,10,1)
            box(x+dx,-38.44,8,1.45,3.13,.48,4)
        beam((x-4.6,-37.49,10.18),(x+5,-37.49,9.87),.62,.84,16)
        beam((x+3.76,-37.23,8.8),(x-.67,-37.23,4.59),.49,.39,16)
    finish('Berths','14 | eroded buttresses • broken ties')
    # A raised water supply following the old terraces, only seen on turning away from the gate.
    for k in range(8):
        x=-44+10*k
        z=23+.12*k
        for dx in [-4.55,4.55]:
            box(x+dx,41.89,z*.5,1.19,4.82,z,17)
            box(x+dx,41.89,8,1.28,4.94,.43,4)
        if k==3:continue
        for j in range(14):
            if k==4 and j in (2,3,4,5,6):continue
            def point(t,a):
                return x+a*cos(t*pi/14),z+a*sin(t*pi/14)
            extrusion(-41.52,4.08,[point(j,3.91),point(j,4.86),point(j+1,4.86),point(j+1,3.91)],1,r(.67,1),True)
        box(x,41.45,z+4.88,10,4.82,.69,2)
        box(x,39.33,z+5.65,10,.67,1.05,1)
    for x,y,z in [(-44,46,24),(-32,48,32),(-16,44,27),(21,48,31),(33,49,33),(92,-36,34),(103,-44,39)]:
        box(x,y,z/2,14,12,z,2)
        for j in range(4):
            box(x+j-1.4,y,z+j*.61,13.2-j*.72,11.7,.89,1)
        for j in range(4):
            box(x-5+j*3,y,z+4.51,1.33,6.3,4,17)
        if x!=-16:box(x,y,z+6.77,13,7.44,.91,1)
    finish('Coast','15 | high conduit • storehouses')
    # Rope, heel cleats and a fractured strake. Keep the climbing spline on the inboard side free.
    for x,y,h in [(-11.845,18.52,2.99),(-13.14,18.63,3.18),(-13.55,16.96,2.68)]:
        box(x,y,2.04,.21,.22,(h-2.04)*2,16)
        box(x,y,h,.299,.31,.093,6)
        for j in range(6):
            for i in range(16):
                def wrap(t):
                    u=t*pi/8
                    return (x+.179*cos(u),y+.169*sin(u),h-.47+(j+t/16)*.058)
                beam(wrap(i),wrap(i+1),.057,.059,14,.69+(i%2)*.24)
    for i in range(6):
        beam((-13.1,18.46,2.32+i*.105),(-10.7+i*.064,18.29,2.43+i*.134),.082,.102,16)
    for i in range(46):
        def cable(t):
            return (-13.17+t*.081,18.82+.072*sin(t*.37),2.81+.0031*(t-15)**2 if t<15 else 2.81-.034*(t-15))
        beam(cable(i),cable(i+1),.052,.061,14,.97 if i%2 else .68)
    finish('Berths','16 | forward rail • lashed cleats')
