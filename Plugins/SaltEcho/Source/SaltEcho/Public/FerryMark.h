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
}
