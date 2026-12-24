// Private software viewport for a Linux UE host without a Vulkan device.
// The UE process owns camera collision, character movement and the story.
#include "HarborScene.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <omp.h>
#include <jpeglib.h>
using namespace SaltScene;
using namespace SaltHarbor;
using std::min;
using std::max;
constexpr int W=896,H=504,N=W*H,L=3072;
const double F=W*.5/tan(43*Pi/180.);
V sun=Normal({-.43,-.903,.559}), sx=Normal(Cross(sun,{0,0,1})), sy=Cross(sun,sx);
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
    p=p-V{30,4,6};
    return {float(L/2+14.6*Dot(sx,p)),float(L/2+14.6*Dot(sy,p)),float(500+Dot(sun,p))};
}
inline void fill(Screen a,Screen b,Screen c,int index,Pixel *buf,int w,int h,int lo=0){
    int x0=max(0,int(ceilf(min(a.x,min(b.x,c.x))))),x1=min(w-1,int(floorf(max(a.x,max(b.x,c.x)))));
    if(x0>x1)return;
    int y0=max(lo,int(ceilf(min(a.y,min(b.y,c.y))))),y1=min(h-1,int(floorf(max(a.y,max(b.y,c.y)))));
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
// Project contiguous ranges, then rasterize disjoint scanline bands. Keep
// primitive order within a band so ties give the same result for every run.
constexpr int Chunks=12, Rows=12, Bands=(H+Rows-1)/Rows;
struct Work {Screen a,b,c; int id;};
struct Bins {
    std::vector<Work> band[Bands];
    void clear(){ for(auto& row:band)row.clear(); }
    void push(Screen a,Screen b,Screen c,int id,int w,int h){
        if(max(a.x,max(b.x,c.x))<0 || min(a.x,min(b.x,c.x))>=w)return;
        int first=max(0,int(ceilf(min(a.y,min(b.y,c.y)))));
        int last=min(h-1,int(floorf(max(a.y,max(b.y,c.y)))));
        if(last<first)return;
        for(int j=first/Rows;j<=last/Rows;++j) band[j].push_back({a,b,c,id});
    }
};
Bins bins[2*Chunks+2];
void draw(const Mesh& m,int base,Bins& out,int from,int end){
    constexpr double near=.085;
    for(int idx=from;idx<end;++idx){
        auto& f=m.Faces[idx];
        int i=base+idx;
        V pts[]={f.A-eye,f.B-eye,f.C-eye};
        double d[]={Dot(pts[0],front),Dot(pts[1],front),Dot(pts[2],front)};
        if(max(d[0],max(d[1],d[2]))<near)continue;
        if(min(d[0],min(d[1],d[2]))>=near){
            out.push(project(pts[0]),project(pts[1]),project(pts[2]),i,W,H);
            continue;
        }
        Screen q[4]; int k=0;
        for(int j=0,l=2;j<3;l=j++){
            if((d[j]>=near)!=(d[l]>=near))
                q[k++]=project(pts[l]+(pts[j]-pts[l])*((near-d[l])/(d[j]-d[l])));
            if(d[j]>=near)q[k++]=project(pts[j]);
        }
        for(int j=2;j<k;j++)out.push(q[0],q[j-1],q[j],i,W,H);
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
    // Survey harness, rolled field map and stitched storm hood.
    tube({0,0,1.76+h},{0,0,1.79+h},.109,.055,Orange);
    tube({-.104,-.14,1.501+h},{-.104,.14,1.501+h},.063,.063,Orange);
    tube({-.275,-.202,1.015+h},{-.275,-.202,1.405+h},.063,.063,Reflect);
    for(double z:{1.042,1.323,1.406})
        tube({-.275,-.202,z+h},{-.275,-.202,z+.027+h},.065,.065,Dark);
    for(double side:{-1.,1.}){
        double y=.11*side;
        box({-.375,y,1.246+h},{.016,.042,.059},Reflect);
        tube({-.378,y,1.339+h},{-.373,-y,1.147+h},.007,.007,Canvas);
        tube({-.242,y,1.402+h},{-.242,y,1.533+h},.02,.02,Dark);
        tube({-.162,.15*side,1.434+h},{-.068,.19*side,1.27+h},.033,.026,Canvas);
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
#include "Daybreak.inl"
void render(double angle,double elev){
    double a=angle*Pi/180.,b=elev*Pi/180.;
    front={cos(a)*cos(b),sin(a)*cos(b),sin(b)};
    rightV={-sin(a),cos(a),0};up=Cross(front,rightV);
    memory();mats.resize(harbor.Faces.size());prepare(live);prepare(water);
    static const int threads=min(18,omp_get_max_threads());
    #pragma omp parallel num_threads(threads)
    {
    #pragma omp for schedule(dynamic,1)
    for(int job=0;job<2*Chunks+2;job++){
        auto& out=bins[job]; out.clear();
        int j=job%Chunks, size=int(harbor.Faces.size());
        int lo=j*size/Chunks,end=(j+1)*size/Chunks;
        if(job<Chunks) draw(harbor,0,out,lo,end);
        else if(job<2*Chunks) reflectSite(out,lo,end);
        else if(job==2*Chunks) draw(live,size,out,0,int(live.Faces.size()));
        else draw(water,size+int(live.Faces.size()),out,0,int(water.Faces.size()));
    }
    #pragma omp for schedule(dynamic,1)
    for(int row=0;row<Bands;++row){
        int y0=row*Rows, y1=min(y0+Rows,H);
        memset(view+y0*W,0,sizeof(Pixel)*W*(y1-y0));
        memset(veil+y0*W,0,sizeof(Pixel)*W*(y1-y0));
        if(y0<H/2)memset(mirrorView+y0*(W/2),0,sizeof(Pixel)*(W/2)*(min(y1,H/2)-y0));
        for(int i=0;i<2*Chunks+2;i++){
            bool reflected=i>=Chunks && i<2*Chunks;
            int w=reflected?W/2:W;
            Pixel* target=reflected?mirrorView:(i==2*Chunks+1?veil:view);
            for(const auto& a:bins[i].band[row])
                fill(a.a,a.b,a.c,a.id,target,w,reflected?min(y1,H/2):y1,y0);
        }
    }
    #pragma omp for schedule(dynamic,4)
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        double u=(x-W*.5)/F,v=(H*.411-y)/F;
        int i=y*W+x;
        V col=radiance(i,front+rightV*u+up*v)*(1-.128*(u*u+v*v));
        auto byte=[](double c){return (unsigned char)min(255.,max(0.,c));};
        rgb[i*3]=byte(col.X);rgb[i*3+1]=byte(col.Y);rgb[i*3+2]=byte(col.Z);
    }
    }
}
void sendFrame(bool single){
    jpeg_compress_struct c{}; jpeg_error_mgr e{};
    c.err=jpeg_std_error(&e); jpeg_create_compress(&c);
    unsigned char* mem=nullptr; unsigned long size=0;
    jpeg_mem_dest(&c,&mem,&size);
    c.image_width=W;c.image_height=H;c.input_components=3;c.in_color_space=JCS_RGB;
    jpeg_set_defaults(&c);jpeg_set_quality(&c,single?92:82,TRUE);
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
