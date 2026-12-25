#pragma once
#include "HarborLogic.h"

namespace SaltBasin
{
constexpr double Floor=-145.;
constexpr double Pier=33.2;
constexpr int Districts=9;
constexpr int Target=2; // the third of four heights carries the salt scar
struct Control
{
    bool Inside=false;
    double Level=0.,Held=0.,Age=-1.,Reveal=0.,Feedback=0.;
    int Detent=0;
    bool Online() const {return Age>=0.;}
    bool Ready() const {return Detent==Target && std::abs(Level-Target)<.015;}
    double WaterZ() const {return Floor-22.+Level*6.;}
    double Lights(int I) const {return SaltHarbor::Ease((Age-I*.78)/1.85);}
    void Step(double Dt,double X,double Y,bool Press,bool Confirm){
        if(!Inside || Dt<=0.)return;
        const double Vista=SaltHarbor::Ease((X-18.)/9.);
        Reveal+= (Vista-Reveal)*(1.-std::exp(-1.12*Dt));
        const bool Close=X>29. && std::abs(Y)<4.2;
        if(Online()){Age+=Dt;return;}
        Feedback=std::fmax(0.,Feedback-Dt);
        if(Press && Close){
            Detent=(Detent+1)%4;
            Held=Feedback=0.;
        }
        Level+=(Detent-Level)*(1.-std::exp(-4.8*Dt));
        if(Confirm && Close && !Press){
            if(!Ready()){Feedback=1.;Held=0.;}
            else if((Held+=std::fmin(Dt,.12))>=1.2){
                Level=Target;Age=0.;Feedback=0.;
            }
        }else Held=0.;
    }
};
}
