// Private software viewport for a Linux UE host without a Vulkan device.
#include "FerryMark.h"
// The UE process owns camera collision, character movement and the story.
#include "HarborScene.h"
#include "BasinMesh.h"
#include "Dwelling.h"
#include "BerthMesh.h"
#include "WeavingHall.h"
#include <sstream>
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
double F=W*.5/tan(43*Pi/180.),field=86.,mantle=0.;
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
    return {float(W*.5+F*z*Dot(p,rightV)),float(H*((field==12. || field==60. || field==64. || field==94.)?.5:.411)-F*z*Dot(p,up)),float(z)};
}
#include "FieldKit.h"
void prepare(const Mesh& m){
    for(auto& f:m.Faces){
        V n=Normal(Cross(f.B-f.A,f.C-f.A));
        int t=f.Tone;
        V albedo;
        if(t<SkinCount){
            V v=Colors[t]; albedo=V{sqrt(v.X),sqrt(v.Y),sqrt(v.Z)}*255;
        }else albedo=SaltKit::Dyes[t-SkinCount];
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
SaltBasin::Control basin;
double haul=-1.;
void surveyor(Mesh& m){
    using namespace SaltKit;
    static const Gear kit;
    V origin[SaltKit::JointCount]={Sway(phase,moving)};
    double angle[SaltKit::JointCount]={};
    const double U=haul>=0.?haul:mantle;
    const double lift=Ease(U/.114)*Ease((1.-U)/.14);
    const double load=lift*Ease((U-.40)/.38),study=basin.Finds.Kneel();
    int item=basin.Finds.Active;
    const bool high=item==1 || item==5 || item==6;
    const double lean=load*18.+lift*5.+study*(high?11.:26.);
    angle[0]=-lean*Pi/180.;
    origin[0]=origin[0]+V{-lean*.0149,0,-load*.062-(high?.105:.39)*study};
    const auto pose=ApproachRail(U,54.303-person.X-origin[0].X+1.405*sin(angle[0]),
        person.Z-.937+origin[0].Z+1.405*cos(angle[0])-SaltBasin::Floor+9.235);
    const double grip=haul>=0.?Ease((.487-U)/.135):0.;
    auto rotate=[](V p,double c,double s){
        return V{c*p.X-s*p.Z,p.Y,s*p.X+c*p.Z};
    };
    for(int j=0;j<SaltKit::JointCount;++j){
        if(j){
            int k=Parent[j];
            double swing=Angle(j,phase,moving);
            swing+=lift*(Mantle(j,U)-swing);
            if(haul>=0.)swing=CanalLeg(j,U,swing);
            if(j==3 || j==7)swing+=grip*(pose.Upper+lean-swing);
            if(j==4 || j==8)swing+=grip*(pose.Lower-swing);
            if(j==12 || j==13)swing+=grip*(pose.Wrist-swing);
            if(j==15 || j==16)swing*=1.-grip;
            const double bend=Inspect(j,basin.Finds.Active,basin.Finds.Time);
            angle[j]=angle[k]+(swing+study*(bend-swing))*Pi/180.;
            origin[j]=origin[k]+rotate(Pivot[j]-Pivot[k],cos(angle[k]),sin(angle[k]));
        }
        double c=cos(angle[j]),s=sin(angle[j]);
        auto place=[&](V p){return origin[j]+rotate(p,c,s);};
        for(const auto& f:kit.Pieces[j].Faces)
            m.Faces.push_back({place(f.A),place(f.B),place(f.C),f.Tone,f.Shade});
    }
    transform(m,0,yaw*Pi/180.,person-V{0,0,.937});
}
// The legacy viewport receives the same level and district clock as UE.
// Its lighting is approximate, but V never leaves the player in an empty map.
void cavern(){
    static const SaltBasin::Vault city=[](){
        SaltBasin::Vault v;v.Build();return v;
    }();
    auto add=[](const Mesh& mesh,V delta,double brightness=1.){
        if(brightness<=0.)return;
        for(auto f:mesh.Faces){
            f.A=f.A+delta;f.B=f.B+delta;f.C=f.C+delta;
            f.Shade*=brightness;
            live.Faces.push_back(f);
        }
    };
    add(city.Stone,{});
    add(city.Street,{});
    static const SaltBasin::WeavingHall hall;
    add(hall.Stone,{});add(hall.Textile,{});
    if(basin.Finds.Running){
        add(hall.Transmission,{});
        add(hall.Shuttle,{SaltBasin::WeavingHall::Stroke(basin.Finds.Cycle),0.,0.});
    }
    if(basin.Signal.Glass && basin.Finds.Restored)add(hall.Pennant,{});
    add(city.Entry,{0.,0.,-1.24*Ease((basin.Age-6.9)/1.2)});
    add(city.Door,{0.,0.,3.12*Ease(basin.Gate)});
    add(city.Tide,{0.,0.,6.*basin.Level});
    add(city.Float,{0.,.64*basin.Level,0.});
    add(city.Dial,{},.42);
    static const SaltBasin::Dwelling home;
    add(home.Ruin,{});
    if(!basin.Finds.Found(2))add(home.Wheel,{});
    if(basin.Finds.Clear()<.998)add(home.Crust,{71.9,5.39,SaltBasin::Floor-9.26});
    if(basin.Finds.Reconstruct)add(home.Loom,{});
    static const SaltBasin::Berth dock;
    add(dock.Posts,{});
    const auto& signal=basin.Signal;
    if(signal.Time>.25)add(dock.Wake,{-9.95*(1.-Ease((signal.Time-.25)/4.)),0.,0.});
    if(signal.Glass)add(dock.Trace,{});
    auto roll=[](size_t start,V pivot,double a,double sy,double sz){
        const double c=std::cos(a),s=std::sin(a);
        auto spin=[&](V p){
            p=p-pivot;
            return pivot+V{p.X,c*p.Y*sy+s*p.Z*sz,c*p.Z*sz-s*p.Y*sy};
        };
        for(size_t i=start;i<live.Faces.size();++i){
            auto& f=live.Faces[i];
            f.A=spin(f.A);f.B=spin(f.B);f.C=spin(f.C);
        }
    };
    const auto wheelStart=live.Faces.size();
    add(hall.Drive,{});
    if(basin.Finds.Running)add(hall.Repair,{});
    roll(wheelStart,SaltBasin::WeavingHall::Centre(),SaltBasin::WeavingHall::Turn(basin.Finds.Cycle),1.,1.);
    if(basin.Finds.Running){
        const double beat=SaltBasin::WeavingHall::Beat(basin.Finds.Cycle);
        add(hall.Reed,{0.,-.24*beat,-.09*beat});
    }
    const V cleat{94.,6.51,SaltBasin::Floor-5.12};
    const double wind=Ease((signal.Time-1.1)/3.),drop=5.63-2.31*wind;
    size_t first=live.Faces.size();
    add(dock.Hawser,cleat);
    roll(first,cleat,std::atan2(drop,8.53),std::hypot(8.53,drop)/8.53,1.-.977*wind);
    for(int i=0;i<SaltBasin::Districts;i++){
        first=live.Faces.size();
        add(city.Lamps[i],{},basin.Lights(i));
        if(i==8)roll(first,{103.,0.,SaltBasin::Floor+8.},2.*Pi*Ease((signal.Time-2.25)/7.),1.,1.);
    }
}
void memory(){
    live.Faces.clear(); water.Faces.clear();
    if(!basin.Signal.Glass && !basin.Finds.Running && !basin.Finds.Reconstruct && !(basin.Finds.Active && basin.Finds.Time>.53 && basin.Finds.Time<1.95) && std::hypot(eye.X-person.X,eye.Y-person.Y)>.90)surveyor(live);
    if(basin.Inside){
        tide=glow=0.;
        cavern();
        return;
    }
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
        AnswerMarks(reply,[](double x,double y,double z,double u,double w){
            live.Rod({x,y,z},{x,u,w},.065,.065,Light,8);
        });
        glow=.5+exp(-3*(reply-(reply<ReplyTwo?ReplyOne:ReplyTwo)));
        RegisterAndChart(reply,[](double x,double y,double z,double a,double b,double c,double w){
            live.Rod({x,y,z},{a,b,c},w*.54,w*.54,Light,8);
        });
        if(reply>=FifthOn && reply<Above){
            double t=Ease((reply-LiftAt)/(Above-LiftAt));
            shine=V{101.6,39.98,1.5}*(1.-t)+shine*t;
            glow+=.32*(1.-t);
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
        if(basin.Inside && job<2*Chunks)continue;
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
        if(basin.Signal.Glass && !(basin.Finds.Ninth && field==64.)){
            int dx=std::abs(x-W/2),dy=std::abs(y-H/2);
            if((dx==0 && dy<56) || (dy==0 && dx<56))col={249.,203.,121.};
            const double r=std::hypot(double(dx),double(dy));
            const double a=std::atan2(x-W*.5,H*.5-y);
            const double sweep=a<0?a+2.*Pi:a;
            if(r>190.)col=col*.23;
            if(std::abs(r-186.)<1.4 || (r>177. && r<186. && std::cos(72.*a)>.988))
                col=sweep<=basin.Signal.Fix*2.*Pi?V{52,243,211}:V{230,208,157};
            col=col*(1.-.95*Ease((basin.Signal.End-2.8)/3.4));
        }
        auto byte=[](double c){return (unsigned char)min(255.,max(0.,c));};
        rgb[i*3]=byte(col.X);rgb[i*3+1]=byte(col.Y);rgb[i*3+2]=byte(col.Z);
    }
    }
}
// Compact fixed raster lettering keeps the fallback free of font dependencies.
void lettering(const char* s,int y,int scale,double opacity){
    static const char keys[]="2359HMINBOUD/";
    static const unsigned char rows[][7]={
        {14,17,1,2,4,8,31},{30,1,1,14,1,1,30},{31,16,30,1,1,17,14},{14,17,17,15,1,2,12},
        {17,17,17,31,17,17,17},{17,27,21,21,17,17,17},{31,4,4,4,4,4,31},
        {17,25,25,21,19,19,17},{30,17,17,30,17,17,30},{14,17,17,17,17,17,14},
        {17,17,17,17,17,17,14},{30,17,17,17,17,17,30},{1,1,2,4,8,16,16}
    };
    int x=(W-int(std::strlen(s))*6*scale+scale)/2;
    for(;*s;++s,x+=6*scale){
        const char* at=std::strchr(keys,*s);
        if(!at)continue;
        for(int j=0;j<7*scale;j++)for(int i=0;i<5*scale;i++){
            if(!(rows[at-keys][j/scale]&(16>>(i/scale))))continue;
            auto* p=rgb+3*((y+j)*W+x+i);
            for(int k=0;k<3;k++)p[k]=static_cast<unsigned char>(p[k]*(1.-opacity)+opacity*(k==0?186:232));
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
        std::istringstream input(line);
        double unused;
        if(!(input>>eye.X>>eye.Y>>eye.Z>>angle>>elev>>person.X>>person.Y>>person.Z
             >>yaw>>phase>>moving>>journey>>reply))return 2;
        for(int i=13;i<19;i++) input>>unused;
        if(!(input>>field>>unused>>unused>>unused>>unused>>mantle)){
            field=86.;mantle=0.;
        }
        basin=SaltBasin::Control{};
        input>>unused>>unused>>basin.Inside>>basin.Level>>basin.Age;
        for(int i=30;i<36;i++) input>>unused;
        input>>basin.Gate;
        haul=-1.;input>>haul;
        for(int i=38;i<41;i++) input>>unused;
        auto& signal=basin.Signal;
        input>>signal.Time>>signal.Glass>>signal.Fix>>signal.End;
        F=W*.5/tan(field*Pi/360.);
        input>>basin.Finds.Notes>>basin.Finds.Active>>basin.Finds.Time>>basin.Finds.Reconstruct;
        for(int i=49;i<54;i++)input>>unused;
        auto& dig=basin.Finds;
        input>>dig.Mill>>dig.Restored>>dig.Running>>dig.Woven>>dig.Matched>>dig.Cycle;
        int retry=0;
        input>>retry>>dig.Ninth;
        signal.End=dig.Epilogue(signal.End);
        render(angle,elev);
        if(signal.End>4.5){
            const double fade=Ease((signal.End-4.5)/1.6);
            lettering("INBOUND",H/2-45,2,fade);
            lettering("23 H  59 MIN",H/2,4,fade);
        }
        sendFrame(argc>1);
    }
}
