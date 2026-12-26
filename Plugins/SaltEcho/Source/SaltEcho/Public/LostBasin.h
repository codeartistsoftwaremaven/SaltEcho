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
        if(End>=0.){End=std::fmin(18.,End+Dt);Time+=Dt;return;}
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
    // Two separate sets of three bits. Merely collecting evidence does not
    // establish the provenance of the cloth. The player has to use the lens.
    int Notes=0,Mill=0,Active=0,Last=0;
    double Time=0.,Message=0.,Cycle=0.;
    bool Reconstruct=false,Running=false,Restored=false,Woven=false,Matched=false,Ninth=false;
    static bool House(double X,double Y){return X>=61. && X<=74.95 && Y<7.55;}
    static bool Workshop(double X,double Y){return X>62.6 && X<75. && Y>=7.55 && Y<19.;}
    static int Nearby(double X,double Y){
        if(Workshop(X,Y)){
            if(Y>=13.65 && X>66.2 && X<71.4)return 6;
            if(Y>9.45 && Y<13.65 && X>70.25)return 4;
            if(Y>9.45 && Y<13.65 && X<67.14)return 5;
        }
        if(!House(X,Y))return 0;
        if(X<65. && Y<4.8)return 1;
        if(X>=67. && X<=70.8 && Y<4.55)return 2;
        if(X>=71. && X<=73.9 && Y>2.7 && Y<5.7)return 3;
        return 0;
    }
    bool Found(int Id) const {
        return Id>0 && Id<=6 && ((Id<=3?Notes:Mill)&(1<<((Id-1)%3)))!=0;
    }
    int Pending(double X,double Y) const {
        const int Id=Nearby(X,Y);
        return Found(Id)?0:Id;
    }
    bool ToRegistry(double X,double Y) const {
        return Restored && Woven && (House(X,Y) || Workshop(X,Y));
    }
    bool CanRestore(double X,double Y) const {return House(X,Y) && Notes==7;}
    bool CanRun(double X,double Y) const {return Workshop(X,Y) && Mill==7;}
    double Kneel() const {return Active?SaltHarbor::Ease(Time/.55)*SaltHarbor::Ease((2.05-Time)/.55):0.;}
    double Clear() const {return Found(3)?1.:(Active==3?SaltHarbor::Ease((Time-.54)/.94):0.);}
    void Cancel(){Active=0;Time=Message=Cycle=0.;Reconstruct=Running=false;}
    void Step(double Dt,double X,double Y,bool Use,bool Walk,bool Glass){
        if(Dt<=0.)return;
        const int Id=Pending(X,Y);
        Message=std::fmax(0.,Message-Dt);
        Reconstruct=CanRestore(X,Y) && Glass && !Active;
        Running=CanRun(X,Y) && Glass && !Active;
        Cycle=Running?std::fmod(Cycle+Dt,12.):0.;
        Restored|=Reconstruct;
        Woven|=Running;
        if(Use && Id && !Active && !Walk){Active=Id;Time=Message=0.;}
        if(!Active)return;
        if(Active!=Id || Walk){Cancel();return;}
        Time+=Dt;
        if(Time>=2.05){
            (Active<=3?Notes:Mill)|=1<<((Active-1)%3);
            Last=Active;Active=0;Time=0.;Message=4.5;
        }
    }
    int Discovery(double X,double Y) const {
        if(Message<=0. || Active || Pending(X,Y))return 0;
        return (Last<=3?House(X,Y):Workshop(X,Y))?Last:0;
    }
    void Identify(){
        Matched|=Restored;
        Ninth|=Restored && Woven;
    }
    bool Detail(double End) const {return Ninth && End>=6.4 && End<9.6;}
    double Epilogue(double End) const {return End-(Ninth?8.:Restored?4.8:0.);}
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
