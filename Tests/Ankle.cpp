// Use the actual FK leg driver to measure the left ankle, not the foot IK goal.
#include "FieldKit.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <algorithm>
using namespace SaltKit;
static V Ankle(double U, bool Report=false){
    const double Lift=SaltHarbor::Ease(U/.114)*SaltHarbor::Ease((1.-U)/.14);
    const double Load=Lift*SaltHarbor::Ease((U-.40)/.38), Lean=18.*Load+5.*Lift;
    const double X=53.47+.50*SaltHarbor::Ease(U/.27)+1.63*SaltHarbor::Ease((U-.65)/.35);
    const double Z=-10.92+.948+1.66*SaltHarbor::Ease((U-.16)/.49)+.08*std::sin(U*Pi);
    const StepOver Plant(U,X-54.45,Z+9.26,Lean,Load,1.15);
    auto Driver=[&](int I){
        double Rest=Angle(I,0.,0.);
        return Plant.Leg(I,CanalLeg(I,U,Rest+Lift*(Mantle(I,U)-Rest))+((I==1 || I==5)?VaultLean(U):0.));
    };
    const double A=(Driver(1)-Plant.Pitch)*Pi/180.,B=A+Driver(2)*Pi/180.;
    if(Report){
        const double t=Driver(1), k=Driver(2);
        const double rear=Driver(5);
        const CanalTurn Trail(U,true);
        const CanalTurn Turn(U);
        const V h{0,-.103,.906},knee=h+V{.4*std::sin(A),0.,-.4*std::cos(A)};
        const V foot=knee+V{.381*std::sin(B),0.,-.381*std::cos(B)},axis=Normal(foot-h);
        const V d=Turn.Apply(knee,h,axis,1)-Turn.Apply(h,h,axis,1);
        const double r=Plant.Pitch*Pi/180.;
        const double fold=PanelLift(std::atan2(
            d.X*std::cos(r)-d.Z*std::sin(r),-d.X*std::sin(r)-d.Z*std::cos(r))*180./Pi);
        const V tuck=FrontTuck(U);
        std::printf("%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f\n",
            U,t,k,Plant.Pitch,Turn.Pole,Turn.Yaw,Turn.Sway*100.,fold,tuck.Y*100.,tuck.Z*100.,PanelLift(rear),
            rear,Driver(6),Trail.Pole,Trail.Yaw,Trail.Sway*100.,100.*RearGather(U));
    }
    const V Hip{Plant.HipX,-.103,Plant.HipZ};
    const V Span{.4*std::sin(A)+.381*std::sin(B),0.,-.4*std::cos(A)-.381*std::cos(B)};
    return CanalTurn(U).Apply(Hip+Span,Hip,Normal(Span),3);
}
int main(int argc, char** argv)
{
    if(argc==2 && !std::strcmp(argv[1],"--cloth")){
        for(int i=0;i<=1000;i++)Ankle(i*.001,true);
        return 0;
    }
    for(int i=-2200;i<=2200;i++){
        auto Fold=[](double A){return PanelLift(std::atan2(std::sin(A),std::cos(A))*180./Pi);};
        if(std::abs(Fold(.002*i)-Fold(.002*(i+1)))>.0033)return 2;
    }
    V D=Ankle(.531)-Ankle(.482);
    double Peak=0.;int At=0;
    for(int j=246;j<560;j++){
        V Delta=Ankle(.001*(j+1))-Ankle(.001*j);
        double Speed=std::sqrt(Dot(Delta,Delta))/.0017;
        if(Speed>Peak){Peak=Speed;At=j;}
    }
    std::printf("Canal ankle 48.2 to 53.1%%: %.2f cm forward %.2f cm up, peak %.2f m/s at %.1f%%\n",100*D.X,100*D.Z,Peak,At*.1);
    return std::abs(D.X)>.33 || std::abs(D.Z)>.17 || Peak>5.0;
}
