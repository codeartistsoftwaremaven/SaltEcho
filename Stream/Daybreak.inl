// Dawn on the salt pan. World distances below are metres.
// Reflect the actual quay from below the dry bed, omitting subsurface faces.
Pixel mirrorView[N/4];
void reflectSite(Bins& out,int from,int end){
    if(front.Z>.56 || eye.X>76)return;
    V e=eye,f=front,u=up;
    e.Z=-e.Z; f.Z=-f.Z; u.Z=-u.Z;
    auto point=[&](V p,double z){
        return Screen{float(.5*(W*.5+F*Dot(p,rightV)/z)),
                      float(.5*(H*.411-F*Dot(p,u)/z)),float(1./z)};
    };
    for(int index=from;index<end;++index){
        auto& a=harbor.Faces[index];
        if(a.Tone==Bed || (a.A.Z<.12 && a.B.Z<.12 && a.C.Z<.12))continue;
        V p=a.A-e,q=a.B-e,r=a.C-e;
        double x=Dot(p,f),y=Dot(q,f),z=Dot(r,f);
        if(min(x,min(y,z))<.12)continue;
        out.push(point(p,x),point(q,y),point(r,z),index,W/2,H/2);
    }
}

inline V mixRGB(V a,V b,double f){return a+(b-a)*f;}
double wash(double a,double b,double k){return Ease((k-a)/(b-a));}
V skyColor(V ray){
    V dir=Normal(ray);
    double h=Unit(dir.Z*1.75),west=Unit(.35*dir.X-.79*dir.Y);
    V sky=mixRGB({241,211,172},{45,87,139},std::sqrt(h));
    V uv=dir*(2./max(.06,dir.Z));
    double cloud=noise(uv*.9)+.46*noise(uv*2.7)+.17*noise(uv*7.8);
    sky=mixRGB(sky,{246,214,186},wash(.14,.53,cloud)*(.27+.59*west)*wash(.065,.21,h));
    V diff=dir-Normal({.43,-.92,.265});
    return sky+V{102,63,29}*(west*west/(.19+Dot(diff,diff)*4.6));
}

V brine(int i,double fine,double rough){
    int x=i%W,y=i/W;
    int j=min(H/2-1,max(0,int(.5*y+fine*2.7+rough*3.8)));
    int k=min(W/2-1,max(0,int(.5*x+fine*1.4)));
    Pixel g=mirrorView[j*(W/2)+k];
    if(!g.d)return {176,184,186};
    const Mat& m=mats[g.face];
    V a=m.rgb*(.52+.34*m.light);
    return mixRGB(a,V{201,176,151},.96/(1+145*g.d));
}

