#pragma once
#include "HarborScene.h"
#include "LostBasin.h"
#include "FerryMark.h"
#include "SunkenStreet.h"
#include <algorithm>

// Build the cavern in local metres below the old dock. The street extends
// along the near bank. Separate mesh sections carry the travelling lights.
namespace SaltBasin
{
struct Vault
{
    SaltScene::Mesh Stone, Lamps[Districts], Tide, Float, Dial;
    SaltScene::Mesh Street,Entry,Door;
    void Build(bool Basket=false)
    {
        using namespace SaltScene;
        auto& M=Stone;
        Quarter(Street,Entry,Door,Basket);
        M.Seed=55319;
        auto Rand=[&](){return M.Random();};
        auto Block=[&](double X,double Y,double Z,double W,double D,double H,int Tone,bool Solid=false,double Bright=1.){
            M.Brick({X,Y,Floor+Z},{W,D,H},Tone,Solid,Bright);
        };
        auto Bar=[&](Mesh& G,V A,V B,double W,int Tone){
            V D{0,0,Floor};G.Rod(A+D,B+D,W,W,Tone,6,false);
        };
        // Lift landing, throat and basalt promontory. Split the lip into
        // real parapet colliders so a sprint can't clear the precipice.
        Block(13.,0.,-2.,42.,12.,4.,Basalt,true);
        Block(-7.,0.,3.,2.,12.,6.,Shale,true);
        Block(5.,0.,4.95,27.,12.,1.5,Shale,true);
        Block(25.,0.,-27.,17.9,12.,49.9,Shale);
        Block(33.6,-1.96,.56,.8,8.08,1.12,Basalt,true);
        Block(33.54,-1.96,1.136,.92,8.08,.06,Patina);
        Block(33.6,5.61,.56,.8,.78,1.12,Basalt,true);
        Block(33.,0.,1.38,.31,3.4,.56,Patina,true);
        for(int S:{-1,1}){
            Block(-1.,S*3.75,2.4,14.,3.,5.,Shale,true);
            Block(10.,S*2.94,2.32,8.,4.64,5.3,Basalt,true);
            Block(16.,S*3.72,3.8,4.,4.95,8.,Shale,true);
            Block(25.,S*5.81,.69,18.,.66,1.38,Shale,true);
            for(int J=0;J<7;J++){
                const double X=18.+J*2.44;
                Block(X,S*5.65,1.09,.57,.85,2.18,Basalt,true);
                Block(X,S*5.65,1.96,.63,.88,.109,Bronze);
                M.Brick({X,S*5.65,Floor+2.22},{.32,.44,.076},Light);
            }
            // Uneven bands in the mouth of the cleft.
            for(int J=0;J<13;J++){
                double H=J*.347;
                double Offset=Rand()*.14;
                Block(15.9,S*(1.61+Offset),H,.01+4.*(.8+.2*Rand()),.56,.318,J%4?Shale:Granite);
                Block(2.,S*(2.52+Offset),H,7.75,.64,.329,J%3?Shale:Basalt);
            }
            for(int J=0;J<9;J++){
                double X=6.47+J*.89;
                Block(X,S*.662,1.81,.84,.101,1.66,J%3?Basalt:Shale);
                // Eroded tally of rising water, cut horizontally into the wall.
                for(int K=0;K<3;++K){
                    double Z=1.04+K*.18;
                    Bar(M,{X-.22,S*.598,Z},{X+.22,S*.598,Z},.012,K==2?Salt:Bronze);
                }
                auto Rune=[&](double A,double B,double C,double D,int Tone){
                    Bar(M,{X+.32*A,S*.59,1.97+.41*B},{X+.32*C,S*.59,1.97+.41*D},.016,Tone);
                };
                if(J%4==1) SaltHarbor::Prow([&](double A,double B,double C,double D){Rune(A,B,C,D,Patina);});
                else{
                    Rune(-.89,.7,.7,.7,Bronze);Rune(-.48,.7,.12,-.26,Patina);
                    Rune(.12,-.26,.12,-.9,Bronze);
                    Rune(.12,-.26,.76,.37,J%3?Salt:Patina);
                    for(int N=0;N<J%3+1;N++) Rune(-.77,-.12-N*.22,-.48,-.12-N*.22,Bronze);
                }
            }
            // Descending faces of the cliff, and suspended guide chains.
            for(int I=0;I<22;I++){
                double X=32.+Rand()*2.,Y=S*Rand()*6.;
                if(Y>0. && X>30.)continue;
                V A{X,Y,Floor-63.};
                double Radius=.7+Rand()*1.31;
                M.Rod(A,{X,Y,Floor-1.-Rand()*2.},Radius*1.6,Radius,Shale,7);
            }
        }
        for(int J=0;J<48;J++){
            double X=-4.+J*.77;
            Block(X,0.,.002,.032,J<24?1.1:10.9,.009,Ink);
            if(J%3==0) Block(X,0.,.012,.115,.24,.023,Patina);
        }
        // Four graduated recesses. The third has a mineral crust. The
        // pointer physically travels with the water, independently of power.
        for(int I=0;I<4;I++){
            double Y=(I-1.5)*.64;
            Block(32.816,Y,1.416,.072,.52,.405,Basalt);
            Block(32.771,Y,1.56,.042,.5,.04,I==Target?Salt:Patina);
            for(int K=0;K<=I;++K)Block(32.77,Y+(K-I*.5)*.072,1.377,.024,.037,.169,Bronze);
        }
        Float.Brick({32.71,-.96,Floor+1.63},{.093,.23,.092},Light);
        // Thin broken caustics. Preserve the old random sequence for the skyline.
        auto Ripple=[&](double X,double Y,double W,double Thick,int Tone){
            const double Z=Floor-21.883+.012*std::sin(X*4.);
            V A{X,Y,Z},C{X+.064*std::sin(Y*1.8+X),Y+W,Z};
            V Mid=(A+C)*.5+V{.026*std::cos(Y*7.),0.,.002};
            Tide.Quad(A,Mid+V{Thick,0,0},C,Mid-V{Thick,0,0},Tone,.66);
        };
        for(int I=0;I<1190;I++){
            double X=38.+Rand()*108.,Y=(Rand()-.5)*111.;
            double W=.32+Rand()*3.2;
            Ripple(X,Y,W*.67,.012+.015*std::abs(std::sin(X)),Foam);
        }
        // Shallow, uneven specular surface beneath the transparent water.
        auto Wave=[](int I,int J){
            const double X=49.+I*.16,Y=-1.+J*.31;
            const double Z=.009*std::sin(9.*X+2.4*Y)+.009*std::cos(3.1*X-3.*Y)
                +.007*std::cos(14.*X+1.7*Y+.75*std::sin(2.5*Y));
            return V{X,Y,Floor-21.976+Z};
        };
        for(int I=0;I<185;I++)for(int J=0;J<32;J++){
            Tide.Quad(Wave(I,J),Wave(I+1,J),Wave(I+1,J+1),Wave(I,J+1),Ink);
            if((I*7+J*31)%9==0)Ripple(49.+I*.16,-1.+J*.31,.16+.19*std::sin(I*.24+J),.009,Foam);
        }
        for(int S:{-1,1}){
            for(int J=0;J<3;++J){
                double Y=S*(7.+J*.39);
                for(int N=0;N<80;++N)Ripple(38.+N*1.13,Y+.32*std::sin(N*.41),.29,.026,Silk);
            }
            for(int I=0;I<6;I++){
                double X=38.+I*4.52,Y=S*(10.+I*3.27);
                M.Rod({X,Y,Floor-49.},{X+2.,Y,Floor-2.+I*4.7},3.6,1.22,Granite,7);
                for(int K=0;K<4;K++){
                    double H=Floor-5.+I*4.7-K*1.1;
                    M.Rod({X+2.,Y,H},{X+2.,Y,H+.28},1.62,1.71,K==1?Bronze:Shale,7);
                }
            }
        }
        // Secondary reflected streaks concentrate under the regulator.
        for(int I=0;I<83;I++){
            const double U=I/82.,X=55.+U*47.;
            const double Y=std::sin(I*3.2)*1.2;
            for(int S:{-1,1}){
                const double R=Y+S*(.35+std::abs(std::cos(I*.24))*5.8);
                if(X>77. || R<0.)Ripple(X,R,.37+1.39*U,.041,I%8?Foam:Silk);
            }
        }
        // Four intake lines fall towards the lower basin.
        Block(96.,0.,-62.,207.,222.,6.,Basalt);
        Block(-9.,0.,3.,6.,240.,164.,Shale);
        for(int I=-14;I<=14;I++){
            if(std::abs(I)<2)continue;
            double R=3.+2.*Rand();
            M.Rod({-4.,I*7.,Floor-65.},{-1.+Rand()*8.,I*7.,Floor+76.},R,R*1.29,Granite,7);
        }
        Tide.Brick({107.,0.,Floor-22.},{183.,218.,.16},Lake);
        for(int S:{-1,1}){
            Block(108.,S*109.,1.,200.,9.,162.,Basalt);
            for(int I=0;I<42;I++){
                double X=15.+Rand()*176.,Y=S*(76.+Rand()*30.);
                double Radius=4.+Rand()*13.,H=8.+Rand()*64.;
                M.Rod({X,Y,Floor-53.},{X+3.,Y,Floor+H},Radius*1.21,Radius*.73,I%4?Shale:Granite,7);
            }
        }
        Block(196.,0.,2.,8.,220.,160.,Basalt);
        Block(101.,0.,77.,207.,242.,8.,Basalt);
        for(int I=0;I<165;++I){
            double X=26.+Rand()*161.,Y=(Rand()-.5)*195.,H=Rand()*36.;
            double R=2.+Rand()*15.;
            M.Rod({X,Y,Floor+74.},{X-4.,Y,Floor+68.-H},R,R*.11,Granite,6);
        }
        // Jagged basalt returns break up the square mouth of the tunnel.
        for(int S:{-1,1})for(int I=0;I<13;I++){
            double Z=I*.49;
            double R=.16+.15*std::abs(std::sin(3.8*I));
            V A{18.02,S*1.62,Floor+Z};
            M.Rod(A,A+V{.21,.038*S,.68},R*1.42,R,Shale,6);
            M.Rod(A+V{.05,.46*S,.12},A+V{.1,.54*S,.74},R*1.93,R*1.6,Basalt,6);
        }
        // A terraced basin of lock houses. Narrow setbacks carry bands of
        // windows. Courtyards get taller as they climb the chamber walls.
        for(int Row=0;Row<8;++Row)for(int I=-6;I<=6;++I){
            const double X=49.+Row*16.4+(Rand()-.5)*6.;
            const double Y=I*13.1+(Rand()-.5)*4.;
            const double A=std::abs(Y);
            if((Row<3 && (A<15. || A>53.)) || (A<26. && Row>=3 && Row<=4)) continue;
            const bool Lost=(I<0 && Row<2) || (I==3 && Row==2);
            const double Tilt=Lost?.19:((Row+I)%5==1?-.09:0.);
            const size_t First=M.Faces.size();
            double H=(Lost?-16.:-13.)+Row*2.75+A*.24+Rand()*14.;
            if(A<18.)H-=12.;
            if(Row==0)H-=7.;
            double D=6.+Rand()*4.4;
            int Zone=std::min(7,Row+int(I%3==0));
            auto& Fire=Lamps[Zone];
            Block(X,Y,(H-56.)*.5,D,D,H+56.,(I+Row)%3?Basalt:Granite);
            const size_t StartLights=Fire.Faces.size();
            const int Tiers=Lost?2:2+int(Rand()*4.);
            for(int K=0;K<Tiers;K++){
                const int Surface=(K+I)%2?Shale:Basalt;
                Block(X,Y,H+1.76,D,D,3.52,Surface);
                Block(X,Y,H+.16,D+1.35,D+1.35,.32,Basalt);
                Block(X,Y,H+.36,D+.98,D+.98,.07,Patina);
                for(int S:{-1,1}){
                    Block(X-D*.5,Y+S*D*.43,H+1.84,.64,.56,3.3,Granite);
                    Block(X-D*.5-.17,Y+S*D*.43,H+.71,.4,.33,.11,Bronze);
                }
                for(int Window=-2;Window<=2;Window++){
                    double B=D*Window*.155;
                    // Weathered shutters interrupt consecutive floors in broad patches.
                    if(!Lost && Rand()>.25 && (I*17+Row*5+K*7+Window*Window)%11>2){
                        Fire.Brick({X-D*.5-.03,Y+B,Floor+H+1.62},{.061,D*.066,1.31},Light);
                        Fire.Brick({X+B,Y+(Y>0?-1:1)*(D*.5+.03),Floor+H+1.59},{D*.051,.0601,1.21},Silk);
                    }
                }
                if(!Lost && K%2==0 && (I+Row)%3==1)Fire.Brick({X-D*.5-.07,Y,Floor+H+3.21},{.16,D*.84,.09},Silk);
                H+=3.43;
                D*=.891;
            }
            Block(X,Y,H,D+1.4,D+1.4,.55,Basalt);
            Block(X,Y,H+.42,D+.6,D+.6,.29,Bronze);
            double Needle=2.+Rand()*6.;
            const int Kind=(Row*13+I+6)%4;
            if(Lost){
                for(int K=0;K<12;K++){
                    double W=Rand()*4.;
                    Block(X+Rand()*D-D*.5,Y+Rand()*D-D*.5,H+W*.5,.77,1.2,W,Granite);
                }
            }else if(Kind==0){
                M.Rod({X,Y,Floor+H+.43},{X,Y,Floor+H+Needle*.59},D*.59,.66,Patina,8);
                Bar(M,{X,Y,H},{X,Y,H+Needle},.17,Bronze);
            }else if(Kind==1){
                for(int J=0;J<3;J++){
                    const double Span=D*(1.18-.24*J);
                    Block(X,Y,H+.54+J*1.04,Span,Span,.42,J==1?Patina:Shale);
                    Block(X,Y,H+1.+J*1.04,Span*.66,Span*.66,.63,Basalt);
                }
                Needle=3.61;
            }else{
                const double W=D*.76,Rise=Kind==2?1.7:2.62;
                for(int S:{-1,1}){
                    for(int J=-6;J<6;J++){
                        auto Roof=[&](double K,double U){
                            double Vx=K/6.;
                            return V{X+S*U*W,Y+Vx*W,Floor+H+.6+Rise*(1.-U)*(1.-U)+.63*U*std::pow(Vx,4.)};
                        };
                        for(int K=0;K<4;K++){
                            double InnerEave=K*.25,B=InnerEave+.25;
                            auto P=Roof(J,InnerEave),Q=Roof(J,B),R=Roof(J+1,B),T=Roof(J+1,InnerEave);
                            if(S>0)M.Quad(P,Q,R,T,Patina);else M.Quad(P,T,R,Q,Patina);
                        }
                        M.Rod(Roof(J,1.),Roof(J+1,1.),.098,.11,Bronze,6,false);
                        if(J%2==0)M.Rod(Roof(J,.27),Roof(J,.95),.061,.063,Basalt,5,false);
                    }
                }
                M.Rod({X,Y-W,Floor+H+.6+Rise},{X,Y+W,Floor+H+.6+Rise},.21,.21,Bronze,7);
                Needle=.68+Rise;
            }
            if(!Lost)Fire.Rod({X,Y,Floor+H+Needle},{X,Y,Floor+H+Needle+1.17},.29,.19,Silk,6);
            auto List=[&](Mesh& Part,size_t Begin){
                auto Lean=[&](V& Pt){Pt.Y+=Tilt*(Pt.Z-Floor+9.);};
                for(size_t F=Begin;F<Part.Faces.size();++F){
                    Face& T=Part.Faces[F];Lean(T.A);Lean(T.B);Lean(T.C);
                }
            };
            if(Tilt!=0.){List(M,First);List(Fire,StartLights);}
        }
        // Aqueducts span the void. Each arch is assembled as radial stones.
        for(int L=0;L<3;L++){
            const double X=60.+L*38.,Z=-10.+L*4.5;
            for(int J=-4;J<=4;J++){
                double Y=J*20.;
                if(J==0 && L<=1)continue;
                Block(X,Y,Z-26.,4.43,3.6,52.,Basalt);
                for(int K=0;K<4;K++)Block(X,Y,Z-4.-K*8.,5.16,4.44,.66,K%2?Patina:Shale);
                Block(X,Y,Z+.55,5.,20.1,1.29,Shale);
                Lamps[L*3].Brick({X-2.57,Y,Floor+Z+.6},{.18,19.51,.19},Light);
                if(J==4 || (L==1 && J==-1))continue;
                auto Arch=[&](int Index,double Radius,double Off){
                    double A=Index*Pi/16.;
                    return V{X+Off,Y+10.+Radius*std::cos(A),Floor+Z-9.+Radius*std::sin(A)};
                };
                for(int K=0;K<16;K++){
                    V A=Arch(K,8.2,-2.),B=Arch(K+1,8.2,-2.);
                    M.Quad(A,Arch(K,10.,-2.),Arch(K+1,10.,-2.),B,K%3?Granite:Shale);
                    M.Quad(A,B,Arch(K+1,8.2,2.),Arch(K,8.2,2.),Basalt);
                }
            }
        }
        // The suspended regulator is framed by a pair of canted pylons.
        const V Centre{103.,0.,Floor+8.};
        for(int S:{-1,1}){
            double Y=26.*S;
            for(int I=0;I<17;I++){
                const double Z=I*5.3-51.;
                const double W=11.2-I*.25;
                Block(104.,Y,Z,W*1.47,W,5.31,I%4?Granite:Basalt);
                Block(104.,Y,Z+2.31,W*1.47+.76,W+.76,.39,Patina);
                Lamps[7].Brick({103.-W*.736,Y,Floor+Z},{.11,.33,4.81},Light);
            }
            for(int K=-1;K<2;K++)
                Bar(M,{103.+K*2.,Y,34.},{101.+K,13.*S,23.},.22,Bronze);
            for(int J=0;J<6;J++){
                double W=12.-1.18*J;
                Block(103.,Y,37.+J*.75,W,W,.74,J%2?Basalt:Patina);
            }
            Block(103.,Y,44.,1.53,1.53,7.66,Bronze);
        }
        M.Ring(Centre,19.,1.38,false,Patina);
        M.Ring(Centre,16.86,.44,false,Bronze);
        M.Ring(Centre,9.41,.57,false,Bronze);
        M.Ring(Centre,4.12,.3,false,Patina);
        for(int I=0;I<5;++I){
            double Angle=2.*Pi*I/5.;
            V Spoke{0.,std::sin(Angle),std::cos(Angle)};
            V Axis=Centre+V{-1.18,0.,0.};
            Lamps[8].Rod(Axis+Spoke*9.46,Axis+Spoke*14.31,.47,.18,Bronze,8);
            Lamps[8].Rod(Axis+Spoke*13.22,Axis+Spoke*13.53,.42,.45,Silk,8);
        }
        Lamps[8].Ring(Centre+V{-1.4,0,0},19.,.19,false,Light);
        Lamps[8].Ring(Centre+V{-.66,0,0},9.41,.19,false,Silk);
        for(int I=0;I<96;I++){
            double A=Pi*I/48.;
            V D{0.,std::sin(A),std::cos(A)};
            M.Rod(Centre+D*16.82,Centre+D*(I%6?18.51:21.3),.29,.235,I%6?Bronze:Patina,7);
            if(I%6==0)M.Rod(Centre+D*9.41,Centre+D*16.88,.21,.25,Bronze,7);
            V Hub=Centre+V{-1.62,0,0};
            Dial.Rod(Hub+D*14.7,Hub+D*(I%4?15.5:16.44),.094,.11,Light,6);
        }
        SaltHarbor::Prow([&](double A,double B,double C,double D){
            Bar(Lamps[8],{101.,A*6.2,8.+B*6.2},{101.,C*6.2,8.+D*6.2},.184,Light);
        });
    }
};
}
