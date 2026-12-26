#pragma once
#include <cmath>

// Metres, seconds. The same timeline drives rendering, input and the dry run.
namespace SaltHarbor
{
struct Point { double X, Y; };
constexpr Point Start{-25.,13.};
constexpr double StartYaw=-14.03624347;
constexpr Point Outer{27, 0}, Inner{94, 31};
constexpr double Water = 8.0, Playback = 18.0, Rise = 1.35, Fade = 1.65;
constexpr double ReplyOne = 1.60, ReplyTwo = 2.45;
constexpr double FifthOn=3.32, LiftAt=4.04, Above=6.60, DockAt=9.05;
constexpr double Beyond=9.62, ChartEnd=11.0, Question=13.45, EndTitle=16.60, CreditsEnd=20.60;
constexpr double Interaction = 3.8;
constexpr Point Route[] = {
    {18,0}, Outer, {38,0}, {42,.6}, {45,2.2}, {47,5}, {48,9}, {48,18},
    {49,29}, {51,36}, {55,38}, {59,38}, {62,36}, {63.5,32}, {66,31}, {75,31}, {86,31}
};
constexpr int Count = sizeof(Route)/sizeof(Route[0]);
inline double Unit(double T) { return T<0 ? 0 : (T>1 ? 1 : T); }
inline double Ease(double T) { T=Unit(T); return T*T*(3-2*T); }
inline double Distance(Point A, Point B) { return std::hypot(B.X-A.X,B.Y-A.Y); }
inline Point Mix(Point A, Point B, double T) { return {A.X+(B.X-A.X)*T,A.Y+(B.Y-A.Y)*T}; }
inline double ArcLength()
{
    double Sum=0;
    for (int I=1; I<Count; ++I) Sum+=Distance(Route[I-1],Route[I]);
    return Sum;
}
inline Point Sample(double Progress)
{
    if (Progress<=0) return Route[0];
    if (Progress>=1) return Route[Count-1];
    static const double Length=ArcLength();
    double Remaining=Length*Progress;
    for (int I=1; I<Count; ++I)
    {
        const Point A=Route[I-1], B=Route[I];
        const double D=Distance(A,B);
        if (D>0 && Remaining<=D) return Mix(A,B,Remaining/D);
        Remaining-=D;
    }
    return Route[Count-1];
}
inline double VoyageProgress(double T) { return Unit((T-Rise)/(Playback-Rise-Fade)); }
inline double Tide(double T) { return Ease(T/Rise)*Ease((Playback-T)/Fade); }
inline double Heading(double P)
{
    const Point A=Sample(P-.018), B=Sample(P+.018);
    return std::atan2(B.Y-A.Y,B.X-A.X);
}
// The etched course begins at the first bell. It continues beyond the known dock.
constexpr int ChartCount=Count+2;
inline Point Chart(int I)
{
    Point P = I<Count-1 ? Route[I+1] : (I==Count-1 ? Inner : (I==Count ? Point{103,16} : Point{112,23}));
    return {98.9+(P.X-69.5)*.059,31+(P.Y-16)*.037};
}
// Pause at the inner bell before crossing the watershed.
inline double ChartProgress(double T)
{
    const double Known=(Count-1.)*Ease((T-Above+.36)/(DockAt-Above+.36));
    return (Known+2.*Ease((T-Beyond)/(ChartEnd-Beyond)))/(ChartCount-1.);
}
enum Find { NoneFound=0, Relief=1, Gauge=2, Station=4 };
inline Find Inspectable(Point P)
{
    if (P.X<16.7 && Distance(P,{15.4,-3.77})<=8.35) return Relief;
    if (P.X<52.5 && Distance(P,{51.2,24.43})<=5.65) return Gauge;
    if (P.X<102.4 && (Distance(P,{102.4,23.24})<=5. || Distance(P,{102.4,38.76})<=5.)) return Station;
    return NoneFound;
}
struct Events
{
    bool Ring=false, ReplyA=false, ReplyB=false;
};
struct Sequence
{
    double Voyage=-1, Answer=-1;
    bool HasRung=false;
    int Notes=0;
    Find Reading=NoneFound;
    double ReadFor=0;
    int ReplyStage() const { return (Answer>=ReplyOne)+(Answer>=ReplyTwo); }
    bool Compared() const { return (Notes & (Relief|Gauge))==(Relief|Gauge); }
    static bool Near(Point P, Point Bell) { return Distance(P,Bell)<=Interaction; }
    bool Sailing() const { return Voyage>=0 && Voyage<Playback; }
    bool Finished() const { return Answer>=ReplyTwo; }
    bool SurfaceMapped() const { return Answer>=EndTitle; }
    bool AtLift(Point P) const {return Answer>=CreditsEnd && Distance(P,Inner)<6.5;}
    bool LiftReady(Point P,double ChartBlend) const {return AtLift(P) && ChartBlend<=0.;}
    Events Step(double Dt, Point P, bool Pressed, int Seen=2)
    {
        Events Out;
        if (!(Dt>=0) || !std::isfinite(Dt)) Dt=0;
        ReadFor-=Dt;
        if(ReadFor<=0.) Reading=NoneFound;
        const Find Item=Inspectable(P);
        if (Pressed && Item!=NoneFound && (Answer<0 || Answer>=CreditsEnd))
        {
            Notes|=Item;
            Reading=Item;
            ReadFor=4.5;
        }
        if (Answer>=0)
        {
            // Present each attack before timing the next, even if a frame
            // straddled both. The stream also waits for display acknowledgement.
            const int Stage=ReplyStage();
            if (Seen<Stage) return Out;
            Answer+=Dt;
            if (Stage==0 && Answer>=ReplyOne) { Answer=ReplyOne; Out.ReplyA=true; }
            if (Stage==1 && Answer>=ReplyTwo) { Answer=ReplyTwo; Out.ReplyB=true; }
            return Out;
        }
        if (Sailing()) Voyage+=Dt;
        if (Pressed && Near(P,Inner))
        {
            Answer=0;
            Voyage=-1;
            Out.Ring=true;
        }
        else if (Pressed && Near(P,Outer) && !Sailing())
        {
            HasRung=true;
            Voyage=0;
            Out.Ring=true;
        }
        if (Out.Ring) Reading=NoneFound;
        return Out;
    }
};
}
