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
constexpr double ReplyOne = 1.60, ReplyTwo = 2.45, ChartEnd = 5.80, EndTitle = 8.30;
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
inline double ChartProgress(double T) { return Unit((T-ReplyOne)/(ChartEnd-ReplyOne)); }
struct Events
{
    bool Ring=false, ReplyA=false, ReplyB=false;
    // If both thresholds fall inside a stalled frame, preserve the second attack.
    double SecondDelay() const { return ReplyA && ReplyB ? ReplyTwo-ReplyOne : 0.; }
};
struct Sequence
{
    double Voyage=-1, Answer=-1;
    bool HasRung=false;
    static bool Near(Point P, Point Bell) { return Distance(P,Bell)<=Interaction; }
    bool Sailing() const { return Voyage>=0 && Voyage<Playback; }
    bool Finished() const { return Answer>=ReplyTwo; }
    bool ChapterComplete() const { return Answer>=EndTitle; }
    Events Step(double Dt, Point P, bool Pressed)
    {
        Events Out;
        if (!(Dt>=0) || !std::isfinite(Dt)) Dt=0;
        if (Answer>=0)
        {
            const double Old=Answer;
            Answer+=Dt;
            Out.ReplyA=Old<ReplyOne && Answer>=ReplyOne;
            Out.ReplyB=Old<ReplyTwo && Answer>=ReplyTwo;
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
        return Out;
    }
};
}
