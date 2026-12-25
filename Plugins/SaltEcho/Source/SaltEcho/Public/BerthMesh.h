#pragma once
#include "HarborScene.h"
#include "LostBasin.h"

namespace SaltBasin
{
// The hull has no solid counterpart. Its waterline, mooring and the
// instrument trace agree in world space, including when viewed from shore.
struct Berth
{
    SaltScene::Mesh Trace,Wake,Hawser,Posts;
    Berth(){
        using namespace SaltScene;
        const V Keel{91.5,15.90,Floor-9.92};
        auto Wire=[&](V A,V B,double R=.013,int SkinId=Light){
            Trace.Rod(Keel+A,Keel+B,R,R,SkinId,5);
        };
        auto Rib=[](double T,double S,double H){
            return V{T*(3.44+.43*H),S*(.12+.92*(1.-T*T))*(.51+.49*H),.04+H*(.74+.75*std::pow(T,4))};
        };
        for(int S:{-1,1}){
            for(int I=-16;I<16;I++){
                double T=I/16.,N=T+.0625;
                for(double H:{.02,.73,1.})Wire(Rib(T,S,H),Rib(N,S,H),H==1.?.018:.009);
                if(I%2==0)Wire(Rib(T,S,0.),Rib(T,S,1.),.007);
            }
            for(int Side:{-1,1}){
                Wire(Rib(S,Side,1.),{4.*S,0,1.84},.029);
                Wire({3.65*S,0.,1.59},{.0,0.,4.39},.007);
            }
            // A feathered V travels under the cable, without a visible boat.
            for(int J=0;J<13;++J){
                auto Point=[&](double T){
                    return Keel+V{4.1-12.*T-J*.23,S*(.1+T*(2.6+J*.17)+.085*std::sin(17.*T+J)),.03+.009*std::cos(J+16.*T)};
                };
                for(int I=0;I<53;I++){
                    if((J>1 && Wake.Random()<.37) || I>52-J*2)continue;
                    double R=.004+(.045-J*.0025)*(1.-I/54.)*Wake.Random();
                    Wake.Rod(Point(I/53.),Point((I+1)/53.),R,R*.63,J%3?Silk:Light,4);
                }
            }
        }
        Wire({0.,0.,.4},{0.,0.,4.74},.023);
        Wire({-2.12,0.,3.81},{1.63,0.,4.31},.019);
        for(int I=0;I<=12;I++){
            double T=I/12.,X=-2.12+3.75*T;
            Wire({X,0.,3.81+.5*T},{X*.87,.21*std::sin(T*Pi),2.93+.43*T},.007);
        }
        Wire({-1.84,0.,2.93},{1.42,0.,3.36},.016);
        for(int S:{-1,1})for(int D:{-1,1})
            Wire({0.,-.04,2.18+S*.37},{D*.37,-.04,2.18},.034,Silk);
        // Local +Y is the chord. Pitch and length set the free end, while
        // a separate normal displacement controls the remaining slack.
        for(double X:{92.98,95.18}){
            V Foot{X,6.51,Floor-5.42};
            Posts.Rod(Foot,Foot+V{0,0,.56},.163,.11,Patina,12);
            for(double H:{.04,.48})Posts.Rod(Foot+V{0,0,H},Foot+V{0,0,H+.07},.21,.185,Bronze,14);
            for(int I=0;I<4;I++)Posts.Rod(Foot+V{0,0,.12+.06*I},Foot+V{0,0,.18+.06*I},.18,.178,Rope,12);
            auto End=[&](double T){
                return V{X-94.-T*1.32,8.53*T,-2.15*std::sin(T*Pi)};
            };
            for(int I=0;I<64;++I)
                Hawser.Rod(End(I/64.),End((I+1)/64.),.043,.043,I%9?Rope:Bronze,8);
        }
    }
};
}
