#include "HarborRegions.h"
#include "PortKit.h"
#include "../Tools/Sightline.h"
#include <fstream>
#include <cassert>
#include <string>
using namespace SaltScene;
using namespace SaltHarbor;

int main(int argc,char** argv){
    assert(argc==2);
    int caps=0;
    for(int i=1;i<=120;i++){
        Mesh flat;
        const V S{.168+i*.005,.22+i*.017,.14+i*.0005};
        SaltMasonry::WornBlock(flat,{i*.68,-32.,.917*i},S);
        for(auto f:flat.Faces){
            if(f.A.Z==f.B.Z && f.B.Z==f.C.Z){
                double n=Cross(f.B-f.A,f.C-f.A).Z;
                assert(f.A.Z>i*.917?n>0:n<0);
                caps++;
            }
        }
    }
    assert(caps==2880);
    Mesh site,port,ship,actual;
    site.BuildHarbor(&port,false,true);
    SaltScene::AddMooring017(site);
    ship.BuildFerry();
    double radius=0,gap=99,surface=99;
    for(auto f:ship.Faces)for(auto p:{f.A,f.B,f.C})radius=std::max(radius,std::hypot(p.X,p.Y));
    for(int i=0;i<=4000;i++){
        Point p=Sample(i/4000.);
        for(auto b:site.Blocks){
            V d=b.Size*.5,c=b.Center;
            if(c.Z-d.Z>12 || c.Z+d.Z<7)continue;
            gap=std::min(gap,std::hypot(std::max(0.,std::abs(p.X-c.X)-d.X),std::max(0.,std::abs(p.Y-c.Y)-d.Y))-radius);
        }
    }
    assert(gap>.03);
    size_t tiny=0;
    for(auto key:{"Strand","Landing","Lock","Berths","Coast","Kunlun","Brine"}){
        std::ifstream f(std::string(argv[1])+"/"+key+".sem",std::ios::binary);
        std::vector<unsigned char> raw((std::istreambuf_iterator<char>(f)),std::istreambuf_iterator<char>());
        assert(raw.size()>45);
        assert(!ReadRegion(raw.data(),raw.size()-1,actual));
        assert(ReadRegion(raw.data(),raw.size(),actual));
    }
    // Approach the actual front face at torso height. A 38 cm capsule
    // must meet the stone at the surface, without a new invisible barrier.
    auto blocked=[&](double x,double y){
        for(auto layer:{&site,&port})for(auto b:layer->Blocks){
            const V h=b.Size*.5,c=b.Center;
            if(c.Z+h.Z<=.32 || c.Z-h.Z>=1.84)continue;
            const double dx=std::max(0.,std::abs(x-c.X)-h.X);
            const double dy=std::max(0.,std::abs(y-c.Y)-h.Y);
            const double dz=std::max({0.,.38-c.Z-h.Z,c.Z-h.Z-1.46});
            if(dx*dx+dy*dy+dz*dz<.38*.38)return true;
        }
        return false;
    };
    for(double y:{-36.,-34.6,-33.}){
        double reach=6.;
        const Proof::Ray ray({-13.,y,1.12},{1.,0.,0.});
        for(const auto& f:actual.Faces){
            if(f.A.X>0. || f.A.Y> -28.)continue;
            const V u=f.B-f.A,v=f.C-f.A,t=ray.A-f.A;
            const V p=Cross(ray.D,v),q=Cross(t,u);
            const double det=Dot(u,p);
            if(std::abs(det)<1.e-12)continue;
            const double a=Dot(t,p)/det,b=Dot(ray.D,q)/det,d=Dot(v,q)/det;
            if(a>=0 && b>=0 && a+b<=1 && d>0 && d<reach)reach=d;
        }
        assert(std::abs(reach-4.52)<.015);
        const double contact=ray.A.X+reach-.38;
        assert(!blocked(contact-.02,y) && blocked(contact+.02,y));
    }
    V worst{};
    for(const auto& f:actual.Faces){
        const V normal=Cross(f.B-f.A,f.C-f.A);
        if(Dot(normal,normal)<1e-20)++tiny;
        V lo=Proof::Min(f.A,Proof::Min(f.B,f.C)),hi=Proof::Max(f.A,Proof::Max(f.B,f.C));
        if(lo.Z>12 || hi.Z<7 || lo.X>92 || hi.X<14 || lo.Y>42 || hi.Y< -4)continue;
        for(int j=1;j<Count;j++){
            V a{Route[j-1].X,Route[j-1].Y,8},b{Route[j].X,Route[j].Y,8};
            auto dist=[&](double u){
                V p=a+(b-a)*u;
                return std::hypot(std::max({0.,lo.X-p.X,p.X-hi.X}),std::max({0.,lo.Y-p.Y,p.Y-hi.Y}));
            };
            double l=0,h=1;
            for(int k=0;k<28;++k){
                double step=(h-l)/3;
                if(dist(l+step)<dist(h-step)) h-=step;
                else l+=step;
            }
            double d=dist((h+l)*.5)-radius;
            if(d<=.03 && d<surface)printf("danger %zu %.3f %.2f %.2f %.2f %.2f %.2f %.2f\n",size_t(&f-actual.Faces.data()),d,lo.X,lo.Y,lo.Z,hi.X,hi.Y,hi.Z);
            if(d<surface){surface=d;worst=lo;}
        }
    }
    printf("WornBlock caps %d. 4001 route samples, %zu solids, %.3f m clearance. %zu faces, %zu nearly zero. Continuous route vs triangle bounds %.3f m at %.2f %.2f %.2f\n",
        caps,site.Blocks.size(),gap,actual.Faces.size(),tiny,surface,worst.X,worst.Y,worst.Z);
    return surface<=.03;
}