V ground(V p,int i,double vis,double z,double hall){
    V uv{p.X,p.Y,0};
    double grain=noise(p*14.02)*Unit(16./z);
    double salt=noise(p*2.79);
    double s=noise(V{p.X*.102,p.Y*.215,0})+.24*noise(p*.66)+.12*salt;
    double band=sin(p.Y*.48+p.X*.14+2.*s);
    double wet=wash(.207,.303,s+.15*band+.09*noise(p*1.26))*(1-hall);
    double rim=4*wet*(1-wet);
    // Polygons shrink and buckle at their boundaries as the brine evaporates.
    double crust=0;
    if(z<31.){
        double x=uv.X*.78+.056*salt,y=uv.Y*.78+.048*salt;
        int ix=int(floor(x)),iy=int(floor(y));
        double a=5,b=6;
        for(int k=-1;k<=1;++k)for(int l=-1;l<=1;++l){
            int h=ix+k,j=iy+l;
            double dx=h+.49+.81*noise({double(h),double(j),0})-x;
            double dy=j+.49+.78*noise({double(j+113),double(h-8),0})-y;
            double v=dx*dx+dy*dy;
            if(v<a){b=a;a=v;}else if(v<b)b=v;
        }
        double edge=std::sqrt(b)-std::sqrt(a);
        crust=(.19*wash(.12,.015,edge)-.34*wash(.036,.004,edge))*Unit((31-z)*.07);
    }
    // A raised, dry salt lip scatters light across the edges of pools.
    double crystal=wash(.18,.49,noise(p*41.)) * wash(13.,3.,z);
    crust+=crystal*(.056+.16*rim)*(1.-wet);
    double light=vis*(1-hall);
    V c=mixRGB({129,147,169},{250,235,213},light);
    c=c*(.956+.13*grain+.135*salt+.091*s+crust+.14*rim);
    if(wet>0){
        double w=Unit(1-std::abs(eye.Z)/max(z,1.));
        V refl=brine(i,grain,salt);
        c=mixRGB(c,mixRGB({83,103,119},refl,.28+.72*w),wet*.91);
    }
    double dx=p.X-person.X,dy=p.Y-person.Y;
    double sh=dx*.43+dy*.903,r=dx*.903-dy*.43;
    if(sh>-.28&&sh<3.16){
        double t=Unit(sh*.317),width=.195+.162*t;
        double fall=Unit((sh+.25)*3)*Unit((3.15-sh)*2)*Unit((width-std::abs(r))/.09);
        c=c*(1.-(.12+.39*vis)*fall*(1.-wet*.34));
    }
    c=c*(1.-.32*Unit(1.-3.*(dx*dx+dy*dy)));
    return mixRGB(c,V{35,50,63}*(1.+.25*salt+.3*grain+crust),hall);
}
V radiance(int i,V ray){
    Pixel g=view[i];
    if(basin.Inside){
        const V air{8,22,32};
        if(g.d<=0)return air;
        const Mat& m=mats[g.face];
        const double distance=1./g.d;
        V c;
        if(m.tone==Lake)c={7,52,61};
        else if(m.tone==Light||m.tone==Foam||m.tone==Silk)c=m.rgb*1.4;
        else {
            double torch=Unit(1.-distance*.095)*Unit(3.*Dot(Normal(ray),front)-2.);
            c=m.rgb*(.23+.28*m.light+.85*torch)+V{0.,6.,11.};
        }
        return mixRGB(c,air,1.-std::exp(-.006*distance));
    }
    V c;
    double west=Unit(.39*ray.X-.78*ray.Y);
    V air=mixRGB({171,186,204},{255,205,151},west);
    if(g.d<=0)c=skyColor(ray);
    else{
        double z=1./g.d;
        V p=eye+ray*z;
        const Mat& m=mats[g.face];
        int t=m.tone;
        double v=visibility(p),light=m.light*v;
        double hall=wash(65,79,p.X)*wash(18,26,p.Y)*wash(19,12,p.Z);
        double well=Unit(1.-.023*((p.X-94)*(p.X-94)+(p.Y-31)*(p.Y-31)));
        hall*=1.-.34*well;
        if(t==Bed || (t==Salt && p.Z<.012)){
            c=ground(p,i,v,z,hall);
            if(t==Salt)c=mixRGB(c,m.rgb,.13);
        }
        else{
            double skylight=(.52+.094*v)*(1-.63*hall);
            V color=m.rgb;
            V uv{p.X*.85+p.Y,p.Z,0};
            if(t==Sandstone || t==Shale || t==Basalt || t==Granite){
                double strata=noise({uv.X*.31,uv.Y*6.9+noise(uv*.86),0});
                double grain=noise(uv*13.)*Unit(43./z);
                double stain=noise({uv.X*3.55,uv.Y*.118,0});
                double d=noise(uv*1.56);
                double seam=wash(.36,.485,strata+.108*d)*Unit(44./z);
                double chip=noise(uv*31.);
                seam*=1.+.72*chip*wash(22.,4.,z);
                double salt=wash(.69,.12,std::abs(p.Z-8.+.235*d));
                double streak=wash(.26,.52,stain+.15*d)*wash(3.75,.55,std::abs(p.Z-7.12));
                color=color*(.87+.30*strata+.25*grain+.33*stain+.17*d-.23*seam);
                color=mixRGB(color,{228,206,179},Unit(.82*salt+.71*streak+.19*wash(1.3,.05,p.Z)));
                if(t==Granite && z>89.)color=color*(.76+.19*d+.38*stain);
            }else if(t==Snow){
                double e=noise(uv*.15)+.62*noise(uv*.46);
                color=mixRGB({90,100,118},{251,248,244},wash(-.4,.075,e+.24*m.light));
            }else if(t==Bronze || t==Patina){
                double copper=noise(uv*2.48)+.73*noise(uv*11.24);
                color=mixRGB(color,{42,105,103},wash(.07,.56,copper));
                double runs=noise({uv.X*13.,uv.Y*.89,0});
                color=mixRGB(color,{35,128,121},.66*wash(.16,.49,runs+.18*copper));
                color=color*(.95+.28*noise(uv*17.6));
            }else if(t==Salt){
                color=color*(.87+.23*noise(uv*6.41));
            }
            if(t>=SkinCount){
                skylight+=.205;
                color=color*(.98+.136*noise(uv*66.)+.085*noise(uv*16.));
            }
            c={color.X*(.75*skylight+1.05*light),color.Y*(.92*skylight+.76*light),color.Z*(1.23*skylight+.49*light)};
            c=c+V{4,8,13};
            if(t==Patina||t==Bronze){
                c=c+V{85,68,38}*(light*light)+V{12,25,25}*(1.-hall);
                if(p.X>92 && p.Y>20 && p.Z<2.5){
                    double face=Unit(.1+m.light+noise({p.X*9,p.Y*8,p.Z})*.22);
                    c=c+(t==Bronze?V{126,80,38}:V{21,54,49})*(.29+.62*face);
                }
            }
            // Recessed bronze inlays and salt deposits on the basalt chart.
            // The underlying course always comes from RegisterAndChart.
            if(t==Basalt && std::abs(p.Z-1.09)<.003 && std::abs(p.X-98.9)<2.9){
                double a=p.X-98.9,b=p.Y-31.;
                double r=sqrt(a*a+b*b);
                if(r<2.88){
                    double h=noise({a*.94,b*1.26,0})+.36*noise({a*2.4,b*3.6,0});
                    double contour=wash(.16,.01,std::abs(std::remainder(6.*h+2.*std::abs(b),1.)));
                    double compass=wash(.02,.002,std::abs(r-2.57))+wash(.017,.002,std::abs(r-2.51));
                    double patina=noise({a*6.,b*6.,0});
                    double rim=wash(2.85,2.6,r)*wash(2.45,2.58,r);
                    c=c+V{14,31,28}*((.83+patina)*contour*wash(2.51,2.,r));
                    c=c+V{110,73,34}*((.57+patina)*compass+.19*rim);
                }
            }
            if(t==Light)c={160,255,255};
            if(t==Hull)c=c*.55+V{7,68,89}*(.6+.48*tide);
            if(t==Silk)c=c*.57+V{145,199,173}*(.45+.59*tide);
        }
        if(p.X>72 && p.Y>16){
            // The opening in the roof is centred above the second bell.
            double dx=p.X-94.0-.105*p.Z,dy=p.Y-31.+.155*p.Z;
            double shaft=wash(4.8,2.4,std::abs(dx))*wash(4.65,2.2,std::abs(dy));
            double k=shaft*(.68+.32*noise({dx*1.92,dy*1.83,0}));
            c=c+V{44,64,79}*k*(.45+.7*m.light);
            if(t==Bronze||t==Patina)c=c+m.rgb*(k*.49);
            if(t==Bed)c=c*(1.-.36*wash(2.2,.45,std::abs(dx))*wash(2.3,.59,std::abs(dy)));
            if(reply>=ReplyOne) {
                double line=wash(2.3,.05,std::abs(p.Z-8.));
                double bloom=wash(0.,1.,reply-ReplyOne-.095*std::abs(p.X-98.9));
                c=c+V{10,57,71}*(line*bloom*hall);
            }
        }
        if(glow>0){
            V h=p-shine;
            c=c+V{13,76,103}*(glow/(1+.092*Dot(h,h)));
        }
        // Dry suspended dust, strongest at the ground and on the lit horizon.
        double dust=wash(9.,.2,p.Z)*wash(18.,92.,z)*(.18+.18*west);
        double depth=1.-1./(1.+.0026*z+.000009*z*z);
        double veilAmount=Unit(depth+dust)*(1-.91*hall);
        V haze=mixRGB(air,{255,218,178},.63*wash(8.,0.,p.Z));
        c=mixRGB(c,haze,veilAmount);
        if(z>100 && p.Z>34)c=mixRGB(c,V{193,209,235},.17);
    }
    // Integrate a short section of the dusty column under the open skylight.
    if(eye.X>66. && eye.Y>16. && g.d>0) {
        double limit=min(39.,1./g.d), volume=0.;
        for (int k=0;k<8;++k) {
            V p=eye+ray*(limit*(k+.5)/8.);
            double x=p.X-94.-.105*p.Z, y=p.Y-31.+.155*p.Z;
            volume+=wash(3.85,1.1,std::abs(x))*wash(4.46,.92,std::abs(y))*wash(0.,5.2,p.Z);
        }
        c=mixRGB(c,{151,207,237},min(.33,volume*limit*.0053));
    }
    if(tide>0 && veil[i].d>g.d){
        auto& m=mats[veil[i].face];V p=eye+ray*(1./veil[i].d);
        // Broad troughs: keep the sightline beneath the sail almost clear.
        double roll=noise({p.X*.24+journey*.085,p.Y*.57,0});
        double ripples=noise({p.X*.67,p.Y*2.18+journey*.2,0});
        double lx=p.X-shine.X,ly=p.Y-shine.Y;
        double clarity=.29+.71*wash(2.5,9.,lx*lx+ly*ly);
        V wave=m.tone==Foam?V{63,135,145}:V{2,38,61}+m.rgb*(.29+.19*roll+.085*ripples);
        double beam=wash(.39,.545,roll+.25*ripples);
        c=mixRGB(c,wave+V{23,59,65}*beam,tide*clarity*.68);
    }
    if(glow>0){
        V h=shine-eye;double along=Dot(h,ray)/Dot(ray,ray);
        if(along>0 && along*g.d<1.3){
            V r=h-ray*along;c=c+V{18,50,58}*(glow/(1+.59*Dot(r,r)));
        }
    }
    return c;
}
