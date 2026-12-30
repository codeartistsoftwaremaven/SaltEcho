// Adapted from the Salt Echo 9e0567b review. Offline camera clearance check, metres, both triangle sides.
// Uses the generated site triangles and AABBs. Not an Unreal or Chaos trace.
#include "HarborScene.h"
#include <algorithm>
#include <cstdio>
#include <vector>
#include <cmath>
using namespace SaltScene;
double norm(V p){return std::sqrt(Dot(p,p));}
double edge(V p,V a,V b){
    V q=p-a, d=b-a;
    double t=std::max(0.,std::min(1.,Dot(q,d)/std::max(1e-20,Dot(d,d))));
    return norm(q-d*t);
}
double distanceTo(V p, const Face& f){
    V a=f.A,b=f.B,c=f.C;
    V n=Normal(Cross(b-a,c-a));
    if(Dot(n,Cross(b-a,p-a))>=0 && Dot(n,Cross(c-b,p-b))>=0 && Dot(n,Cross(a-c,p-c))>=0)
        return std::abs(Dot(n,p-a));
    return std::min({edge(p,a,b),edge(p,b,c),edge(p,c,a)});
}
double distanceTo(V p, const Solid& b){
    V q=p-b.Center,h=b.Size*.5;
    return norm({std::max(0.,std::abs(q.X)-h.X),std::max(0.,std::abs(q.Y)-h.Y),std::max(0.,std::abs(q.Z)-h.Z)});
}
int main(){
    Mesh site,port;
    site.BuildHarbor(&port,false);
    const V eye{63.5,-28.6,.948+.70};
    std::vector<Face> guard;
    for(auto batch:{&site.Faces,&site.RetiredCamera})
        for(auto& f:*batch)if(CameraFace(f))guard.push_back(f);
    std::printf("Full Site %zu, PortKit %zu, guard %zu, boxes %zu\n",site.Faces.size(),port.Faces.size(),guard.size(),site.Blocks.size());
    // Includes the new ridge skirt and the upper lip of perimeter slabs.
    // Keep the actual clearance trace below independent of face count.
    if(guard.size()!=64536 || site.Blocks.size()!=426)return 1;
    for(int yaw=-10;yaw<=10;++yaw){
    const double a=yaw*Pi/180.;
    const V arm{4.*std::cos(a)+.76*std::sin(a),4.*std::sin(a)-.76*std::cos(a),.23};
    // Advance by the distance available to the closest surface.
    auto trace=[&](bool usePort,double radius){
        double t=0;
        for(int i=0;i<250 && t<=1;++i){
            V p=eye+arm*t;
            double d=100;
            for(auto& f:guard)d=std::min(d,distanceTo(p,f));
            for(auto& b:site.Blocks)d=std::min(d,distanceTo(p,b));
            if(usePort)for(auto& f:port.Faces)d=std::min(d,distanceTo(p,f));
            if(d<=radius+1e-8)return t;
            t+=(d-radius)/norm(arm);
        }
        return 1.;
    };
    const double bare=trace(false,0.),front=trace(true,0.);
    const double limit=std::max(0.,trace(false,.15)-.008);
    const double visible=std::max(0.,trace(true,.15)-.008);
    const V camera=eye+arm*limit;
    if(limit>visible+.0001 || camera.X>65.18 || limit>=front || bare<.32)return 2;
    if(!yaw)std::printf("Full camera %.5f m, exposed face %.5f m\n",camera.X,(eye+arm*front).X);
    }
    std::puts("PASS: wall sweep, 21 bearings");
}
