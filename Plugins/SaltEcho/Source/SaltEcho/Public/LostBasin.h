#pragma once
#include "HarborLogic.h"

namespace SaltBasin
{
constexpr double Floor=-145.;
constexpr double Pier=33.2;
constexpr int Districts=9;
constexpr int Target=2; // the third of four heights carries the salt scar
enum class Focus {None,Desk,Seal};
struct Arrival
{
    static constexpr double HornTime=3.25;
    double Time=-1.,Bore=94.,Tilt=-11.,Fix=0.,End=-1.;
    bool Glass=false;
    // The survey stand on the south parapet looks at the seal on the mast.
    double Horizontal() const {return 103.82-Bore;}
    double Vertical() const {return -16.36-Tilt;}
    bool Aligned() const {return std::hypot(Horizontal(),Vertical())<=2.1;}
    void Step(double Dt,bool OnPier,bool Aim,double DX,double DY){
        if(Dt<=0.)return;
        if(End>=0.){End=std::fmin(12.,End+Dt);Time+=Dt;return;}
        // Leaving an unfinished survey resets both the show and the horn.
        if(!OnPier){*this=Arrival{};return;}
        Time=Time<0.?0.:Time+Dt;
        Glass=Aim && Time>=HornTime;
        if(!Glass){Fix=0.;return;}
        Bore=std::fmax(68.,std::fmin(140.,Bore+DX*.065));
        Tilt=std::fmax(-40.,std::fmin(10.,Tilt+DY*.065));
        Fix=Aligned()?std::fmin(1.,Fix+std::fmin(.1,Dt)/1.15):0.;
        if(Fix>=1.)End=0.;
    }
};
constexpr double CanalCenter=3.65;
constexpr double TraverseLimit=1.74-.29*.5-.38-.055;
inline double AlongLip(double Y,double Side,double Dt){
    const double Next=Y+Side*.92*Dt;
    return std::fmax(CanalCenter-TraverseLimit,std::fmin(CanalCenter+TraverseLimit,Next));
}
struct Research
{
    // Jamb, ceramic spindle whorl and salt-covered dedication.
    int Notes=0,Active=0,Last=0;
    double Time=0.,Message=0.;
    bool Reconstruct=false;
    static int Nearby(double X,double Y){
        if(X>=61. && X<65. && Y<4.8)return 1;
        if(X>=67. && X<=70.8 && Y<4.55)return 2;
        if(X>=71. && X<=73.9 && Y>2.7)return 3;
        return 0;
    }
    bool Found(int Id) const {return Id>0 && Id<=3 && (Notes&(1<<(Id-1)))!=0;}
    double Kneel() const {return Active?SaltHarbor::Ease(Time/.55)*SaltHarbor::Ease((2.05-Time)/.55):0.;}
    double Clear() const {return Found(3)?1.:(Active==3?SaltHarbor::Ease((Time-.54)/.94):0.);}
    void Cancel(){Active=0;Time=Message=0.;Reconstruct=false;}
    void Step(double Dt,double X,double Y,bool Use,bool Walk,bool Glass){
        if(Dt<=0.)return;
        const int Id=Nearby(X,Y);
        Message=std::fmax(0.,Message-Dt);
        Reconstruct=Notes==7 && X>=65. && X<=74.9 && Glass && !Active;
        if(Use && Id && !Active && !Reconstruct && !Walk){Active=Id;Time=Message=0.;}
        if(!Active)return;
        if(Active!=Id || Walk){Cancel();return;}
        Time+=Dt;
        if(Time>=2.05){
            Notes|=1<<(Active-1);
            Last=Active;Active=0;Time=0.;Message=4.5;
        }
    }
};
struct Control
{
    bool Inside=false,Preview=false,Inscribed=false,Unsealed=false;
    bool Replay=false;
    Arrival Signal;
    Research Finds;
    int Page=0;
    double Gate=0.,Study=0.,HoldNote=0.;
    bool StairOpen() const {return Age>=8.1;}
    bool AtDesk(double X,double Y) const {return X>=78. && X<83.7 && Y<4.6;}
    bool AtSeal(double X,double Y) const {return X>=82.2 && X<86. && Y>3.2;}
    Focus Interaction(double X,double Y) const {
        if(!Inside || !StairOpen() || Unsealed)return Focus::None;
        if(AtDesk(X,Y) && (Page<2 || !AtSeal(X,Y)))return Focus::Desk;
        return AtSeal(X,Y)?Focus::Seal:Focus::None;
    }
    bool OnPier(double X) const {return Gate>=1. && X>=92.85;}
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
            if(Replay && X<25.)return;
            Replay=false;
            Age+=Dt;
            HoldNote=std::fmax(0.,HoldNote-Dt);
            if(Press && StairOpen()){
                if(Interaction(X,Y)==Focus::Seal){
                    if(Page==2)Unsealed=true;
                    HoldNote=4.;
                }else if(Interaction(X,Y)==Focus::Desk){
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
    if(!Enter && !Active.Preview){
        Saved=Active;
        if(Saved.Online() && !Saved.StairOpen()){
            Saved.Age=0.;
            Saved.Replay=true;
        }
        Saved.Signal=Arrival{};
        Saved.Finds.Cancel();
    }
    Active=Enter && !Trial?Saved:Control{};
    Active.Inside=Enter;
    Active.Preview=Enter && Trial;
    Active.Held=Active.Feedback=Active.Reveal=Active.Study=Active.HoldNote=0.;
}
}
