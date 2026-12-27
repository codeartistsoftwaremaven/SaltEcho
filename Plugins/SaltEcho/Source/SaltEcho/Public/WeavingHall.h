#pragma once
#include "HarborScene.h"
#include "LostBasin.h"

namespace SaltBasin
{
// The unfinished selvedge at the loom and the cloth on the ferry share
// a weave. The two offset diamonds are different sizes even at low LOD.
inline void Selvedge(SaltScene::Mesh& M,SaltScene::V Origin,double Width,double Height,bool Torn)
{
    using namespace SaltScene;
    auto P=[&](double U,double Vt){
        const double Rag=Torn?.065*std::sin(U*18.)+.11*std::pow(U,5.):.025*std::cos(8.*U);
        return Origin+V{(U-.5)*Width,.04*std::sin(29.*U+1.6*Vt)+.095*Vt*Vt,
            -Height*Vt+Rag*Vt*Vt};
    };
    constexpr int NX=52,NY=28;
    for(int I=0;I<NX;++I)for(int K=0;K<NY;++K){
        const double U=I/double(NX),Vt=K/double(NY),A=U+1./NX,B=Vt+1./NY;
        if(Torn && K>23 && (I==4 || I==37 || I==36))continue;
        const int J=std::min(I,NX-1-I);
        int Dye=J==1 || K==1 || K==25?Silk:J==3 || K==3 || K==23?Light:Hull;
        if(J>=5 && K==5 && I%4<2)Dye=Silk;
        const double D=std::abs(I-18.)+std::abs(K-13.)*1.56;
        const double E=std::abs(I-36.)+std::abs(K-13.)*1.36;
        if((D>=8. && D<10.) || (E>=4. && E<6.))Dye=Light;
        if(D<3.6 || E<2.2)Dye=Silk;
        if(Torn && I%2==0 && K%2==0){
            const auto Offset=V{0,-.005,0};
            M.Rod(P(U,Vt)+Offset,P(U,B)+Offset,.0025,.0025,Ink,3,false);
        }
        M.Quad(P(U,Vt),P(U,B),P(A,B),P(A,Vt),Dye);
        M.Quad(P(U,Vt),P(A,Vt),P(A,B),P(U,B),Dye);
    }
    // One shared row on the loom and the boat. The ninth weft turns
    // back halfway across its motif. Nothing in the cloth identifies a family.
    for(int I=0;I<9;++I){
        const double X=.14+.09*I;
        auto Thread=[&](double U,double Vt){return P(U,Vt)+V{0.,-.032,0.};};
        const V Points[]={Thread(X-.032,.762),Thread(X,.724),Thread(X+.032,.762),
                          Thread(X,.800),Thread(X-.032,.762)};
        for(int J=0;J<(I==8?2:4);++J)
            M.Rod(Points[J],Points[J+1],.008,.008,Silk,6);
    }
    for(int I=0;I<NX;++I){
        auto A=P((I+.5)/NX,1.);
        M.Rod(A,A+V{.017*std::sin(I),0.,-.04-M.Random()*(Torn?.34:.085)},.009,.005,I%4?Hull:Silk,4);
    }
}
struct WeavingHall
{
    SaltScene::Mesh Stone,Textile,Transmission,Shuttle,Pennant,Drive,Repair,Reed,Motes;
    // Two picks per turn. The reed strikes when the shuttle reaches a box.
    static double Beat(double T){return std::pow(std::cos(T*SaltScene::Pi),12);}
    static double Turn(double T){return T*SaltScene::Pi;}
    static SaltScene::V Centre(){return {64.37,11.56,Floor-8.08};}
    static double Stroke(double T){return 1.68*std::cos(T*SaltScene::Pi);}
    struct Chip { SaltScene::V Centre, Span; };
    std::vector<Chip> Rubble;
    WeavingHall(bool Scans=false){
        using namespace SaltScene;
        auto P=[](double X,double Y,double Z){return V{X,Y,Floor+Z};};
        auto B=[&](double X,double Y,double Z,double W,double D,double H,int Tone,bool Solid=false){
            Stone.Brick(P(X,Y,Z),{W,D,H},Tone,Solid,.73+.27*Stone.Random());
        };
        auto Beam=[&](V A,V C,double R,int Tone){Stone.Rod(A,C,R,R,Tone,9);};
        // A sill stays below the character's step height. One narrow passage
        // connects the two surveys, with no triggers or forced camera cuts.
        B(68.75,8.29,-10.64,3.18,1.98,1.12,Shale,true);
        B(68.75,13.94,-10.52,12.4,10.72,1.24,Shale,true);
        B(68.75,18.73,-6.13,12.4,.76,8.73,Shale,true);
        B(68.75,13.26,-1.74,12.8,11.7,.64,Basalt,true);
        for(int S:{-1,1}){
            B(68.75+S*6.04,13.14,-6.22,.62,11.84,8.85,Shale,true);
            B(68.75+S*3.78,8.08,-6.35,4.66,.87,8.2,Shale,true);
            B(68.75+S*1.43,7.27,-8.26,.22,.6,4.,Patina,true);
            for(int J=0;J<8;J++)B(68.75+S*1.38,6.96,-9.24+J*.31,.19,.08,.06,J%3?Bronze:Light);
            for(int I=0;I<4;++I){
                double X=68.75+S*5.58,Y=9.1+I*2.79;
                B(X,Y,-6.3,.48,.63,8.,Basalt,true);
                B(X,Y,-4.12,1.03,.91,.52,Bronze);
                B(X,Y,-8.9,.7,.82,.36,Patina);
                Beam(P(X,Y,-4.11),P(X-1.91*S,Y,-2.41),.19,Rope);
                if(S>0)B(68.75,Y,-2.47,11.2,.42,.47,Rope);
                for(int K=0;K<18;++K){
                    const V A=P(X-S*Stone.Random(),Y+.36*Stone.Random(),-4.25);
                    Stone.Rod(A,A+V{0,.02,-.16-.91*Stone.Random()},.072,.005,Salt,5);
                }
            }
            for(int I=0;I<36;++I){
                double X=68.75+S*(4.32+Stone.Random());
                auto ChipAt=[&](double A,double Y,double Z,double W,double D,double H,int Tone){
                    if(Scans){
                        Rubble.push_back({P(A,Y,Z),{W,D,H}});
                        Stone.Random(); // match B's tint draw without emitting a second rock
                    }else B(A,Y,Z,W,D,H,Tone);
                };
                ChipAt(X,9.05+8.7*Stone.Random(),-9.88,.12+.41*Stone.Random(),.24,.08+.25*Stone.Random(),I%4?Shale:Salt);
            }
            B(68.75+S*2.57,16.76,-6.51,.61,1.,6.92,Rope,true);
            for(double H:{-9.48,-8.91,-5.81,-3.59,-3.21})
                B(68.75+S*2.57,16.76,H,.71,1.09,.163,Bronze);
            // Hanging counterweights and the remains of an overhead belt.
            for(int I=0;I<5;++I){
                const double X=68.75+S*(3.21+.33*I);
                double H=-5.8-.45*I-.82*Stone.Random();
                if(I==2 && S<0)H+=2.6;
                Beam(P(X,16.99,-3.3),P(X,16.99,H),.018,Bronze);
                Stone.Rod(P(X,16.99,H),P(X,16.99,H-.42),.09,.14,Patina,9);
                B(X,16.99,H-.32,.23,.22,.04,Light);
            }
        }
        B(68.75,7.92,-4.13,3.12,1.3,4.43,Shale,true);
        for(int I=0;I<18;++I)B(68.75+.11*std::sin(I*.72),5.13+.52*I,I<5?-9.984:I<7?-10.04:-9.883,.05,.34,.016,Light);
        // The pool to the left is still stained blue. Its twin has dried out.
        for(int I=0;I<2;++I){
            double X=73.04,Y=11.48+2.66*I,H=-9.06-I*.21;
            B(X,Y,H-.56,2.12,2.19,1.05,Basalt,true);
            for(int S:{-1,1}){
                B(X+S*.99,Y,H,.16,2.21,.27,Patina);
                B(X,Y+.99*S,H,1.9,.18,.27,Bronze);
            }
            B(X,Y,H-.029,1.83,1.79,.03,I?Ink:Hull);
            for(int J=0;J<105;++J){
                const double Angle=Stone.Random()*2.*Pi,Radius=.69+.18*Stone.Random();
                const V A=P(X+Radius*std::cos(Angle),Y+Radius*std::sin(Angle),H-.012);
                double R=.021+.049*Stone.Random();
                Stone.Rod(A,A+V{.01,.021,Stone.Random()*.045},R,.51*R,J%9?Patina:Salt,6);
            }
            for(int J=0;J<7;++J){
                const V A=P(X-.18+.09*J,Y-.74,H+.16);
                Beam(A,A+V{-.8,.16,-.08},.026,Hull);
                Beam(A+V{-.8,.16,-.08},A+V{-.97,.19,-.42},.021,Silk);
            }
        }
        // Ruptured drive. The disconnected sector is reconstructed by Q.
        // Recess the pedestal behind the teeth. The old rectangular
        // footing buried the bottom third of the wheel in both inserts.
        B(63.64,11.56,-9.15,.91,2.85,1.52,Basalt,true);
        B(63.87,11.56,-8.48,.46,.74,.88,Patina);
        B(63.89,11.56,-8.18,.52,.89,.11,Bronze);
        B(64.04,11.56,-9.84,1.43,3.45,.11,Shale);
        for(int S:{-1,1}){
            Beam(P(63.98,11.56+1.2*S,-9.68),P(63.98,11.56,-8.1),.11,Bronze);
            B(64.06,11.56+1.4*S,-9.68,.45,.35,.31,Patina);
        }
        Stone.Blocks.push_back({P(64.28,11.56,-7.75),{1.11,2.9,3.51}});
        const V Hub=Centre();
        auto Rim=[&](V A,V C,double R,int Tone){Drive.Rod(A,C,R,R,Tone,9);};
        auto Radial=[&](int I,double R){double A=I*Pi/24.;return Hub+V{0,R*std::cos(A),R*std::sin(A)};};
        Beam(Hub-V{1.32,0,0},Hub+V{.41,0,0},.28,Bronze);
        Beam(Hub+V{.414,0,0},Hub+V{.448,0,0},.19,Patina);
        Beam(Hub+V{.448,0,0},Hub+V{.469,0,0},.086,Bronze);
        for(int I=0;I<48;++I){
            const V O{.106,0,0};
            if(I>=2 && I<=11)continue;
            Rim(Radial(I,1.25)+O,Radial(I+1,1.25)+O,.023,Bronze);
            Rim(Radial(I,.53)+O,Radial(I+1,.53)+O,.055,Patina);
            if(I%3==0)Rim(Radial(I,1.34)+O,Radial(I,1.34)+O*1.64,.036,Bronze);
        }
        for(int I=0;I<48;++I){
            const bool Gap=I>=2 && I<=11;
            auto& Wheel=Gap?Repair:Drive;
            Wheel.Rod(Radial(I,1.34),Radial(I+1,1.34),.132,.132,Gap?Silk:Patina,8);
            if(I%2==0)Wheel.Rod(Radial(I,1.4),Radial(I,1.58),.078,.073,Gap?Light:Bronze,6);
            if(I%6==0)Wheel.Rod(Hub,Radial(I,1.34),.069,.08,Gap?Light:Bronze,8);
        }
        for(int I=0;I<5;++I)B(65.1+.23*I,12.73+.21*std::sin(I),-9.78,.14,.31,.21,Bronze);
        // Loom, a broken diagonal belt, warp weights and unfinished textile.
        B(68.75,16.92,-9.48,7.83,1.81,.91,Basalt,true);
        B(68.75,17.34,-7.12,10.83,1.79,5.56,Shale,true);
        for(double Z:{-3.42,-5.1,-6.9,-8.78}){
            Beam(P(65.65,16.49,Z),P(71.85,16.49,Z),.174,Rope);
            for(int I:{-1,1})Beam(P(68.75+I*2.86,16.49,Z),P(68.75+I*3.11,16.49,Z),.215,Bronze);
        }
        // A fixed bronze spindle couples the rising belt to the warp beam.
        Beam(P(65.51,16.25,-3.44),P(66.43,16.25,-3.44),.157,Patina);
        for(int J=0;J<3;++J){
            double X=65.58+.19*J;
            Beam(P(X,16.25,-3.44),P(X+.05,16.25,-3.44),.278,Bronze);
        }
        Beam(P(64.37,12.01,-6.86),P(65.6,15.44,-4.47),.081,Rope);
        Beam(P(65.6,15.44,-4.47),P(65.51,15.67,-5.32),.068,Rope);
        for(int I=0;I<58;++I){
            double X=66.59+I*.076;
            V A=P(X,16.37,-3.42);
            Beam(A,P(X,16.18,-6.79),.008,I%5?Salt:Bronze);
            if(I%2==0)Transmission.Rod(A,P(X,16.14,-6.77),.012,.012,I%3?Light:Silk,5);
        }
        for(int I=0;I<12;++I){
            double X=64.29+.016*I;
            Transmission.Rod(P(X,12.04,-6.8),P(65.67+.025*I,16.27,-3.44),.011,.011,I%4?Light:Silk,5);
        }
        // Copper beater and individual dents move together across the warp.
        for(double H:{-6.21,-6.38})
            Reed.Rod(P(66.39,16.01,H),P(71.11,16.01,H),.029,.029,Silk,7);
        for(int I=0;I<49;++I){
            double X=66.62+I*.089;
            Reed.Rod(P(X,16.01,-6.21),P(X,16.01,-6.38),.008,.008,Light,4);
        }
        // Small broken rings of salt on the wet floor below the dye trough.
        for(int J=0;J<7;++J){
            V CentreWet=P(70.95+1.26*Stone.Random(),10.11+4.71*Stone.Random(),-9.888+.001*J);
            auto Edge=[&](int I){
                double A=Pi*I/14.,R=.29+.067*std::sin(5.*A+J)+.046*std::cos(7.*A);
                return CentreWet+V{R*std::cos(A),1.53*R*std::sin(A),0.};
            };
            for(int I=0;I<28;++I){
                Stone.Tri(CentreWet,Edge(I),Edge(I+1),Lake);
                if(Stone.Random()<.47)Beam(Edge(I),Edge(I+1),.009,Salt);
            }
        }
        // Thin nested translucent shells catch the skylight in the dust.
        // End each shaft just above the floor, well behind the survey camera.
        for(int Side:{-1,1}){
            const double X=Side==1?71.83:66.22;
            for(int J=0;J<3;++J){
                B(X,14.93+.12*J,-2.13,.79,.049,.06,Light);
                Motes.Rod(P(X,15.05,-2.16),P(X-1.24,13.56,-9.87),
                          .13+.094*J,.59+.31*J,Foam,18,false);
            }
        }
        // Dust in the two shafts, far enough from the evidence to leave it readable.
        for(int I=0;I<214;++I){
            double Fall=5.57*Motes.Random();
            V A=P((I%2?66.2:71.8)+Motes.Random()*1.57-.76-.18*Fall,
                  13.69+2.16*Motes.Random()-.24*Fall,-2.87-Fall);
            double W=.003+.008*Motes.Random();
            Motes.Rod(A,A+V{0.,0.,W*2.},W,.002,Silk,3,false);
        }
        Selvedge(Textile,P(68.75,16.12,-6.78),4.18,1.81,true);
        Selvedge(Pennant,P(90.18,15.31,-7.16),1.76,1.53,false);
        for(int S:{-1,1}){
            V A=P(68.75,15.96,-6.57);
            Shuttle.Rod(A,A+V{S*.47,0,0},.086,.01,Silk,9);
            Transmission.Rod(A,A+V{S*2.23,0.,0.},.017,.017,Light,6);
        }
    }
};
}
