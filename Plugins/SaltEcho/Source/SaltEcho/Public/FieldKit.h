#pragma once
#include "HarborScene.h"
#include <initializer_list>

// Bind pose in metres, relative to the soles. Local +X is forward.
// Both renderers use the same cloth profiles, pivot offsets and stride.
namespace SaltKit
{
using namespace SaltScene;
enum Dye { Ochre=SkinCount, Boot, Khaki, Tape, Lens, Rust, Webbing, Linen, Brass, Hem, Slate, DyeEnd };
constexpr V Dyes[]={{195,81,36},{43,42,41},{102,99,76},{237,205,146},
                     {44,92,100},{133,50,26},{68,65,54},{172,152,114},{183,134,74},{218,106,53},{38,52,58}};
constexpr V Pivot[]={{0,0,0},{0,-.103,.906},{0,-.103,.506},{0,-.215,1.405},{0,-.215,1.111},
                             {0, .103,.906},{0, .103,.506},{0, .215,1.405},{0, .215,1.111},
                             {0,-.103,.125},{0,.103,.125},
                             {.025,0,1.504},{0,-.215,.838},{0,.215,.838},{-.224,0,1.36},
                             {0,-.229,.754},{0,.229,.754}};
constexpr int Parent[]={-1,0,1,0,3,0,5,0,7,2,6,0,4,8,0,12,13};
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
        constexpr int N=20;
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
        auto Separate=[&](int Id,std::size_t Start){
            auto& Part=Pieces[Id].Faces;
            Part.insert(Part.end(),M.Faces.begin()+Start,M.Faces.end());
            M.Faces.resize(Start);
        };
        const auto Neck=M.Faces.size();
        // Buff over the nose, glacier glasses and a tied coil of hair.
        Tailor(M,Linen,0,{{1.509,.064,.049,.071},{1.571,.064,.087,.094},
            {1.632,.042,.108,.1},{1.692,.02,.109,.094},{1.72,.014,.091,.081}},1.,.009);
        Tailor(M,Webbing,0,{{1.488,.024,.117,.13},{1.536,.06,.113,.107},
            {1.574,.077,.103,.101},{1.606,.082,.096,.093}},.94,.045);
        Tailor(M,Boot,0,{{1.603,.041,.114,.112},{1.634,.035,.128,.116},{1.656,.036,.123,.117}},.91,.006);
        for(int D:{-1,1}){
            Tailor(M,Lens,D*.054,{{1.606,.145,.024,.039},{1.63,.154,.027,.046},
                {1.651,.142,.024,.046}},.71,.008);
            M.Rod({.159,.042*D,1.651},{.157,.089*D,1.644},.004,.004,Tape,5);
        }
        Tailor(M,Boot,0,{{1.543,-.049,.045,.081},{1.612,-.045,.073,.105},
            {1.687,.004,.131,.119},{1.732,.001,.111,.101},{1.762,-.008,.079,.076},
            {1.776,-.014,.032,.032}},1.,.013);
        Tailor(M,Boot,-.015,{{1.542,-.153,.04,.047},{1.581,-.17,.085,.079},
            {1.629,-.159,.076,.091},{1.678,-.152,.062,.073},{1.694,-.149,.022,.04}});
        for(int I=0;I<19;++I){
            double A=I*.332,Y=std::cos(A),Z=std::sin(A);
            M.Rod({-.06,Y*.1,1.642+Z*.108},{-.18,Y*.051-.016,1.607+Z*.059},.012,.009,I%4?Boot:Webbing,6);
            M.Rod({-.162,Y*.056-.016,1.607+Z*.056},{-.242,Y*.034-.016,1.6+Z*.027},.014,.013,Boot,6);
        }
        M.Rod({-.107,-.006,1.63},{-.139,-.013,1.624},.069,.064,Rust,12);
        // Copper hinges, leather bridge, double-stitched glacier goggles.
        for(int S:{-1,1}){
            for(int I=0;I<20;I++){
                auto Rim=[&](double A){return V{.165,.054*S+.045*std::sin(A),1.629+.024*std::cos(A)};};
                M.Rod(Rim(I*Pi/10.),Rim((I+1)*Pi/10.),.003,.003,Brass,5,false);
            }
            M.Rod({.123,.093*S,1.633},{-.049,.117*S,1.617},.009,.008,Slate,6);
            M.Rod({.061,.106*S,1.626},{.073,.105*S,1.626},.011,.011,Brass,6);
            for(int I=0;I<6;++I)M.Rod({.069,.079*S,1.685+I*.006},
                {-.052,.119*S,1.635+I*.006},.0045,.003,Webbing,5);
        }
        M.Rod({.169,-.015,1.638},{.169,.015,1.638},.006,.006,Boot,6);
        Separate(11,Neck);
        // Fluted hood lying against the nape, retaining the orange silhouette.
        Tailor(M,Ochre,0,{{1.323,-.108,.099,.152},{1.421,-.11,.14,.237},
            {1.472,-.098,.127,.215},{1.516,-.101,.109,.194},{1.528,-.095,.068,.168}},.91,.071);
        Tailor(M,Rust,0,{{1.473,-.104,.132,.199},{1.497,-.104,.127,.203}},.92,.056);
        M.Rod({.158,0,.989},{.165,0,1.429},.008,.008,Boot,6);
        const auto Pack=M.Faces.size();
        // Canvas rucksack with a compression lid, lower pocket and laced map sleeve.
        Tailor(M,Khaki,0,{{.969,-.21,.069,.125},{1.012,-.214,.108,.168},{1.2,-.224,.115,.174},
            {1.338,-.216,.106,.16},{1.42,-.198,.072,.14}},.46,.046);
        Tailor(M,Webbing,0,{{1.30,-.226,.118,.173},{1.37,-.215,.128,.181},{1.424,-.2,.094,.153}},.54);
        Tailor(M,Webbing,0,{{1.013,-.286,.065,.117},{1.081,-.293,.073,.149},{1.153,-.295,.067,.14}},.45);
        M.Rod({-.22,-.211,1.44},{-.22,.211,1.44},.061,.061,Linen,12);
        Tailor(M,Slate,0,{{1.159,-.344,.018,.067},{1.205,-.35,.024,.073},{1.297,-.34,.019,.07}},.47);
        M.Brick({-.38,0,1.24},{.013,.09,.07},Brass);
        M.Brick({-.388,0,1.24},{.009,.08,.06},Lens);
        for(int I=-2;I<=2;I++)M.Brick({-.395,.014*I,1.241},{.003,.004,.032-.004*std::abs(I)},Tape);
        Separate(14,Pack);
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
            // Offset tread, lacing, heel guard, and pleated shell panels.
            for(int K=0;K<7;K++){
                Ankle.Brick({-.079+.039*K,Y,.017},{.023,.156,.029},Slate);
                if(K<4){
                    double X=.146-K*.021,Z=.088+K*.022;
                    for(int D:{-1,1}){
                        Ankle.Rod({X,Y+D*.054,Z},{X-.021,Y-D*.054,Z+.022},.004,.003,Linen,5);
                        Ankle.Brick({X,Y+D*.055,Z},{.015,.013,.012},Brass);
                    }
                }
            }
            Tailor(Ankle,Slate,Y,{{.035,.028,.158,.083},{.052,.029,.157,.083}},.65);
            for(int K=0;K<4;K++){
                const double Z=1.153+K*.044;
                Arm.Rod({-.057,ArmY+S*.064,Z+.025},{.028,ArmY+S*.077,Z},.007,.004,K%2?Hem:Rust,6);
                Hip.Rod({-.072,Y+S*.054,.61+K*.051},{-.102,Y+S*.02,.599+K*.051},.007,.006,Webbing,6);
            }
            Tailor(Leg,Webbing,Y,{{.166,0,.092,.08},{.238,0,.093,.077},{.264,0,.084,.084}});
            Tailor(Arm,Ochre,ArmY,{{1.072,-.01,.064,.074},{1.13,-.01,.087,.082},
                {1.161,-.006,.076,.076},{1.215,0,.086,.083},{1.349,0,.097,.092},
                {1.419,0,.086,.079},{1.456,0,.055,.05}},1.,.055);
            Tailor(Arm,Rust,ArmY,{{1.333,0,.103,.099},{1.399,0,.098,.093},{1.45,0,.078,.066},{1.469,0,.048,.04}});
            Tailor(Arm,Tape,ArmY,{{1.306,0,.1,.098},{1.33,0,.101,.098}});
            Tailor(Hand,Ochre,ArmY,{{.842,0,.064,.06},{.896,0,.074,.067},{.939,0,.065,.065},
                {1.035,-.01,.082,.074},{1.106,-.01,.077,.076},{1.153,-.01,.052,.064}},.95,.062);
            auto& Palm=Pieces[S<0?12:13];
            Tailor(Palm,Boot,ArmY,{{.692,.016,.035,.028},{.726,.01,.057,.033},{.799,0,.061,.048},
                {.838,0,.049,.044},{.883,0,.073,.066}},.88);
            Palm.Rod({.042,ArmY,.798},{.085,ArmY-.028*S,.747},.029,.016,Boot,7);
        }
        // Storm flap and double row of snaps down the front of the shell.
        for(int K=0;K<7;K++){
            double Z=1.065+.049*K;
            M.Brick({.162,.019,Z},{.018,.019,.052},Rust);
            M.Rod({.166,.02,Z},{.177,.02,Z},.007,.007,Brass,6);
        }
        for(int S:{-1,1}){
            M.Rod({.148,.078*S,1.36},{.139,.127*S,1.33},.012,.009,Hem,6);
            M.Rod({-.16,.155*S,1.41},{-.196,.14*S,1.462},.008,.008,Hem,6);
            for(int I=0;I<8;I++){
                auto P=[&](int J){double R=.25+J*.15;
                    return V{-.102-.138*std::cos(R),S*.233*std::sin(R),1.433+.013*std::sin(3.*R)};};
                M.Rod(P(I),P(I+1),.005,.005,Hem,6,false);
            }
        }
        const auto Harness=M.Faces.size();
        // Spare line wound around the left shoulder of the pack, and two
        // aluminium locking gates clipped through the lower webbing.
        for(int J=0;J<5;++J){
            auto Coil=[&](double A){
                return V{-.356-.009*J+.017*std::cos(A),-.098+.083*std::sin(A),1.224+.144*std::cos(A)+.007*J};
            };
            for(int I=0;I<24;++I)
                M.Rod(Coil(I*Pi/12.),Coil((I+1)*Pi/12.),.008,.008,J%2?Ochre:Rust,5,false);
        }
        for(int J=0;J<2;++J){
            V Hook{-.381,.042+.062*J,1.088+.029*J};
            for(int I=0;I<12;++I){
                auto Arc=[&](double A){return Hook+V{0,.026*std::sin(A)+.012*std::cos(A),.054*std::cos(A)};};
                M.Rod(Arc(I*Pi/6.),Arc((I+1)*Pi/6.),.005,.005,I>=7 && I<=9?Rust:Tape,6,false);
            }
        }
        // These items are sewn to the moving rucksack, not the jacket.
        Separate(14,Harness);
        M.Rod({.085,-.157,1.446},{.176,-.157,1.446},.041,.034,Boot,12);
        M.Rod({.176,-.157,1.446},{.186,-.157,1.446},.031,.029,Tape,12);
        const auto Bedroll=M.Faces.size();
        // Rolled groundsheet, strap keepers, survey receiver and tool loops.
        M.Rod({-.289,-.245,.938},{-.289,.245,.938},.093,.093,Linen,19);
        for(int S:{-1,1}){
            double Y=.114*S;
            M.Rod({-.289,Y,.938},{-.289,Y+.032*S,.938},.099,.097,Boot,15);
            M.Rod({-.289,.247*S,.938},{-.289,.252*S,.938},.073,.073,Khaki,14);
            M.Rod({-.289,.253*S,.938},{-.289,.256*S,.938},.043,.043,Linen,13);
            M.Rod({-.289,.257*S,.938},{-.289,.259*S,.938},.022,.022,Webbing,11);
            M.Rod({-.354,Y,1.23},{-.366,Y,.99},.012,.011,Boot,6);
            for(int J=0;J<4;J++){
                M.Brick({-.355,Y,1.203+.047*J},{.018,.049,.015},Webbing);
                M.Brick({-.352,.046*S,1.356-.031*J},{.013,.086,.008},Khaki);
            }
            for(int J=0;J<4;J++){
                double H=1.12+J*.048;
                M.Rod({-.082,.217*S,H},{.012,.218*S,H+.013},.008,.009,Rust,6);
            }
            auto& Arm=Pieces[S<0?3:7];
            auto& Hand=Pieces[S<0?4:8];
            Arm.Brick({-.02,.314*S,1.3},{.078,.011,.103},Webbing);
            Arm.Brick({-.019,.322*S,1.306},{.06,.008,.026},Tape);
            Tailor(Hand,Webbing,.215*S,{{.825,0,.079,.068},{.866,0,.082,.072}},.81,.01);
            for(int I=0;I<4;++I){
                double X=-.033+I*.024;
                Pieces[S<0?15:16].Rod({X,.229*S,.754},{X+.022,.227*S,.686+.006*std::abs(I-2)},.014,.011,Boot,7);
            }
        }
        M.Rod({-.223,-.199,1.27},{-.223,-.199,1.838},.013,.009,Webbing,9);
        M.Rod({-.223,-.199,1.83},{-.223,-.199,1.887},.048,.049,Tape,12);
        M.Rod({-.223,-.199,1.849},{-.223,-.199,1.865},.05,.051,Lens,12);
        Separate(14,Bedroll);
        // A rolled survey map, stitched storm flap, weather seals, folds and
        // two sun-bleached bands on the climbing harness.
        auto& Bag=Pieces[14];
        Bag.Rod({-.32,.189,1.003},{-.255,.202,1.493},.039,.037,Khaki,16);
        Bag.Rod({-.255,.202,1.493},{-.251,.203,1.528},.043,.043,Brass,16);
        for(int I=0;I<13;++I){
            double Y=-.139+.022*I;
            Bag.Rod({-.323,Y,1.379},{-.326,Y+.012,1.379},.002,.002,Linen,4);
        }
        for(int Side:{-1,1}){
            auto& Leg=Pieces[Side<0?1:5];
            auto& Jacket=Pieces[Side<0?3:7];
            double Y=Side*.103;
            Tailor(Leg,Boot,Y,{{.596,0,.108,.098},{.634,0,.107,.098}},.95);
            Leg.Brick({-.026,Side*.205,.616},{.045,.014,.041},Brass);
            for(int I=0;I<6;++I){
                double Z=.662+I*.031;
                Leg.Rod({-.112,Y,Z},{-.092,Y-.05*Side,Z+.014},.006,.002,I%3?Khaki:Webbing,5);
                Z=1.133+I*.033;
                Jacket.Rod({-.089,.22*Side,Z},{-.064,.276*Side,Z-.019},.007,.003,I%2?Rust:Hem,5);
            }
            for(int I=0;I<12;++I){
                double X=-.068+.01*I;
                Jacket.Rod({X,.315*Side,1.334},{X+.006,.315*Side,1.334},.0016,.0016,Linen,4);
            }
        }
        // Reinforced survey pack: bar tacks, brass toggles and a folded
        // field notebook retained by two worn leather straps.
        Bag.Brick({-.365,.073,1.266},{.038,.135,.157},Webbing);
        Bag.Brick({-.387,.073,1.316},{.01,.129,.057},Khaki);
        for(int Side:{-1,1}){
            double Y=.073+Side*.041;
            Bag.Brick({-.394,Y,1.26},{.009,.014,.143},Rust);
            Bag.Brick({-.4,Y,1.282},{.009,.026,.018},Brass);
            for(int K=0;K<6;K++){
                const double H=1.211+.009*K;
                Bag.Rod({-.399,Y-.005,H},{-.399,Y+.005,H},.0012,.0012,Linen,4);
            }
            auto& Sleeve=Pieces[Side<0?3:7];
            for(int K=0;K<9;K++){
                double H=1.23+.013*K;
                Sleeve.Rod({-.069,.279*Side,H},{-.071,.278*Side,H+.008},.002,.002,Linen,4);
            }
        }
        for(int I=1;I<JointCount;++I) for(auto& F:Pieces[I].Faces)
            for(V* P:{&F.A,&F.B,&F.C}) *P=*P-Pivot[I];
    }
};
// Two-link planar arm plus an independently pitched glove. Coordinates
// are relative to the shoulder. Reach the same fixed rail from either side.
struct GripPose { double Upper,Lower,Wrist; };
inline GripPose Rail(double Forward,double Drop){
    constexpr double A=.294,B=.273;
    const double Theta=std::acos(std::fmax(-1.,std::fmin(1.,
        (Forward*Forward+Drop*Drop-A*A-B*B)/(2*A*B))));
    const double First=std::atan2(Forward,Drop)-std::atan2(B*std::sin(Theta),A+B*std::cos(Theta));
    return {First*180./Pi,Theta*180./Pi,90.-(First+Theta)*180./Pi};
}
// The wrist travels upwards on the player side of the lip before reaching
// across it. A joint-space blend from the vault pose cut through the wall.
inline GripPose ApproachRail(double U,double Forward,double Drop)
{
    const double ReachOut=SaltHarbor::Ease((U-.16)/.122);
    // Interpolate the wrist in Cartesian space. Interpolating Euler angles
    // swings a straight arm through the copper battens before it can fold.
    const double Rise=SaltHarbor::Ease(U/.14);
    const double X=-.0076+.0516*Rise+(Forward-.044)*ReachOut;
    const double Z=.562*(1.-Rise)+(Drop-.046*(1.-ReachOut))*Rise;
    auto Goal=Rail(X,Z);
    Goal.Wrist=7.+83.*Rise-Goal.Upper-Goal.Lower;
    return Goal;
}
// During stance the boot travels backwards at exactly the speed of the
// pelvis. Shorter ground contact at running speed leaves an aerial phase.
inline double Stance(double Run) { return .50-.215*Run; }
inline double Cycle(double W,double Run){return .716*W/Stance(Run);}
inline double StepTime(double T,double)
{
    double U=std::fmod(T/(2.*Pi)+.5,1.);
    return U<0.?U+1.:U;
}
inline double Reach(double T,double Weight,double Run=0.)
{
    double U=StepTime(T,Run),D=Stance(Run),X=U;
    if(U>D*.5 && U<1.-D*.5){
        double R=(U-D*.5)/(1.-D);
        return -.358*Weight*std::cos(Pi*R);
    }
    if(X>.5) X-=1.;
    return -Cycle(Weight,Run)*X;
}
inline double Raise(double T,double Run)
{
    const double D=Stance(Run);
    double U=(StepTime(T,Run)-D*.5)/(1.-D);
    if(U<=0. || U>=1.) return 0.;
    return std::sin(U*Pi)*std::sin(U*Pi);
}
inline V Sway(double Phase,double Weight,double Run=0.)
{
    const double X=Reach(Phase,Weight,Run);
    const double Air=std::fmin(Raise(Phase,Run),Raise(Phase+Pi,Run));
    return {0.,.017*Weight*std::cos(Phase),
            std::sqrt(.781*.781-X*X)-.781-.009*Weight+Air*.16*Run*Weight};
}
// Keep the loaded shoulders below full extension while the hand is planted.
inline double VaultLean(double U)
{
    return 33.*SaltHarbor::Ease((U-.36)/.17)*SaltHarbor::Ease((.738-U)/.19);
}
inline double HipShift(double Lean,double Tilt)
{
    return .906*(std::sin((Lean+Tilt)*Pi/180.)-std::sin(Lean*Pi/180.))+.046*Tilt/33.;
}
inline double PullDepth(double U)
{
    return .475*SaltHarbor::Ease((U-.285)/.19)*SaltHarbor::Ease((.659-U)/.194);
}
// Blend a planted lead foot and a following step with the original wall approach.
// Values are in metres from the stone lip. The character capsule still follows
// the original collision sweep in both directions.
// Swing the knee around the existing hip-to-ankle line. Turning about
// world up widens the landing without pitching the tread into the stone.
struct CanalTurn {
    double Pole,Yaw,Sway;
    explicit CanalTurn(double U,bool Rear=false){
        auto Window=[&](double A,double B,double C,double D){
            return SaltHarbor::Ease((U-A)/(B-A))*SaltHarbor::Ease((D-U)/(D-C));
        };
        Pole=66.*Pi/180.*Window(.315,.409,.611,.745);
        Yaw=-24.*Pi/180.*Window(.303,.424,.751,.918);
        Sway=-.076*Window(.307,.439,.751,.918);
        if(Rear){
            // Unload the trailing foot before moving the knee around the
            // outside of the jacket. Leave the tread level during handoff.
            const double Load=Window(.425,.518,.711,.816);
            Pole=-55.*Pi/180.*Load;
            Yaw=18.*Pi/180.*Load;
            Sway+=.12*Load;
        }
    }
    V Apply(V P,V Hip,V Axis,int Part)const {
        V R=P-Hip;
        if(Part!=3){
            R=R*std::cos(Pole)+Cross(Axis,R)*std::sin(Pole)+Axis*(Dot(Axis,R)*(1.-std::cos(Pole)));
        }
        return Hip+V{R.X*std::cos(Yaw)-R.Y*std::sin(Yaw),R.Y*std::cos(Yaw)+R.X*std::sin(Yaw)+Sway,R.Z};
    }
};
inline V FrontTuck(double U){
    // The leading seam gathers towards the zip before the knee opens.
    const double Gather=SaltHarbor::Ease((U-.300)/.050)*SaltHarbor::Ease((.454-U)/.065);
    const double Lift=SaltHarbor::Ease((U-.31)/.07)*SaltHarbor::Ease((.78-U)/.15);
    return V{0.,.032*Gather,.035*Gather+.06*Lift};
}
inline double RearGather(double U){
    return .06*SaltHarbor::Ease((U-.425)/.093)*SaltHarbor::Ease((.816-U)/.105);
}
inline double PanelLift(double Degrees){
    // atan2 wraps at the inverted leg. Both sides there must stay lifted.
    return std::max(SaltHarbor::Ease(Degrees/86.),SaltHarbor::Ease((-Degrees-90.)/54.));
}
struct StepOver
{
    double Pitch,OffsetX,OffsetZ;
    double HipX,HipZ,T,End;
    static double Ramp(double U,double A,double B){return SaltHarbor::Ease((U-A)/(B-A));}
    static double Mix(double A,double B,double F){return A+(B-A)*F;}
    StepOver(double U,double X,double Z,double Lean,double Load,double Landing):
        T(U),End(Landing)
    {
        const double Tilt=VaultLean(U),OldPitch=Lean+Tilt;
        const double Blend=Ramp(T,.285,.361);
        const double Stand=Ramp(T,.82,1.);
        const double Slide=Ramp(T,.575,.805),Finish=Ramp(T,.775,1.);
        // Drive the pelvis forward while the shoulder passes the edge. Keep
        // the trailing shoulder within reach until the front tread is down.
        const double Advance=Mix(-.683,-.429,Ramp(T,.517,.612))
            +(.405+.435*End)*Slide+.565*End*Finish;
        const double Height=-.202+.269*Ramp(T,.33,.515)+.163*Ramp(T,.515,.59)+.37*Ramp(T,.56,.754)
            +.177*Ramp(T,.712,.86)+.129*Stand+.028*Ramp(T,.95,1.);
        Pitch=Mix(OldPitch,25.+26.*Ramp(T,.404,.582)-31.*Ramp(T,.586,.818)-20.*Stand,Blend);
        const double Angle=Pitch*Pi/180.;
        const double OrigX=X-.0149*Lean-HipShift(Lean,Tilt);
        const double OrigZ=Z-.92-.062*Load-PullDepth(T);
        OffsetX=Mix(OrigX,Advance-.906*std::sin(Angle),Blend)-X;
        OffsetZ=Mix(OrigZ,Height-.906*std::cos(Angle),Blend)-Z;
        HipX=X+OffsetX+.906*std::sin(Angle);
        HipZ=Z+OffsetZ+.906*std::cos(Angle);
    }

