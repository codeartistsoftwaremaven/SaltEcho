#pragma once
#include "HarborLogic.h"

// Survey station on the snapped bow. Positions are in metres and angles in
// degrees. The optical head has its own bearings and never writes to free look.
namespace SaltSurvey
{
using SaltHarbor::Ease;
using SaltHarbor::Point;
struct Pose { double X,Y,Z; };
constexpr Pose Eye{-12.42,17.70,3.85};
constexpr Pose Crest{52.17,24.43,1.845};
constexpr double Height=2.20, Edge=17.15, Landing=16.47;
constexpr double EyeOffset=1.65, Capsule=.9415;
constexpr double Throat=26.56;
inline bool CanClimb(Pose P)
{
    return P.X>=-14.6 && P.X<=-11.18 && P.Y>=14.25 && P.Y<=16.91 && P.Z<1.20;
}
inline double SideStep(Pose P)
{
    if (std::abs(P.Y-Throat)>.52 || P.Z>1.35) return 0.;
    return Ease((P.X-70.85)/1.15)*Ease((78.4-P.X)/1.15);
}
inline double Bearing() { return std::atan2(Crest.Y-Eye.Y,Crest.X-Eye.X)*57.29577951308232; }
inline double Distance() { return std::hypot(Crest.X-Eye.X,Crest.Y-Eye.Y); }
inline double Elevation() { return std::atan2(Crest.Z-Eye.Z,Distance())*57.29577951308232; }
inline double Limit(double X,double A,double B) { return X<A?A:(X>B?B:X); }

enum class Stage { Flats, Climbing, Perched, Descending };
struct Station
{
    Stage State=Stage::Flats;
    Pose From{};
    double T=0.,Align=.3,Bore=8.,Tilt=-.62,Fix=0.,Backstep=0.;
    bool Glass=false,Logged=false;
    bool Mounted() const { return State!=Stage::Flats; }
    bool Perched() const { return State==Stage::Perched; }
    bool InMotion() const { return Mounted() && !Perched(); }
    bool Begin(Pose P)
    {
        if(Mounted() || !CanClimb(P)) return false;
        From=P;
        // A diagonal from beside the ladder can clip a batten. First clear
        // its front face at the original X, then approach the centre.
        Backstep=P.Y>Landing+.14 ? .18+(P.Y-Landing)/2.85 : 0.;
        Align=.23+std::hypot(P.X-Eye.X,Backstep>0.?0.:P.Y-Landing)/2.85;
        State=Stage::Climbing;
        T=-Align-Backstep;
        return true;
    }
    void Lower()
    {
        if(!Perched()) return;
        Glass=false;
        From={Eye.X,Landing,Capsule};
        State=Stage::Descending;
        T=1.;
    }
    // The capsule clears the edge vertically before crossing the deck. Use
    // the same path in reverse so there is no jump back to the trigger.
    Pose Position() const
    {
        if(T < -Align && Backstep>0.){
            const double U=Ease(1.+(T+Align)/Backstep);
            return {From.X,From.Y+(Landing-From.Y)*U,From.Z};
        }
        if(T<0.){
            double U=Ease(1.+T/Align);
            const double Y=Backstep>0.?Landing:From.Y+(Landing-From.Y)*U;
            return {From.X+(Eye.X-From.X)*U,Y,From.Z+(Capsule-From.Z)*U};
        }
        double Z=.39*Ease(T/.25)+.77*Ease((T-.19)/.32)+1.085*Ease((T-.46)/.29)-.045*Ease((T-.88)/.12);
        return {Eye.X,Landing+.105*Ease(T/.28)+(Eye.Y-Landing-.105)*Ease((T-.705)/.275),Capsule+Z};
    }
    void Advance(double Dt)
    {
        if(Dt<=0. || !InMotion()) return;
        if(State==Stage::Climbing){
            if(T<0.) { T+=Dt; if(T>0.) T/=2.16; }
            else T+=Dt/2.16;
            if(T>=1.) { T=1.; State=Stage::Perched; }
        } else {
            T-=Dt/1.73;
            if(T<=0.) { T=0.; State=Stage::Flats; }
        }
    }
    void Observe(bool Held,double DX,double DY,double Dt)
    {
        if(Dt<=0.) return;
        Glass=Held && Perched();
        if(!Glass){ if(!Logged)Fix=0.; return; }
        Bore=Limit(Bore+DX*.027,-24.,34.);
        Tilt=Limit(Tilt+DY*.025,-16.,22.);
        const double Error=std::hypot(Bore-Bearing(),Tilt-Elevation());
        if(!Logged){
            Fix=Limit(Fix+(Error<=.61?Dt:-Dt*2.)/.55,0.,1.);
            Logged=Fix>=1.;
        }
    }
};
}
