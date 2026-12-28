// Use the actual FK leg driver to measure the left ankle, not the foot IK goal.
#include "FieldKit.h"
#include <cstdio>
#include <cmath>
#include <algorithm>
using namespace SaltKit;
static V Ankle(double U){
    const double Lift=SaltHarbor::Ease(U/.114)*SaltHarbor::Ease((1.-U)/.14);
    const double Load=Lift*SaltHarbor::Ease((U-.40)/.38), Lean=18.*Load+5.*Lift;
    const double X=53.47+.50*SaltHarbor::Ease(U/.27)+1.63*SaltHarbor::Ease((U-.65)/.35);
    const double Z=-10.92+.948+1.66*SaltHarbor::Ease((U-.16)/.49)+.08*std::sin(U*Pi);
    const StepOver Plant(U,X-54.45,Z+9.26,Lean,Load,1.15);
    auto Driver=[&](int I){
        double Rest=Angle(I,0.,0.);
        return Plant.Leg(I,CanalLeg(I,U,Rest+Lift*(Mantle(I,U)-Rest))+(I==1?VaultLean(U):0.));
    };
    const double A=(Driver(1)-Plant.Pitch)*Pi/180.,B=A+Driver(2)*Pi/180.;
    return {Plant.HipX+.4*std::sin(A)+.381*std::sin(B),-.103,
            Plant.HipZ-.4*std::cos(A)-.381*std::cos(B)};
}
int main()
{
    V D=Ankle(.531)-Ankle(.482);
    double Peak=0.;int At=0;
    for(int j=246;j<560;j++){
        V Delta=Ankle(.001*(j+1))-Ankle(.001*j);
        double Speed=std::hypot(Delta.X,Delta.Z)/.0017;
        if(Speed>Peak){Peak=Speed;At=j;}
    }
    std::printf("Canal ankle 48.2 to 53.1%%: %.2f cm forward %.2f cm up, peak %.2f m/s at %.1f%%\n",100*D.X,100*D.Z,Peak,At*.1);
    return std::abs(D.X)>.33 || std::abs(D.Z)>.17 || Peak>5.0;
}
