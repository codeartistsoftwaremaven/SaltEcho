#pragma once
#include "HarborScene.h"
#include <initializer_list>

// Bind pose in metres, relative to the soles. Local +X is forward.
// Both renderers use the same cloth profiles, pivot offsets and stride.
namespace SaltKit
{
using namespace SaltScene;
enum Dye { Ochre=SkinCount, Boot, Khaki, Tape, Lens, Rust, Webbing, Linen, DyeEnd };
constexpr V Dyes[]={{195,81,36},{43,42,41},{102,99,76},{237,205,146},
                     {44,92,100},{133,50,26},{68,65,54},{172,152,114}};
constexpr V Pivot[]={{0,0,0},{0,-.103,.906},{0,-.103,.506},{0,-.215,1.405},{0,-.215,1.111},
                             {0, .103,.906},{0, .103,.506},{0, .215,1.405},{0, .215,1.111},
                             {0,-.103,.125},{0,.103,.125}};
constexpr int Parent[]={-1,0,1,0,3,0,5,0,7,2,6};
constexpr int JointCount=sizeof(Parent)/sizeof(Parent[0]);
static_assert(JointCount==sizeof(Pivot)/sizeof(Pivot[0]),"rig mismatch");
struct Gear
{
    Mesh Pieces[JointCount];
    // Horizontal sections are ellipses or rounded rectangles. Vary the seams
    // at each station so the silhouette gathers at the elbows, cuffs and knees.
    struct Cut { double Z,X,R,D; };
    static void Tailor(Mesh& M,int Tone,double Y,std::initializer_list<Cut> Shape,
                       double Curve=1.,double Fold=.028)
    {
        constexpr int N=14;
        V Prev[N]={},Next[N]={};
        int Row=0;
        for (auto C:Shape)
        {
            for(int J=0;J<N;++J)
            {
                double A=2*Pi*J/N;
                auto Round=[&](double F){return std::copysign(std::pow(std::abs(F),Curve),F);};
                double R=1.+Fold*(std::sin(A*5+.9*Row)+.57*std::sin(3*A-Row));
                Next[J]={C.X+C.R*R*Round(std::cos(A)),Y+C.D*R*Round(std::sin(A)),C.Z+Fold*.14*std::sin(2*A+Row)};
            }
            for (int J=0;J<N;++J)
            {
                int K=(J+1)%N;
                V Center{C.X,Y,C.Z};
                if (Row) M.Quad(Prev[J],Prev[K],Next[K],Next[J],Tone,.93+.066*std::sin(2*J+Row));
                else M.Tri(Center,Next[K],Next[J],Tone);
                if (Row+1==int(Shape.size())) M.Tri(Center,Next[J],Next[K],Tone);
            }
            for(int J=0;J<N;++J) Prev[J]=Next[J];
            ++Row;
        }
    }
    Gear()
    {
        auto& M=Pieces[0];
        Tailor(M,Ochre,0,{{.813,0,.137,.186},{.855,0,.157,.205},{.991,0,.138,.176},
            {1.034,0,.149,.171},{1.08,0,.135,.168},{1.26,.012,.157,.207},
            {1.38,.006,.158,.231},{1.438,0,.124,.215},{1.49,0,.082,.107}},.81,.052);
        Tailor(M,Webbing,0,{{.945,0,.16,.21},{1.018,0,.158,.2}},.74);
        Tailor(M,Rust,0,{{1.37,-.025,.156,.242},{1.432,-.054,.194,.222},{1.488,-.056,.184,.20},{1.535,-.05,.132,.136}});
        Tailor(M,Boot,0,{{1.475,.014,.114,.135},{1.556,.022,.128,.128},{1.633,.04,.094,.107}});
        Tailor(M,Ochre,0,{{1.512,-.015,.113,.126},{1.566,.005,.146,.135},{1.682,.016,.145,.132},
            {1.737,.014,.138,.118},{1.781,.01,.096,.085},{1.796,0,.041,.036}});
        Tailor(M,Rust,0,{{1.625,.011,.155,.143},{1.668,.016,.153,.142}},.86);
        Tailor(M,Lens,0,{{1.591,.137,.035,.092},{1.639,.143,.046,.119},{1.68,.133,.043,.105}},.72,.01);
        Tailor(M,Webbing,0,{{1.675,.137,.086,.127},{1.695,.116,.079,.131}},.75);
        M.Rod({.158,0,.989},{.165,0,1.429},.008,.008,Boot,6);
        // Canvas rucksack with a compression lid, lower pocket and laced map sleeve.
        Tailor(M,Khaki,0,{{.969,-.21,.069,.125},{1.012,-.214,.108,.168},{1.2,-.224,.115,.174},
            {1.338,-.216,.106,.16},{1.42,-.198,.072,.14}},.46,.046);
        Tailor(M,Webbing,0,{{1.30,-.226,.118,.173},{1.37,-.215,.128,.181},{1.424,-.2,.094,.153}},.54);
        Tailor(M,Webbing,0,{{1.013,-.286,.065,.117},{1.081,-.293,.073,.149},{1.153,-.295,.067,.14}},.45);
        M.Rod({-.22,-.211,1.44},{-.22,.211,1.44},.061,.061,Linen,12);
        M.Rod({-.214,.157,1.388},{-.197,.161,1.926},.012,.004,Boot,7);
        M.Rod({-.193,.159,1.914},{-.193,.159,1.935},.012,.012,Tape,7);
        for(int S:{-1,1})
        {
            double Y=S*.102, ArmY=S*.215;
            M.Rod({-.21,Y,1.44},{-.21,Y+S*.03,1.44},.074,.074,Webbing,12);
            M.Rod({-.251,Y*1.84,1.043},{-.23,Y*1.85,1.329},.045,.048,S<0?Linen:Rust,9);
            for (double Z:{1.079,1.26}) M.Rod({-.25,Y*1.84,Z},{-.25,Y*1.84,Z+.024},.052,.052,Boot,9);
            M.Rod({-.315,Y,1.431},{-.354,Y,1.18},.016,.017,Boot,6);
            M.Rod({-.349,Y,1.23},{-.369,-Y,1.112},.007,.006,Linen,6);
            M.Brick({-.351,Y,1.306},{.018,.041,.036},Tape);
            M.Rod({.126,Y,.994},{.125,Y*1.48,1.421},.021,.029,Webbing,8);
            M.Rod({.123,Y*1.48,1.422},{-.172,Y*1.26,1.431},.032,.031,Webbing,8);
            Tailor(M,Khaki,S*.188,{{.896,0,.064,.04},{.934,0,.087,.051},{1.025,0,.083,.04}},.46);
            const int I=S<0?1:5;
            auto& Hip=Pieces[I];
            auto& Leg=Pieces[I+1];
            auto& Arm=Pieces[I+2];
            auto& Hand=Pieces[I+3];
            Tailor(Hip,Khaki,Y,{{.451,.004,.071,.073},{.502,.01,.091,.082},{.554,0,.086,.089},
                {.592,-.005,.101,.088},{.62,0,.094,.093},{.774,0,.119,.101},{.87,0,.113,.101},{.933,0,.095,.09}},.92,.072);
            Tailor(Hip,Webbing,1.78*Y,{{.634,-.014,.074,.037},{.766,-.009,.071,.044},{.783,-.007,.068,.039}},.42);
            Tailor(Leg,Khaki,Y,{{.195,0,.072,.063},{.255,0,.081,.071},{.346,-.013,.088,.075},
                {.416,-.009,.078,.064},{.467,.004,.092,.077},{.51,0,.08,.077}},1.,.067);
            Tailor(Leg,Webbing,Y,{{.394,.042,.038,.075},{.47,.071,.041,.077},{.543,.066,.034,.062}},.66);
            auto& Ankle=Pieces[S<0?9:10];
            Tailor(Ankle,Boot,Y,{{.003,.042,.157,.081},{.037,.043,.16,.082},{.085,.038,.143,.077},
                {.137,0,.09,.073},{.218,0,.086,.074},{.24,0,.089,.074}},.65,.011);
            Tailor(Leg,Webbing,Y,{{.166,0,.092,.08},{.238,0,.093,.077},{.264,0,.084,.084}});
            Tailor(Arm,Ochre,ArmY,{{1.072,-.01,.064,.074},{1.13,-.01,.087,.082},
                {1.161,-.006,.076,.076},{1.215,0,.086,.083},{1.349,0,.097,.092},
                {1.419,0,.086,.079},{1.456,0,.055,.05}},1.,.055);
            Tailor(Arm,Rust,ArmY,{{1.333,0,.103,.099},{1.399,0,.098,.093},{1.45,0,.078,.066},{1.469,0,.048,.04}});
            Tailor(Arm,Tape,ArmY,{{1.306,0,.1,.098},{1.33,0,.101,.098}});
            Tailor(Hand,Ochre,ArmY,{{.842,0,.064,.06},{.896,0,.074,.067},{.939,0,.065,.065},
                {1.035,-.01,.082,.074},{1.106,-.01,.077,.076},{1.153,-.01,.052,.064}},.95,.062);
            Tailor(Hand,Boot,ArmY,{{.692,.016,.035,.028},{.726,.01,.057,.033},{.799,0,.061,.048},
                {.838,0,.049,.044},{.883,0,.073,.066}},.88);
            Hand.Rod({.042,ArmY,.798},{.085,ArmY-.028*S,.747},.029,.016,Boot,7);
        }
        for(int I=1;I<JointCount;++I) for(auto& F:Pieces[I].Faces)
            for(V* P:{&F.A,&F.B,&F.C}) *P=*P-Pivot[I];
    }
};
// Each stride alternates a planted foot with a shorter recovery phase.
// Lean into the load at speed, with two small vertical impulses per cycle.
inline double Reach(double T,double Weight) { return .358*Weight*std::sin(T); }
inline V Sway(double Phase,double Weight)
{
    const double X=Reach(Phase,Weight);
    return {0.,.024*Weight*std::cos(Phase),
            std::sqrt(.781*.781-X*X)-.781-.009*Weight};
}
// Two-link sagittal IK. Both boots share the same support plane.
// Solve for the ankle in the pelvis frame, then counter-rotate the boot
// during contact to stop it swinging through the salt with the shin.
inline double Angle(int I,double Phase,double Weight)
{
    const bool Right=I==10 || (I>=5 && I<=8);
    const double T=Right?Phase+Pi:Phase;
    if(I==3 || I==7) return -24*std::sin(T-.21)*Weight-8;
    if(I==4 || I==8) return 15+Weight*(13-9*std::sin(T-.51));
    const double Swing=std::fmax(0.,std::cos(T));
    const double X=Reach(T,Weight);
    const double Drop=.781+Sway(Phase,Weight).Z-.173*Weight*Swing*Swing;
    const double K=std::acos(std::fmin(1.,std::fmax(-1.,(X*X+Drop*Drop-.4*.4-.381*.381)/(.8*.381))));
    const double Hip=std::atan2(X,Drop)+std::atan2(.381*std::sin(K),.4+.381*std::cos(K));
    if(I==1 || I==5) return Hip*180./Pi;
    if(I==2 || I==6) return -K*180./Pi;
    return (K-Hip)*180./Pi-14.*Weight*Swing*Swing;
}
}
