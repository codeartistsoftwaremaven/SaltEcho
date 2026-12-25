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
    bool Inside=false,Preview=false,Inscribed=false,Unsealed=false;
    int Page=0;
    double Gate=0.,Study=0.,HoldNote=0.;
    bool StairOpen() const {return Age>=8.1;}
    bool AtDesk(double X,double Y) const {return X>=78. && X<83.7 && Y<4.6;}
    bool AtSeal(double X,double Y) const {return X>=82.2 && X<86. && Y>3.2;}
    void Observe(bool Lit,double Dt) {
        if(!Inside || Dt<=0.)return;
        Study=Lit?Study+std::fmin(.10,Dt):0.;
        if(Study>=.65)Inscribed=true;
    }
    double Level=0.,Held=0.,Age=-1.,Reveal=0.,Feedback=0.;
    int Detent=0;
    bool Online() const {return Age>=0.;}
    bool Ready() const {return Detent==Target && std::abs(Level-Target)<.015;}
    double WaterZ() const {return Floor-22.+Level*6.;}
    double Lights(int I) const {return SaltHarbor::Ease((Age-I*.78)/1.85);}
    void Step(double Dt,double X,double Y,bool Press,bool Confirm){
        if(!Inside || Dt<=0.)return;
        const double Vista=SaltHarbor::Ease((X-18.)/9.)*SaltHarbor::Ease((40.-X)/7.);
        Reveal+= (Vista-Reveal)*(1.-std::exp(-1.12*Dt));
        const bool Close=X>29. && std::abs(Y)<4.2;
        if(Online()){
            Age+=Dt;
            HoldNote=std::fmax(0.,HoldNote-Dt);
            if(Press && StairOpen()){
                if(AtSeal(X,Y)){
                    if(Page==2)Unsealed=true;
                    HoldNote=4.;
                }else if(AtDesk(X,Y)){
                    Page=Page?2:1;
                    HoldNote=7.;
                }
            }
            if(Unsealed)Gate=std::fmin(1.,Gate+Dt/2.6);
            return;
        }
        Feedback=std::fmax(0.,Feedback-Dt);
        if(Press && Close){
            Detent=(Detent+1)%4;
            Held=Feedback=0.;
        }
        Level+=(Detent-Level)*(1.-std::exp(-4.8*Dt));
        if(Confirm && Close && !Press){
            if(!Ready()){Feedback=Detent==Target?0.:1.;Held=0.;}
            else if((Held+=std::fmin(Dt,.12))>=1.2){
                Level=Target;Age=0.;Feedback=0.;
            }
        }else Held=0.;
    }
};
inline void Transfer(Control& Active,Control& Saved,bool Enter,bool Trial){
    if(!Enter && !Active.Preview)Saved=Active;
    Active=Enter && !Trial?Saved:Control{};
    Active.Inside=Enter;
    Active.Preview=Enter && Trial;
    Active.Held=Active.Feedback=Active.Reveal=Active.Study=Active.HoldNote=0.;
}
}
