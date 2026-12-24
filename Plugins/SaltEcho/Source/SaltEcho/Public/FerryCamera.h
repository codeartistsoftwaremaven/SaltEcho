#pragma once
#include "HarborLogic.h"

namespace SaltHarbor
{
// A short leaky integrator accepts coherent mouse motion, not sensor jitter.
// Input units match the normal manual camera, before conversion to degrees.
struct LookIntent
{
    double X=0, Y=0;
    bool Deliberate(double Dt,double DX,double DY)
    {
        const double Decay=std::exp(-Dt/.19);
        X=X*Decay+DX;
        Y=Y*Decay+DY;
        return X*X+Y*Y>=12.*12.;
    }
};
struct FerryLook : LookIntent
{
    double Previous=-1;
    bool Active=false, WasHeld=false;
    bool Track(double Time,double Dt,double DX,double DY,bool Walking,bool Held)
    {
        const bool Sailing=Time>=0 && Time<Playback;
        // Step can end a voyage and ring again in the same tick. A paused
        // time of zero must never re-arm the guide after manual takeover.
        if (Held && Sailing && (!WasHeld || Previous<0 || Previous>=Playback || Time<Previous))
        {
            Active=true;
            X=Y=0;
        }
        WasHeld=Held;
        Previous=Time;
        if (!Held || !Sailing || Walking || VoyageProgress(Time)>=.495) Active=false;
        if (!Active) return false;
        if (Deliberate(Dt,DX,DY)) Active=false;
        return Active;
    }

    // Swing just far enough to show the bend. Do not point at the dock entrance.
    static double Pan(double Time,Point Player)
    {
        const Point P=Sample(VoyageProgress(Time+.21));
        const double A=std::atan2(P.Y-Player.Y,P.X-Player.X)*57.295779513;
        return Ease((Time-4.55)/1.40)*.83*A;
    }
};

// An interruptible crane shot, independent of the stored walking angles.
// Taking control vetoes the shot for the rest of the scene until a fresh F.
struct ChartLook : LookIntent
{
    bool AcceptLook(double Time,double Dt,double DX,double DY)
    {
        if(Time<0. || Cancelled) { X=Y=0; return true; }
        return Deliberate(Dt,DX,DY);
    }
    // Metres. A camera beneath the bell must first slide out sideways at
    // its original height. Even in reverse, never cross the gantry below 4.52 m.
    struct Position { double East,North,Up; };
    static Position Crane(Position P,double T)
    {
        const double Offset=P.East-Inner.X;
        const bool Under=std::abs(Offset)<1.18 && std::abs(P.North-Inner.Y)<2.60;
        if(Under)
            P.East+=(std::copysign(1.18,Offset)-Offset)*Ease(T/.18);
        const double Lift=Under?Ease((T-.18)/.55):Ease(T/.69);
        const double Travel=Ease((T-.49)/.51);
        return {P.East+(98.35-P.East)*Travel,P.North+(31.-P.North)*Travel,
                P.Up+(8.88-P.Up)*Lift};
    }
    bool Cancelled=false, WasHeld=false;
    double Blend=0.;
    void Step(double T,double Dt,bool Manual,bool Held,bool Nearby)
    {
        const bool Toggle=Held && !WasHeld;
        WasHeld=Held;
        if(T<0.) { X=Y=0; Cancelled=false; Blend=0.; return; }
        if(Manual || !Nearby) { Cancelled=true; Blend=0.; return; }
        if(Toggle) { Cancelled=!Cancelled; X=Y=0; }
        if(Cancelled) Blend=Unit(Blend-Dt/.91);
        else if(T>=LiftAt) Blend=Unit(Blend+Dt/(Above-LiftAt));
    }
};
}
