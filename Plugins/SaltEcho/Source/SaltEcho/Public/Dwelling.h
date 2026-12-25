#pragma once
#include "HarborScene.h"
#include "LostBasin.h"

namespace SaltBasin
{
struct Dwelling
{
    SaltScene::Mesh Ruin,Wheel,Crust,Loom;
    Dwelling(){
        using namespace SaltScene;
        auto P=[](double X,double Y,double Z){return V{X,Y,Floor+Z};};
        auto Rod=[&](V A,V B,double R,int Dye){Ruin.Rod(A,B,R,R,Dye,7);};
        // The last prints of a small hand on the inner face of the jamb.
        for(int I=0;I<5;++I){
            double Y=2.26+I*.024;
            Rod(P(64.526,Y,-8.67),P(64.522,Y+(I-2)*.008,-8.59-.014*std::abs(I-2)),.01,Salt);
        }
        Rod(P(64.53,2.31,-8.73),P(64.53,2.31,-8.665),.048,Salt);
        // Two inlaid rims and a thread through the central hole of the whorl.
        auto Rim=[&](int I,double R){
            return P(69.+std::sin(I*Pi/16.)*R,1.34+std::cos(I*Pi/16.)*R,-9.135);
        };
        for(int I=0;I<32;++I){
            Wheel.Quad(Rim(I,.16),Rim(I+1,.16),Rim(I+1,.033),Rim(I,.033),Sandstone);
            Wheel.Quad(Rim(I,.033),Rim(I+1,.033),Rim(I+1,.16),Rim(I,.16),Sandstone);
            if(I%2==0)Wheel.Rod(Rim(I,.076),Rim(I+1,.123),.007,.008,Salt,5);
            Wheel.Rod(Rim(I,.15),Rim(I+1,.15),.021,.021,Bronze,6);
            Wheel.Rod(Rim(I,.036),Rim(I+1,.036),.012,.012,Patina,6);
        }
        Wheel.Rod(P(69,1.34,-9.14),P(69.26,1.4,-9.11),.009,.006,Light,6);
        for(int I=0;I<28;++I){
            auto Link=[&](int K){
                double T=K/28.;
                return P(69.+.35*T,1.34+.062*std::sin(T*7.1),-9.117+.007*std::sin(T*17.));
            };
            Wheel.Rod(Link(I),Link(I+1),.006,.006,Patina,6);
        }
        // Incised sail and knotted writing. The mineral veil recedes in local Z.
        Ruin.Brick(P(71.9,5.58,-8.74),{1.29,.2,1.09},Basalt);
        for(int J=-1;J<=1;J++)
            Ruin.Brick(P(71.9+.56*J,5.46,-8.75),{.03,.04,.93},Bronze);
        for(int I=0;I<6;I++)for(int K:{-1,1}){
            V A=P(71.9+.32*K,5.451,-9.09+.135*I);
            Rod(A+V{-.134,0,0},A+V{.136,0,.01},.012,Patina);
            Rod(A+V{-.085,0,.02},A+V{.04*K,0,.104},.012,Salt);
            Rod(A+V{.069,0,.012},A+V{.123,0,.07},.01,I%3?Bronze:Light);
        }
        Crust.Brick({0.,0.,.517},{1.28,.061,1.08},Salt);
        for(int I=0;I<94;++I){
            V A{Crust.Random()*1.21-.604,-.034,.03+Crust.Random()*.98};
            Crust.Rod(A,A+V{.03,-.026,-.114*Crust.Random()},.057,.009,I%8?Salt:Granite,5);
        }
        // Wall-mounted warp-weighted loom from the measured foot sockets.
        auto Thread=[&](V A,V B,double R,int Dye){Loom.Rod(A,B,R,R,Dye,6);};
        for(int S:{-1,1}){
            double X=69.+1.37*S;
            Thread(P(X,.92,-9.16),P(X,.38,-6.79),.035,Silk);
        }
        for(double H:{-7.,-7.71,-8.19})
            Thread(P(67.44,.48,H),P(70.56,.48,H),.028,Silk);
        for(int I=0;I<33;++I){
            double X=67.82+I*.0735;
            Thread(P(X,.52,-7.),P(X,.93,-8.62+.06*std::sin(I)),.006,Light);
            if(I%3==1)Loom.Rod(P(X,.93,-8.59),P(X,.93,-8.74),.018,.047,Silk,6);
        }
        for(int I=-3;I<=3;++I)for(int S:{-1,1})for(int K:{-1,1})
            Thread(P(69.+.31*I,.77,-7.5+.22*S),P(69.+.31*I+.15*K,.77,-7.5),.009,Silk);
        for(int S:{-1,1}){
            double X=69.+1.37*S;
            for(int I=0;I<6;++I)
                Thread(P(X-.07,.61,-7.56-I*.054),P(X+.07,.61,-7.56-I*.054),.009,Light);
            Thread(P(X,.92,-9.16),P(X,1.53,-9.16),.026,Silk);
            Thread(P(X,1.53,-9.16),P(X,.52,-7.48),.022,Silk);
        }
        for(int K=0;K<18;++K){
            double H=-7.07-.023*K;
            Thread(P(67.82,.56,H),P(70.17,.56,H),.004,K%6?Light:Silk);
        }
        // Broken voussoirs, curled plaster, salt blooms and a partly buried lintel.
        for(int S:{-1,1})for(int I=0;I<48;++I){
            double X=65.58+Ruin.Random()*8.8;
            V A=P(X,3.65+S*3.706,-9.85+Ruin.Random()*3.8);
            double W=.08+Ruin.Random()*.27;
            if(S>0 && X>66.8 && X<70.3)continue;
            Ruin.Rod(A,A+V{W,-.074*S,-W*.64},.146,.027,I%6?Shale:Granite,5);
            if(I%4==0)Ruin.Rod(A,A+V{.046,-.143*S,-.23},.052,.012,Salt,5);
        }
        for(int S:{-1,1})for(int I=0;I<84;++I){
            const double X=54.9+Ruin.Random()*7.57;
            V A=P(X,CanalCenter+1.58*S,-9.24+.83*Ruin.Random());
            Ruin.Rod(A,A+V{.04,-.08*S,.16*Ruin.Random()},.047,.009,I%5?Salt:Granite,5);
        }
        for(int I=0;I<28;++I){
            double R=.1+Ruin.Random()*.24;
            V A=P(64.28+Ruin.Random()*.26,(I%2?1.14:5.96)+Ruin.Random()*.46,-9.89);
            Ruin.Rod(A,A+V{-.19,.052,R*1.52},R,R*.38,I%5?Granite:Salt,5);
        }
        for(int I=0;I<19;++I){
            V A=P(64.54,1.32+.26*I,-5.36-.08*std::cos(I*.39));
            if(I==3 || I==16)continue;
            Ruin.Rod(A,A+V{-.10,.13,-.78-.28*Ruin.Random()},.195,.14,I%4?Shale:Basalt,6);
        }
    }
};
}
