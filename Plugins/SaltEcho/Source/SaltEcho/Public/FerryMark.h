#pragma once
#include "HarborLogic.h"
#include <initializer_list>
namespace SaltHarbor
{
// The prow, mast and split sun form the last boat's tally. Positive lateral
// coordinates are to the viewer's right on a west-facing archive panel.
constexpr double RegisterX=102.4, RegisterY=7.76, RegisterZ=3.74;
template<class Stroke>
inline void Prow(Stroke Draw)
{
    Draw(-1.,-.16,-.58,-.54);
    Draw(-.58,-.54,.54,-.54);
    Draw(.54,-.54,1.,-.16);
    Draw(-.82,-.32,.81,-.32);
    Draw(-.04,-.32,-.04,.76);
    Draw(-.04,.66,-.58,-.02);
    Draw(-.58,-.02,-.04,-.02);
    Draw(.23,.44,.46,.68);
    Draw(.46,.68,.69,.44);
    Draw(.69,.44,.46,.20);
    Draw(.46,.20,.23,.44);
}
template<class Stroke>
inline void AnswerMarks(double T,Stroke Draw)
{
    for(int Side:{-1,1})
    {
        double Age=T-(Side<0?ReplyOne:ReplyTwo);
        if(Age<=0.) continue;
        double Progress=Ease(Age/.66)*11;
        Prow([&](double X,double Z,double U,double W){
            const double Fraction=Unit(Progress);
            Progress-=1.;
            if(Fraction<=0.) return;
            double Y=31+Side*RegisterY;
            Draw(RegisterX-.067,Y+1.42*X,RegisterZ+1.42*Z,
                 Y+1.42*(X+(U-X)*Fraction),RegisterZ+1.42*(Z+(W-Z)*Fraction));
        });
    }
}

// Shared by the engine and the software preview.
constexpr double SlotY(int J) { return -1.22+.61*J; }
template<class Stroke>
inline void RegisterAndChart(double T,Stroke Draw)
{
    if(T<=FifthOn) return;
    const double X=RegisterX-.13, Y=31+RegisterY+SlotY(4);
    const double H=Ease((T-FifthOn)/.23);
    for(int J=-1;J<=1;++J)
        Draw(X,Y+.066*J,1.30,X,Y+.066*J,1.30+.38*H,.074);
    const double End=ChartProgress(T)*(ChartCount-1);
    for(int I=0;I<ChartCount-1 && I<End;++I)
    {
        Point A=Chart(I), B=Mix(A,Chart(I+1),Unit(End-I));
        Draw(A.X,A.Y,1.15,B.X,B.Y,1.15,I<Count-1?.046:.075);
    }
    for(int I:{0,Count-1,ChartCount-1})
    {
        if(End<I || End<=0.) continue;
        Point P=Chart(I);
        for(int S:{-1,1})
        {
            double W=I==ChartCount-1?.143:.083;
            for(int K:{-1,1})
                Draw(P.X+W*S,P.Y,1.17,P.X,P.Y+W*K,1.17,.032);
        }
    }
}
}