    double Leg(int Joint,double Original) const
    {
        const bool Lead=Joint==1 || Joint==2 || Joint==9;
        if(!Lead && Joint!=5 && Joint!=6 && Joint!=10)return Original;
        const double Blend=Lead?Ramp(T,.251,.321):Ramp(T,.562,.652);
        // The trailing leg tucks its heel before the ankle solve.
        if(Lead && Blend==0.)return Original;
        const double Raised=Joint==5?113.+Pitch:Joint==6?-156.:46.;
        const double Folded=Lead?Original:Mix(Original,Raised,Ramp(T,.452,.547));
        if(Blend==0.)return Folded;
        const double Swing=Lead?Ramp(T,.751,.911):Ramp(T,.617,.751);
        const double Settle=Ramp(T,.896,.995);
        const double Next=.533*End;
        // Ease the ankle toward the lip over 330 ms, already clearing the
        // metal band while the rear palm carries the load.
        const double Approach=Mix(-.511,-.587,Ramp(T,.28,.353))+.542*Ramp(T,.358,.552);
        const double Ax=Lead?Mix(Approach,End,Swing):Mix(Mix(-.312,Next,Swing),End,Settle);
        const auto Integral=[](double V){
            if(V<=0.)return 0.;
            if(V>=.04)return V-.02;
            return V*V/.08;
        };
        const double Arc=(Integral(T-.257)-Integral(T-.449))/.192;
        const double Rise=Lead?.092*(1.-Ramp(T,.481,.553))-1.351*(1.-Arc):.045*(1.-Swing);
        const double Az=.127+Rise+(Lead?.235:.162)*std::sin(Pi*Swing)
            +(Lead?0.:.132*std::sin(Pi*Settle));
        const double Dx=Ax-HipX,Dz=HipZ-Az;
        const double K=std::acos(std::fmax(-1.,std::fmin(1.,(Dx*Dx+Dz*Dz-.4*.4-.381*.381)/(.8*.381))));
        const double Thigh=(std::atan2(Dx,Dz)+std::atan2(.381*std::sin(K),.4+.381*std::cos(K)))*180./Pi;
        const double Knee=-K*180./Pi;
        double Goal=Joint==1 || Joint==5?Pitch+Thigh:Joint==2 || Joint==6?Knee:-Thigh-Knee;
        return Mix(Folded,Goal,Blend);
    }
};
inline double Angle(int I,double Phase,double Weight,double Run=0.)
{
    if(I==15 || I==16)return 8.+Weight*(9.+5.*std::sin(Phase+(I==15?0.:Pi)-.32));
    if(I==12 || I==13)return Weight*(4.+6.*std::sin(Phase+(I==12?0.:Pi)-.64));
    if(I>=11)return 0.;
    const bool Right=I==10 || (I>=5 && I<=8);
    const double T=Right?Phase+Pi:Phase;
    if(I==3 || I==7) return -(21.+12.*Run)*std::sin(T-.19)*Weight-8.-17.*Run+
        Weight*(2.1*std::sin(2.*T-.7)+(Right?1.7:-1.7));
    if(I==4 || I==8) return 15+Weight*(13-9*std::sin(T-.51)+44*Run);
    const double Swing=Raise(T,Run);
    const double X=Reach(T,Weight,Run);
    const double Drop=.781+Sway(Phase,Weight,Run).Z-(.173+.14*Run)*Weight*Swing;
    const double K=std::acos(std::fmin(1.,std::fmax(-1.,(X*X+Drop*Drop-.4*.4-.381*.381)/(.8*.381))));
    const double Hip=std::atan2(X,Drop)+std::atan2(.381*std::sin(K),.4+.381*std::cos(K));
    if(I==1 || I==5) return Hip*180./Pi;
    if(I==2 || I==6) return -K*180./Pi;
    return (K-Hip)*180./Pi-14.*Weight*Swing;
}
// A small pose search over the procedural walk/run cycles. Keep the
// distance-driven phase on steady ground. During a speed transition compare
// the two ankles and their short-term motion around the expected phase.
inline double MatchStep(double Phase,double Distance,double PreviousRun,double Run,double Weight)
{
    const double Advance=Distance*2.*Pi/Cycle(Weight,Run);
    const double Predicted=Phase+Advance;
    if(Weight<.99 || std::abs(PreviousRun-Run)<.002 || Advance>.88)
        return std::fmod(Predicted,2.*Pi);
    double Best=Predicted,Score=1.e9;
    const double Span=std::fmin(.18,Advance*.42);
    for(int I=-8;I<=8;++I){
        const double Shift=Span*I/8.,Candidate=Predicted+Shift;
        double Cost=.013*Shift*Shift;
        for(double Leg:{0.,Pi}){
            const double From=Phase+Leg,To=Candidate+Leg;
            const bool Down=Raise(From,PreviousRun)<.001;
            const double Prior=Reach(From,1.,PreviousRun);
            const double Offset=Reach(To,1.,Run)-Prior+Distance;
            const double Height=.26*(Raise(To,Run)-Raise(From,PreviousRun));
            const double Velocity=(Reach(To+.09,1.,Run)-Reach(To,1.,Run))-
                (Prior-Reach(From-.09,1.,PreviousRun));
            Cost+=Offset*Offset*(Down?5.:.31)+Height*Height+Velocity*Velocity;
        }
        if(Cost<Score){Score=Cost;Best=Candidate;}
    }
    return std::fmod(Best,2.*Pi);
}
// High tracing, low sampling and a lateral palm wipe have different reach
// and recovery. All angles are relative to the parent joint.
inline double Inspect(int I,int Item,double Seconds){
    const bool Trace=Item==1 || Item==5 || Item==6;
    const bool Wipe=Item==3;
    const double Arc=std::sin(Seconds*(Wipe?12.:6.));
    const double RaiseHand=SaltHarbor::Ease((Seconds-.68)/.55);
    if(I==1 || I==5)return Trace?38.:I==1?92.:74.;
    if(I==2 || I==6)return Trace?-57.:I==2?-116.:-126.;
    if(I==9 || I==10)return Trace?28.:I==9?50.:66.;
    if(I==7)return Trace?76.+18.*RaiseHand:Wipe?51.+8.*Arc:23.+26.*RaiseHand;
    if(I==8)return Trace?32.+5.*Arc:Wipe?43.:28.+39.*RaiseHand;
    if(I==15)return 12.;
    if(I==16)return Wipe?2.:Trace?4.+3.*Arc:6.+27.*RaiseHand;
    if(I==13)return (Wipe?15.:6.)*Arc-12.*RaiseHand;
    if(I==3)return Trace?19.:34.;
    if(I==4)return Trace?34.:56.;
    return 0.;
}
// Hand over hand on the exposed battens, then tuck a knee over the edge.
inline double Mantle(int I,double U)
{
    if(I==15 || I==16)return 22.*SaltHarbor::Ease((U-.37)/.12)*SaltHarbor::Ease((.78-U)/.16);
    if(I>=11)return 0.;
    const bool Right=I==10 || (I>=5 && I<=8);
    double A=Right?U-.105:U;
    auto Bump=[](double X,double At,double Width){
        return SaltHarbor::Ease(1.-std::abs(X-At)/Width);
    };
    double Knee=.78*Bump(A,.15,.17)+.85*Bump(A,.42,.18)+Bump(A,.692,.22);
    if(I==1 || I==5) return 29+74*Knee;
    if(I==2 || I==6) return -41-60*Knee;
    if(I==9 || I==10) return 9-16*Knee;
    // During the pull both hands stay close to the copper rail.
    const double Pull=SaltHarbor::Ease((U-.29)/.54);
    // Unload one shoulder before the trailing hand releases the ledge.
    const double Alternate=Bump(A,.17,.22)*24.+(Right?1.:-1.)*Bump(U,.69,.18)*13.;
    if(I==3 || I==7) return 124-132*Pull-Alternate;
    return 18+50*Bump(U,.53,.23)+Alternate*.41;
}
// The canal lip is vertical and has three projecting battens. Leave the
// boat's mantle and the hand solve untouched. Apply after the lift blend.
inline double CanalLeg(int I,double U,double A)
{
    // Keep both knees low against the projecting plates. Open the knee
    // with the hip so the boot does not swing back during the pull.
    const double Brace=SaltHarbor::Ease((U-.055)/.12)*SaltHarbor::Ease((.59-U)/.15);
    if(I==1 || I==5){
        const double Pull=SaltHarbor::Ease(U/.10)*SaltHarbor::Ease((.68-U)/.14);
        const double Swing=A-24.*Pull*SaltHarbor::Ease((A-29.)/55.);
        return Swing+Brace*(21.+.24*(A-29.)-Swing);
    }
    if(I==2 || I==6)A+=.54*Brace*(-41.-A);
    if(I==2 || I==6 || I==9 || I==10){
        const double Land=SaltHarbor::Ease((U-.69)/.12)*SaltHarbor::Ease((1.-U)/.10);
        return A+(I==2 || I==6?-8.:30.)*Land;
    }
    return A;
}
}
