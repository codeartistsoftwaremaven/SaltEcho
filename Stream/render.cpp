// Private software viewport for a Linux UE host without a Vulkan device.
// The UE process owns camera collision, character movement and the story.
#include "HarborScene.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <jpeglib.h>
using namespace SaltScene;
using namespace SaltHarbor;
using std::min;
using std::max;
constexpr int W=896,H=504,N=W*H,L=3072;
const double F=W*.5/tan(43*Pi/180.);
V sun=Normal({-.74,-.51,.64}), sx=Normal(Cross(sun,{0,0,1})), sy=Cross(sun,sx);
V eye,rightV,up,front,person,shine;
double phase,moving,journey,reply,tide,yaw,glow;
struct Pixel { float d; int face; };
Pixel mapZ[L*L],view[N],veil[N];
unsigned char rgb[N*3];
Mesh harbor,ship,lake,live,water;
struct Mat { V rgb; float light; int tone; };
std::vector<Mat> mats;
struct Screen { float x,y,z; };
Screen shadow(V p){
    p=p-V{50,13,6};
    return {float(L/2+20*Dot(sx,p)),float(L/2+20*Dot(sy,p)),float(500+Dot(sun,p))};
}
inline void fill(Screen a,Screen b,Screen c,int index,Pixel *buf,int w,int h){
    int x0=max(0,int(ceilf(min(a.x,min(b.x,c.x))))),x1=min(w-1,int(floorf(max(a.x,max(b.x,c.x)))));
    if(x0>x1)return;
    int y0=max(0,int(ceilf(min(a.y,min(b.y,c.y))))),y1=min(h-1,int(floorf(max(a.y,max(b.y,c.y)))));
    if(y0>y1)return;
    float bx=b.x-a.x,by=b.y-a.y,cx=c.x-a.x,cy=c.y-a.y;
    float det=bx*cy-by*cx;
    if(fabsf(det)<.00001f)return;
    float k=1.f/det; bx*=k; by*=k; cx*=k; cy*=k;
    for(int y=y0;y<=y1;++y){
        Pixel *row=buf+y*w;
        float u=(x0-a.x)*cy-(y-a.y)*cx,v=(y-a.y)*bx-(x0-a.x)*by;
        for(int x=x0;x<=x1;++x,u+=cy,v-=by){
            if(min(u,v)>=-.00001f && u+v<=1.00001f){
                float z=a.z+(b.z-a.z)*u+(c.z-a.z)*v;
                if(z>row[x].d)row[x]={z,index};
            }
        }
    }
}
inline Screen project(V p){
    double z=1/Dot(p,front);
    return {float(W*.5+F*z*Dot(p,rightV)),float(H*.411-F*z*Dot(p,up)),float(z)};
}
enum { Orange=SkinCount, Dark, Canvas, Reflect, Glass };
constexpr V coat[]={ {231,84,24},{35,34,36},{80,83,70},{253,212,131},{32,103,123} };
void prepare(const Mesh& m){
    for(auto& f:m.Faces){
        V n=Normal(Cross(f.B-f.A,f.C-f.A));
        int t=f.Tone;
        V albedo;
        if(t<SkinCount){
            V v=Colors[t]; albedo=V{sqrt(v.X),sqrt(v.Y),sqrt(v.Z)}*255;
        }else albedo=coat[t-SkinCount];
        mats.push_back({albedo*f.Shade,float(max(0.,Dot(n,sun))),t});
    }
}
void draw(const Mesh& m,int base,Pixel* target=view){
    constexpr double near=.085;
    for(auto& f:m.Faces){
        int i=base++;
        V pts[]={f.A-eye,f.B-eye,f.C-eye};
        double d[]={Dot(pts[0],front),Dot(pts[1],front),Dot(pts[2],front)};
        if(max(d[0],max(d[1],d[2]))<near)continue;
        if(min(d[0],min(d[1],d[2]))>=near){
            fill(project(pts[0]),project(pts[1]),project(pts[2]),i,target,W,H);
            continue;
        }
        Screen q[4]; int k=0;
        for(int j=0,l=2;j<3;l=j++){
            if((d[j]>=near)!=(d[l]>=near))
                q[k++]=project(pts[l]+(pts[j]-pts[l])*((near-d[l])/(d[j]-d[l])));
            if(d[j]>=near)q[k++]=project(pts[j]);
        }
        for(int j=2;j<k;j++)fill(q[0],q[j-1],q[j],i,target,W,H);
    }
}
void transform(Mesh& m,size_t first,double a,V t){
    V x{cos(a),sin(a),0},y{-sin(a),cos(a),0};
    auto move=[&](V p){return t+x*p.X+y*p.Y+V{0,0,p.Z};};
    for(size_t j=first;j<m.Faces.size();++j){
        Face& f=m.Faces[j];f.A=move(f.A);f.B=move(f.B);f.C=move(f.C);
    }
}
void surveyor(Mesh& m){
    double h=.031*cos(phase*2)*moving;
    auto tube=[&](V a,V b,double r,double s,int color){m.Rod(a,b,r,s,color,12);};
    auto box=[&](V p,V size,int t){ m.Brick(p,size,t); };
    tube({0,0,.78+h},{0,0,1.06+h},.184,.164,Orange);
    tube({0,0,1.06+h},{0,0,1.39+h},.164,.211,Orange);
    tube({0,0,.99+h},{0,0,1.046+h},.19,.18,Dark);
    tube({0,0,1.39+h},{0,0,1.49+h},.211,.12,Orange);
    tube({0,0,1.46+h},{0,0,1.545+h},.16,.144,Dark);
    tube({0,0,1.53+h},{0,0,1.69+h},.117,.146,Orange);
    tube({0,0,1.69+h},{0,0,1.765+h},.146,.099,Orange);
    tube({0,0,1.765+h},{0,0,1.79+h},.1,.04,Reflect);
    box({.107,0,1.654+h},{.115,.212,.123},Glass);
    box({-.14,0,1.45+h},{.157,.33,.128},Orange);
    box({-.217,0,1.211+h},{.211,.325,.461},Dark);
    box({-.305,0,1.247+h},{.101,.29,.31},Canvas);
    box({-.33,0,1.128+h},{.087,.292,.158},Dark);
    box({-.363,0,1.295+h},{.011,.18,.034},Reflect);
    tube({-.24,.127,1.42+h},{-.24,.127,1.96+h},.012,.005,Dark);
    tube({-.242,-.22,1.466+h},{-.242,.22,1.466+h},.075,.075,Canvas);
    for(double s:{-1.,1.}){
        double u=s*sin(phase)*moving, k=max(0.,s*cos(phase))*moving;
        V hip{0,.1*s,.847+h}, knee{.19*u+.09*k,.113*s,.476+.038*fabs(u)};
        V foot{.33*u-.146*k,.12*s,.129+.153*k};
        tube(hip,knee,.118,.087,Canvas);
        tube(knee,foot,.093,.07,Dark);
        box(foot+V{.045,0,-.053},{.262,.152,.13},Dark);
        tube(foot,foot+V{0,0,.131},.082,.093,Canvas);
        V shoulder{0,.211*s,1.362+h},elbow{-.12*u-.028,.267*s,1.069+h};
        V hand=elbow+V{.104-.123*u,.02*s,-.247+.087*fabs(u)};
        tube(shoulder,elbow,.113,.079,Orange);
        tube(shoulder*.55+elbow*.45,shoulder*.46+elbow*.54,.106,.105,Reflect);
        tube(elbow,hand,.084,.065,Orange);
        tube(hand,hand+V{.04,0,-.122},.075,.052,Dark);
        box({-.36,.111*s,1.237+h},{.013,.028,.39},Dark);
        box({-.2,.197*s,1.11+h},{.134,.086,.185},Canvas);
    }
    transform(m,0,yaw*Pi/180.,person-V{0,0,.937});
}
void memory(){
    live.Faces.clear(); water.Faces.clear();
    if(Dot(eye-person,eye-person)>1.3)surveyor(live);
    tide=Tide(journey);glow=0;
    if(tide>0){
        double p=VoyageProgress(journey);auto b=Sample(p);
        shine={b.X,b.Y,Water+.057*sin(2.3*journey)};
        glow=tide;
        size_t a=live.Faces.size();
        live.Faces.insert(live.Faces.end(),ship.Faces.begin(),ship.Faces.end());
        transform(live,a,Heading(p),shine);
        water.Faces=lake.Faces;
        transform(water,0,0,{.32*sin(journey*.75),journey*.05,Water-(1-tide)*.27});
        for(double s:{-1.,1.}){
            V last{};
            for(int j=0;j<=26;++j){
                double u=p-.019-.006*j;if(u<0)break;
                auto q=Sample(u);double r=s*(.56+j*.052),ang=Heading(u);
                V x{q.X-r*sin(ang),q.Y+r*cos(ang),Water-.054+.042*sin(j*.8-journey*4)};
                if(j && j%6)live.Rod(last,x,.04-.00138*j,.038-.00138*j,Light,5);
                last=x;
            }
        }
    }
    if(reply>=ReplyOne){
        shine={98.9,31,2.17};
        glow=.5+exp(-3*(reply-(reply<ReplyTwo?ReplyOne:ReplyTwo)));
        double end=ChartProgress(reply)*(ChartCount-1);
        for(int j=0;j<end;++j){
            auto a=Chart(j),b=Mix(a,Chart(j+1),Unit(end-j));
            live.Rod({a.X,a.Y,1.15},{b.X,b.Y,1.15},.031,.031,Light,6);
        }
        for(double t:{ReplyOne,ReplyTwo}){
            double r=(reply-t)*1.8;
            if(r<=0||r>=2.7)continue;
            auto pt=[r](double a){return V{98.9+r*cos(a),31+r*sin(a),1.21};};
            for(int i=0;i<36;++i)live.Rod(pt(i*Pi/18),pt((i+1)*Pi/18),.018,.015,Light,4);
        }
    }
}
inline double visibility(V p){
    auto q=shadow(p); int x=int(q.x),y=int(q.y);
    if(x<1||y<1||x>=L-1||y>=L-1)return 1;
    float z=q.z+.113f; Pixel* a=mapZ+y*L+x;
    double u=q.x-x,v=q.y-y;
    return ((a[0].d<=z)*(1-u)+(a[1].d<=z)*u)*(1-v)
         + ((a[L].d<=z)*(1-u)+(a[L+1].d<=z)*u)*v;
}
double noise(V p){
    int x=int(floor(p.X)),y=int(floor(p.Y));
    auto h=[](unsigned i,unsigned j){
        unsigned a=i*1164539u+j*2158183u;
        a=1664525u*(a^(a>>9))+1013904223u;
        return (a>>20)/4095.-.5;
    };
    double u=Ease(p.X-x),v=Ease(p.Y-y);
    return (h(x,y)*(1-u)+h(x+1,y)*u)*(1-v)+(h(x,y+1)*(1-u)+h(x+1,y+1)*u)*v;
}
V radiance(int i,V ray){
    Pixel g=view[i];
    double a=Unit(ray.Z*.90+.02);
    V c=V{252,228,201}*(1-a)+V{63,120,156}*a;
    if(g.d>0){
        double z=1./g.d; V p=eye+ray*z;
        const Mat& m=mats[g.face];
        int t=m.tone;
        double v=visibility(p),light=m.light*v;
        double cave=Unit((p.X-65)/11)*Unit((p.Y-24)*.42)*Unit((13-p.Z)*.37);
        double sky=(.55+.13*v)*(1-.41*cave);
        double d=1;
        if(t==Bed||t==Salt){
            d=1.085+.085*noise(p*1.18)+.073*noise(p*7.5);
            double dx=p.X-person.X,dy=p.Y-person.Y,sh=dx*.83+dy*.56,r=dx*.56-dy*.83;
            if(sh>-.2&&sh<2.1)
                d*=1-.37*Unit(1.3-7*r*r)*Unit(4-2*sh)*Unit((sh+.2)*6);
        }else if(t<=Bronze||t==Granite){
            V uv{p.X+p.Y*.97,p.Z*3.2+p.X*.14,0};
            d=1+.14*noise(uv*2.1)+.21*noise(uv*.47);
        }
        if(t>=SkinCount)sky+=.095;
        c={m.rgb.X*(.77*sky+.84*light),m.rgb.Y*(.90*sky+.71*light),m.rgb.Z*(1.07*sky+.53*light)};
        c=c*d+V{5,9,12};
        if(t==Patina||t==Bronze)c=c+V{38,32,20}*(light*light);
        if(t==Light)c={147,255,255};
        if(t==Hull||t==Silk)c=c*.56+V{22,134,176}*(.45+.72*tide);
        if(glow>0){
            V h=p-shine;c=c+V{20,115,161}*(glow/(1+.096*Dot(h,h)));
        }
        double mist=Unit(1-1/(1+.004*z+.000015*z*z))*(1-.8*cave);
        c=c*(1-mist)+V{231,218,206}*mist;
    }
    if(tide>0 && veil[i].d>g.d){
        auto& m=mats[veil[i].face];V p=eye+ray*(1./veil[i].d);
        double b=.62+.46*noise(p*1.2)+.16*noise(p*5.);
        V wave=m.tone==Foam?V{180,255,255}:V{3,65,109}+m.rgb*b;
        c=c*(1-.59*tide)+wave*(.68*tide);
    }
    if(glow>0){
        V h=shine-eye;double along=Dot(h,ray)/Dot(ray,ray);
        if(along>0 && along*g.d<1.3){
            V r=h-ray*along;c=c+V{34,85,96}*(glow/(1+.59*Dot(r,r)));
        }
    }
    return c;
}
void render(double angle,double elev){
    double a=angle*Pi/180.,b=elev*Pi/180.;
    front={cos(a)*cos(b),sin(a)*cos(b),sin(b)};
    rightV={-sin(a),cos(a),0};up=Cross(front,rightV);
    memory();mats.resize(harbor.Faces.size());prepare(live);prepare(water);
    memset(view,0,sizeof(view));memset(veil,0,sizeof(veil));
    draw(harbor,0);draw(live,harbor.Faces.size());
    draw(water,harbor.Faces.size()+live.Faces.size(),veil);
    #pragma omp parallel for num_threads(5) schedule(dynamic,8)
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        double u=(x-W*.5)/F,v=(H*.411-y)/F;
        int i=y*W+x;
        V col=radiance(i,front+rightV*u+up*v)*(1-.128*(u*u+v*v));
        auto byte=[](double c){return (unsigned char)min(255.,max(0.,c));};
        rgb[i*3]=byte(col.X);rgb[i*3+1]=byte(col.Y);rgb[i*3+2]=byte(col.Z);
    }
}
void sendFrame(bool single){
    jpeg_compress_struct c{}; jpeg_error_mgr e{};
    c.err=jpeg_std_error(&e); jpeg_create_compress(&c);
    unsigned char* mem=nullptr; unsigned long size=0;
    jpeg_mem_dest(&c,&mem,&size);
    c.image_width=W;c.image_height=H;c.input_components=3;c.in_color_space=JCS_RGB;
    jpeg_set_defaults(&c);jpeg_set_quality(&c,single?88:76,TRUE);
    jpeg_start_compress(&c,TRUE);
    while(c.next_scanline<H){
        JSAMPROW row=rgb+c.next_scanline*3*W;
        jpeg_write_scanlines(&c,&row,1);
    }
    jpeg_finish_compress(&c);
    uint32_t n=uint32_t(size);
    if(!single)fwrite(&n,4,1,stdout);
    fwrite(mem,size,1,stdout);fflush(stdout);free(mem);
    jpeg_destroy_compress(&c);
}
int main(int argc,char**){
    harbor.BuildHarbor();ship.BuildFerry();lake.BuildLake();prepare(harbor);
    for(auto& f:harbor.Faces)fill(shadow(f.A),shadow(f.B),shadow(f.C),0,mapZ,L,L);
    char line[1024];
    double angle,elev;
    while(fgets(line,sizeof(line),stdin)){
        if(sscanf(line,"%lf%lf%lf%lf%lf%lf%lf%lf%lf%lf%lf%lf%lf",
            &eye.X,&eye.Y,&eye.Z,&angle,&elev,&person.X,&person.Y,&person.Z,
            &yaw,&phase,&moving,&journey,&reply)!=13)return 2;
        render(angle,elev);sendFrame(argc>1);
    }
}
