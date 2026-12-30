// Walk the stair and both counting rooms with Lin's 38 cm capsule.
// Discrete floor selection alone cannot detect props that block the shoulders.
#include "HarborScene.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
using namespace SaltScene;
static void Check(bool ok,const char* why,V p){
    if(!ok){
        std::fprintf(stderr,"%s at %.3f %.3f %.3f\n",why,p.X,p.Y,p.Z);
        std::exit(1);
    }
}
int main(){
    Mesh site,port;
    site.BuildHarbor(&port,false);
    // Count the exposed horizontal board surfaces at the four repairs.
    int boards=0;
    for(const auto& f:port.Faces){
        if(f.Tone!=Timber || f.A.X< -7.2 || f.A.X>14. || std::abs(f.A.Y+28.97)>1.65)continue;
        if(std::abs(f.A.Z-f.B.Z)+std::abs(f.B.Z-f.C.Z)>1.e-6)continue;
        for(int i:{17,18,32,33})if(std::abs(f.A.Z-i*9.55/40.)<.001){
            ++boards;
            Check(RepairPlank(f),"repair UV missing",f.A);
            auto lo=PlankUV(f,f.A,true),hi=lo;
            for(auto v:{f.B,f.C}){
                auto uv=PlankUV(f,v,true);
                lo.X=std::min(lo.X,uv.X);lo.Y=std::min(lo.Y,uv.Y);
                hi.X=std::max(hi.X,uv.X);hi.Y=std::max(hi.Y,uv.Y);
            }
            Check((hi.X-lo.X)*.56>.94 && (hi.X-lo.X)*.56<1. && (hi.Y-lo.Y)*.56<.04,"cross-grain seam",f.A);
        }
    }
    Check(boards==24,"four repairs need twelve timber boards",{});
    auto boxes=site.Blocks;
    boxes.insert(boxes.end(),port.Blocks.begin(),port.Blocks.end());
    // Ray from the head to the old camera position when looking out at
    // yaw 98, pitch -13. The shutter at y=-32.86 must be behind a blocker.
    bool Screen=false;
    for(auto b:port.Blocks){
        const V c=b.Center,h=b.Size*.5;
        if(std::abs(c.X-31.29)<h.X && std::abs(c.Z-11.83)<h.Z &&
           c.Y+h.Y>-32.5 && c.Y+h.Y< -31.49)Screen=true;
    }
    Check(Screen,"scale house camera guard",{31.29,-33.0064,12.32});
    unsigned samples=0;
    for(double lane:{-.62,0.,.62}){
        V p{-10.,-28.97+lane,0.};
        auto walk=[&](double x,double y,double expect){
            V a=p;
            const int steps=int(std::ceil(std::hypot(x-a.X,y-a.Y)/.04));
            for(int i=1;i<=steps;i++){
                p.X=a.X+(x-a.X)*i/steps;p.Y=a.Y+(y-a.Y)*i/steps;
                double floor=-100.;
                for(auto b:boxes){
                    V h=b.Size*.5,d=p-b.Center;
                    if(std::abs(d.X)<=h.X && std::abs(d.Y)<=h.Y && b.Center.Z+h.Z<=p.Z+.32)
                        floor=std::max(floor,b.Center.Z+h.Z);
                }
                Check(std::abs(floor-p.Z)<=.32,"missing tread",p);
                p.Z=floor;
                for(auto b:boxes){
                    V h=b.Size*.5,d=p-b.Center;
                    if(b.Center.Z+h.Z<=floor+.32 || b.Center.Z-h.Z>=floor+1.84)continue;
                    double dx=std::max(0.,std::abs(d.X)-h.X),dy=std::max(0.,std::abs(d.Y)-h.Y);
                    const double dz=std::max({0.,floor+.38-b.Center.Z-h.Z,b.Center.Z-h.Z-floor-1.46});
                    Check(dx*dx+dy*dy+dz*dz>=.38*.38,"capsule collision",p);
                }
                ++samples;
            }
            Check(std::abs(p.Z-expect)<.025,"wrong deck",p);
        };
        walk(14.8,p.Y,9.55);
        for(double room:{18.75,24.25}){
            walk(room,-29.75,9.55);walk(room,-32.94,9.55);walk(room,-29.75,9.55);
        }
        walk(31.35,-29.55,9.55);walk(15.5,-28.97+lane,9.55);walk(-10.,p.Y,0.);
    }
    std::printf("PASS: public stair, two counting rooms and return, %u capsule samples\n",samples);
}
