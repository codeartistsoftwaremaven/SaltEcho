// Old sea wall. X faces inland. Y runs along the wharf, Z is metres above the lake bed.
#pragma once
#include "HarborScene.h"
#include <algorithm>
namespace SaltMasonry
{
using namespace SaltScene;
enum Function { Moor, Wing, Pier, Axle, Buttress, Shoulder };
struct Span { Function Purpose; double X,Y,H,W; bool Sample; };
#include "PortLayout.inl"

// Planar cut across a chipped corner, plus separate cap and bed bevels.
// Every ashlar has one stone map. Only large uncut infill receives mortar.
inline void Stone(Mesh& M,V O,V S,double Value=1.)
{
    const double D=std::min(.025+.036*M.Random(),std::min({S.X,S.Y,S.Z})*.16);
    const double Chip=std::min(.15,D*(1.46+1.32*M.Random()));
    auto Point=[&](int I,int K){
        double T=(K==0 || K==3)?D:0.;
        const double A=S.X*.5-T,B=S.Y*.5-T;
        double C=std::min(Chip,std::min(A,B)*.56);
        const double Z=(K<2?-1.:1.)*(S.Z*.5-D+T);
        V Ring[]={{-A+C,-B,Z},{A-C,-B,Z},{A,-B+C,Z},{A,B-C,Z},
                  {A-C,B,Z},{-A+C,B,Z},{-A,B-C,Z},{-A,-B+C,Z}};
        return O+Ring[I%8];
    };
    for(int I=0;I<8;I++){
        for(int K=0;K<3;K++)
            M.Quad(Point(I,K),Point(I+1,K),Point(I+1,K+1),Point(I,K+1),Sandstone,Value*(K==1?1.:.81));
        M.Tri(O+V{0,0,S.Z*.5},Point(I,3),Point(I+1,3),Sandstone,Value);
        M.Tri(O-V{0,0,S.Z*.5},Point(I+1,0),Point(I,0),Sandstone,Value*.69);
    }
}
#include "QuayWear.inl"
inline void Efflorescence(Mesh& M,double X,double Y,double Half)
{
    for(int I=0;I<21;++I){
        const double P=Y+(M.Random()*1.92-.96)*Half;
        double H=.057+.62*std::pow(M.Random(),3.);
        M.Rod({X,P,Tide-.103},{X-.032,P,Tide-.103-H},.029+.049*M.Random(),.009,Salt,5);
    }
}
inline void Mooring(Mesh& M,V Center,double R,double Back,bool Large)
{
    const double Y=Center.Y,Z=Center.Z+R;
    const double X=Center.X+(Large?.56:.38);
    const double W=Large?1.76:1.28;
    if(!Large && Back>X+.18)Stone(M,{(X+Back)*.5,Y,Z-.13},{Back-X,W*1.19,W*1.33},.78);
    M.Brick({X,Y,Z-.13},{.18,W,W*1.17},Patina,false,.74);
    M.Rod({Back,Y,Z},{Center.X-.19,Y,Z},R*.252,R*.216,Bronze,16);
    M.Rod({Center.X-.18,Y,Z},{Center.X-.27,Y,Z},R*.237,R*.21,Patina,16);
    // Leave the short worn underside exposed, mute the oxidised flanks.
    const auto Start=M.Faces.size();
    M.Ring(Center,R,R*.148,true,Patina);
    for(auto I=Start;I<M.Faces.size();I++)
        if(M.Faces[I].Tone==Patina)M.Faces[I].Shade*=Large?.61:.84;
    if(!Large){
        for(double Side:{-1.,1.}){
            const V P={Back-.15,Y+W*.23*Side,Z-.68*W};
            M.Rod(P,P+V{-.048,.026*Side,-1.23-.21*Side},.047,.006,Patina,6);
        }
    }
    for(int Sign:{-1,1}){
        for(double T:{-.43,.36}){
            const double P=Y+.38*Sign*W;
            M.Rod({X,P,Z+T*W},{X-.159,P,Z+T*W},.093,.072,Bronze,8);
        }
        for(int J=0;J<5;J++){
            double P=Y+(.23+.037*J)*Sign*W;
            double H=.13+M.Random()*.89;
            M.Rod({X+.033,P,Z-.71*W},{X+.034,P,Z-.71*W-H},.031,.006,Patina,5);
        }
    }
}
inline void Marker(Mesh& M,const Span& A)
{
    const double X=A.X,Y=A.Y,H=A.H;
    const bool Whole=A.W>0;
    const double R=Whole?1.62:1.08;
    Stone(M,{X,Y,.33},{2.14*R,2.52*R,.66},.62);
    Stone(M,{X,Y,.818},{1.98*R,2.34*R,.32},.87);
    const int N=std::max(1,int(std::round((H-.98)/Course)));
    const double Unit=(H-.98)/N;
    for(int I=0;I<N;I++){
        const double Z=.98+Unit*(I+.5);
        const double L=.81*R+.04*(N-I)/N;
        const bool Broken=!Whole && I==N-1;
        Stone(M,{X,Y,Z},{2.*L,2.*R,Unit-.014},.74+.24*M.Random());
        if(Broken)continue;
        for(double S:{-1.,1.}){
            for(double T:{-1.,1.})
                Stone(M,{X+L*S,Y+T*.848*R,Z},{.214,.39,Unit-.018},.81);
        }
    }
    if(!Whole){
        Stone(M,{X+.24,Y-.31,H+.108},{.91,.8,.238},.65);
        M.Brick({X-.26,Y+.38,H+.015},{.51,.35,.03},Basalt);
        M.Rod({X-.28,Y+.37,H},{X-.24,Y+.37,H+.32},.107,.081,Patina,9);
        return;
    }
    for(int I=0;I<2;++I)
        Stone(M,{X,Y,H-.51+I*.407},{3.04+.11*I,3.55+.16*I,.392},I?.76:.58);
    for(int I=0;I<3;++I){
        const double Dh=.21+M.Random()*.32;
        Stone(M,{X,Y+(I-1)*1.11,H+.093+Dh*.5},{2.87,1.097,Dh},.86);
    }
    Mooring(M,{X-1.94,Y,8.91},1.2,X-1.19,false);
    M.Brick({X+1.36,Y,10.11},{.121,.857,.782},Patina);
    for(double P:{-.29,.29})M.Rod({X+1.36,Y+P,10.11},{X+1.49,Y+P,10.11},.082,.076,Bronze);
    Efflorescence(M,X-1.345,Y,1.59);
    for(int I=0;I<5;I++){
        double Groove=7.53-I*.127;
        M.Rod({X-1.34,Y-.09,Groove},{X-1.37,Y+.09,Groove+.053},.022,.013,Basalt,6);
    }
}

// Reuse the broken parapet profile on the upper courses only. Its back is
// buried in the cliff. The salt datum, walkable surfaces and portal stay free.
inline void Coping(Mesh& M,double X,double Begin,double End,double H)
{
    #include "FortCoping.inl"
    const int Count=std::max(1,int(std::round((End-Begin)/(Course*11.))));
    const double Width=(End-Begin)/Count;
    for(int N=0;N<Count;++N){
        const double R=std::sin(4.2*(Begin+N));
        const double High=H+1.24+.68*R;
        const double Height=6.96+.87*R;
        auto At=[&](int I){
            const auto& P=Rubble[I];
            const double U=P[0]/65535.,V0=P[1]/65535.,T=P[2]/65535.;
            return V{X-.72+V0*2.43,Begin+Width*(N+1.-U),High-(1.-T)*Height+.31*R*(U-.5)};
        };
        for(const auto& F:Facets)
            M.Tri(At(F[0]),At(F[1]),At(F[2]),Sandstone,.79+.11*R);
    }
}
// First breach between the two surviving engaged piers. Build one stepped
// profile through the backing block AND the mortar bed. Keep the original
// player hull below it. All dimensions are measured from the same bed datum.
constexpr double LeftPier=-34.,RightPier=-22.;
inline void Breach(Mesh& M,const Span& A)
{
    const double X=A.X,H=A.W;
    auto Bed=[&](double Start,double Finish,double Top){
        const double Mid=(Start+Finish)*.5;
        M.Brick({X+4.8,Mid,Top*.5},{9.6,Finish-Start,Top},Sandstone,false,.87);
        M.Brick({X-.06,Mid,Top*.5},{.15,Finish-Start-.01,Top},Shale,false,.86);
    };
    Bed(A.Y,LeftPier,H);
    Bed(RightPier,A.H,H);
    Coping(M,X,A.Y,LeftPier,H);
    Coping(M,X,RightPier,A.H,H);
    const double Lost[]={.54,2.11,1.67,5.24,6.36,6.2,5.18,3.69,1.38,.96};
    const auto Fracture=M.Faces.size();
    const double Cap=.5*Course;
    for(int J=0;J<10;++J){
        const double Start=LeftPier+Course*J,Width=std::min(Course,RightPier-Start);
        const double Y=Start+.5*Width;
        const double Z=H-Course*Lost[J];
        Bed(Start,Start+Width,Z);
        // Two exposed wythes, chipped end faces and occasional tie stones.
        for(int I=0;I<4;++I){
            const double L=I==3?1.78:.68+.33*M.Random();
            Stone(M,{X+L*.5-.28,Y,Z-(I+.5)*Cap},{L,Width-.023,Cap-.025},I==2?.48:.65+.24*M.Random());
        }
        for(int I=0;I<5;++I){
            double Rise=Cap*(.48+.51*M.Random());
            Stone(M,{X+.82+1.91*I,Y,Z+Rise*.5},{1.88,Width-.04,Rise},.58+.32*M.Random());
        }
        if(J==3 || J==6 || J==8){
            M.Rod({X+.22,Y,Z+.25},{X-.38,Y+.13,Z+1.1},.068,.043,Patina,7);
            M.Rod({X-.38,Y+.13,Z+1.1},{X-.61,Y+.19,Z+1.16},.043,.025,Patina,7);
        }
    }
    // Continuous fault shear through both wythes. Shape by world position
    // so adjacent blocks keep their bearing and the buried part remains flush.
    auto Shear=[&](V P){
        double T=SaltHarbor::Ease((P.Z-16.)/4.);
        double L=.26*std::sin(2.07*P.Y+.31*P.X)+.173*std::cos(P.Y*4.7+P.X);
        return P+V{T*(L-.24),.18*T*std::sin(P.Z+P.X),T*L};
    };
    for(auto J=Fracture;J<M.Faces.size();++J){
        auto& F=M.Faces[J];F.A=Shear(F.A);F.B=Shear(F.B);F.C=Shear(F.C);
    }
    // Two torn headers are still wedged under the coping.
    for(int J:{2,7}){
        const double Y=LeftPier+Course*(J+.53),Z=H-Course*Lost[J];
        const auto Start=M.Faces.size();
        Stone(M,{X-.42,Y,Z-.39},{2.5,1.41,.74},.81);
        auto Tip=[&](V P){P.Z+=(P.X-X)*.29;P.Y+=(P.X-X)*.17;return P;};
        for(auto I=Start;I<M.Faces.size();++I){
            auto& F=M.Faces[I];F.A=Tip(F.A);F.B=Tip(F.B);F.C=Tip(F.C);
        }
    }
    // Fragments lie at the shoulders of the opening, away from the mooring.
    for(double Y:{LeftPier+1.05,RightPier-1.32}){
        Stone(M,{X-.66,Y,.32},{.94,Course-.024,Cap},.73);
        for(int K=0;K<4;K++){
            double Size=1.-.162*K;
            double Side=Y< -28.?1.:-1.;
            Stone(M,{X-.71,Y+Side*(K*.19-.23),.54+.43*K},{1.18*Size,2.11*Size,.55*Size},.68);
        }
        for(int I=0;I<32;++I){
            double Ht=.08+.19*M.Random();
            Stone(M,{X-1.14-M.Random()*.62,Y+1.8*M.Random()-.9,Ht*.5},
                {.31*M.Random()+.09,.36*M.Random()+.13,Ht},.61+.27*M.Random());
        }
    }
}
// The fitted foot projects 35.25 cm into the camera channel. These boxes
// never enter the walker sweep or the rendered mesh.
inline void FootGuards(Mesh& Site)
{
    Mesh Shell;
    for(const auto& S:Layout)if(S.Purpose==Wing && S.Y!=26.){
        Shell.Brick({S.X-.17625,(S.Y+S.H)*.5,1.48},{.3525,S.H-S.Y,2.96},Sandstone);
    }
    for(const auto& F:Shell.Faces)if(CameraFace(F)) Site.RetiredCamera.push_back(F);
}
inline void Facing(Mesh& M,const Span& A,bool Sample)
{
    const double X=A.X,Y=Sample?A.H-6.4:A.Y,End=A.H;
    const double Bottom=A.Y==26.?18.:0.;
    const double H=A.W;
    const bool Broken=!Sample && Y==-46.;
    if(Broken)Breach(M,A);
    else if(!Sample && H-Bottom>12.)Coping(M,X,Y,End,H);
    // Rear bed is flush against the existing retaining wall. Large rectangular
    // panels receive scanned mortar, the foot and coping are individual stones.
    if(!Broken)M.Brick({X-.06,(Y+End)*.5,(H+Bottom)*.5},{.15,End-Y-.03,H-Bottom},Shale,false,.86);
    for(double Z:{Bottom+.48,Bottom+1.46,Bottom+2.45,H-.43}){
        double Start=Y;
        while(Start<End-.01){
            double Length=Course*((Start==Y && Z>Bottom+1 && Z<Bottom+2)?1.:2.);
            if(Start+Length+.51>End)Length=End-Start;
            if(Broken && Z>H-1. && Start<RightPier && Start+Length>LeftPier){
                if(Start<LeftPier)Length=LeftPier-Start;
                else {Start=RightPier; continue;}
            }
            Stone(M,{X-.167,Start+Length*.5,Z},{.371,Length-.018,Z>H-1.?.82:.965},.69+.29*M.Random());
            Start+=Length;
        }
    }
    if(Bottom<1.){
        for(double P=Y;P<End-.015;P+=Course*2){
            double L=std::min(Course*2,End-P);
            Stone(M,{X-.22,P+L*.5,Tide},{.518,L-.014,.69},.74);
            Efflorescence(M,X-.477,P+L*.5,L*.49);
        }
    }
}
inline void Bearing(Mesh& M,const Span& A)
{
    const double X=A.X,Y=A.Y,H=A.H,W=A.W;
    const int N=int(H/(Course*1.45));
    const double D=H/N;
    for(int I=0;I<N;I++){
        const double Z=(I+.5)*D;
        double L=(I==0||I==N-1)?.42:.205;
        Stone(M,{X-L*.43,Y,Z},{L*1.22,W,D-.022},.75+.21*M.Random());
        if(I>0 && I<N-1)
            for(double S:{-1.,1.})
                M.Brick({X-L*1.035,Y+S*W*.258,Z},{.026,.064,D-.095},Basalt,false,.68);
    }
}
#include "WharfTrades.inl"
#include "QuayGallery.inl"
#include "HighQuay.inl"
#include "CityTerraces.inl"
inline void Dress(Mesh& M,bool Sample)
{
    M.Seed=GrainSeed;
    if(!Sample){PortTown(M);UpperLanding(M);Catchment(M);}
    for(const Span& S:Layout){
        if(Sample && !S.Sample)continue;
        switch(S.Purpose){
        case Moor:Marker(M,S);break;
        case Wing:Facing(M,S,Sample);break;
        case Pier:Bearing(M,S);break;
        case Axle:{
            // The anchor cannot float between a front plate and its masonry.
            double X=S.X+.56,Back=65.18;
            for(int K=0;K<5;K++)
                Stone(M,{(X+Back)*.5,S.Y,8.22+1.36*K},{Back-X,3.49,1.349},.66+.18*M.Random());
            Mooring(M,{S.X,S.Y,S.H},S.W,Back,true);
            Efflorescence(M,X,S.Y,1.64);
            break;
        }
        case Shoulder:case Buttress:break; // structural stones remapped in RuinDetail
        }
    }
}
}
