#pragma once
#include "HarborScene.h"
#include "LostBasin.h"
#include "FerryMark.h"

// All elevations below are measured from the original overlook, in metres.
namespace SaltBasin
{
inline void Quarter(SaltScene::Mesh& M,SaltScene::Mesh& Entry,SaltScene::Mesh& Door,bool Basket=false)
{
    using namespace SaltScene;
    M.Seed=3261;
    auto P=[](double X,double Y,double Z){return V{X,Y,Floor+Z};};
    auto B=[&](double X,double Y,double Z,double W,double D,double H,int Tone,bool Solid=false){
        M.Brick(P(X,Y,Z),{W,D,H},Tone,Solid,.77+.23*M.Random());
    };
    auto Bar=[&](V A,V C,double R,int Tone){M.Rod(A,C,R,R,Tone,7);};
    auto SaltEdge=[&](double X,double Y,double Z,double L){
        for(int I=0;I<int(21*L);I++){
            double W=M.Random();
            V A=P(X+M.Random()*.08,Y+M.Random()*L,Z);
            M.Rod(A,A+V{-.02,0,-.05-W*W*.31},.027+W*.045,.006,Salt,5);
        }
    };
    auto Urn=[&](double X,double Y,double Z,double K){
        double Profile[]={.16,.33,.38,.34,.15,.16,.21};
        double Heights[]={0,.13,.38,.52,.69,.77,.8};
        for(int I=0;I<6;I++)M.Rod(P(X,Y,Z+K*Heights[I]),P(X,Y,Z+K*Heights[I+1]),
            K*Profile[I],K*Profile[I+1],I==3?Patina:(I==5?Bronze:Sandstone),12);
        B(X,Y,Z+.803*K,.19*K,.19*K,.01,Ink);
    };
    const double Y0=3.65;
    // The bronze parapet sinks when the last district answers.
    Entry.Brick(P(33.59,Y0,.54),{.78,3.14,1.08},Patina);
    for(int I=-5;I<=5;I++)Entry.Brick(P(33.18,Y0+.27*I,.54),{.08,.07,.93},I==0?Light:Bronze);
    for(int S:{-1,1}){
        B(33.6,Y0+S*1.69,1.06,.66,.32,2.12,Shale,true);
        B(33.6,Y0+S*1.69,2.17,.85,.56,.15,Bronze);
        B(33.6,Y0+S*1.69,2.30,.34,.32,.14,Light);
    }
    for(int I=0;I<39;I++){
        double X=34.24+.48*I,Z=-.28*(I+1);
        B(X,Y0,Z-.54,.48,3.74,1.08,Shale,true);
        B(X-.192,Y0,Z+.006,.086,3.31,.015,I%6?Granite:Patina);
        for(int S:{-1,1}){
            double Y=Y0+S*1.74;
            B(X,Y,Z+.27,.48,.29,1.46,Basalt,true);
            double Cut=.12+.18*M.Random();
            if(I%7!=3)B(X,Y,Z+.87,.475,.41,Cut,Shale);
            if(I%6==0){
                B(X,Y,Z+1.14,.46,.45,.71,Shale);
                B(X,Y,Z+1.52,.52,.52,.071,Light);
            }
            for(int J=0;J<3;J++){
                V A=P(X-.18+M.Random()*.29,Y-S*(.21+.26*M.Random()),Z);
                M.Rod(A,A+V{.04,.02,.04+M.Random()*.14},.14,.052,J==1?Salt:Granite,5);
            }
        }
        if(I%6==3)Bar(P(X,Y0,Z-20.),P(X,Y0,Z-.9),1.05,Basalt);
    }
    auto Slab=[&](double A,double C,double Top,double Width){
        B((A+C)*.5,Y0,Top-.64,C-A,Width,1.28,Shale,true);
    };
    Slab(52.72,54.45,-10.92,3.74);
    // A deep vertical wall catches the player, even beneath the projecting lip.
    B(58.725,Y0,-11.26,8.55,3.74,4.,Shale,true);
    for(int I=0;I<3;I++){
        B(54.40,Y0,-9.35-.28*I,.12,2.94,.105,I?Bronze:Salt);
        B(54.325,Y0,-9.35-.28*I,.06,.45,.054,Light);
    }
    for(int S:{-1,1}){
        B(57.86,Y0+1.74*S,-10.25,10.28,.29,4.05,Basalt,true);
        for(int I=0;I<8;I++){
            const double X=53.16+1.32*I;
            if(I==2 || I==5)continue;
            B(X,Y0+1.74*S,-8.21,.54,.47,.62,Patina);
            B(X,Y0+1.74*S,-7.88,.57,.52,.07,Bronze);
        }
    }
    for(int I=0;I<4;I++) Slab(63.+I*.5,63.5+I*.5,-9.51-I*.25,3.74);
    Slab(65.,75.,-10.26,8.);
    for(int I=0;I<4;I++) Slab(75.+I*.5,75.5+I*.5,-10.01+I*.25,4.);
    Slab(77.,87.,-9.26,10.);
    // Flooded home. Offset the roof ribs so the lamp finds the old door jamb.
    for(int S:{-1,1}){
        B(64.,Y0+1.74*S,-10.,2.,.29,3.3,Shale,true);
        B(76.,Y0+1.9*S,-9.88,2.,.35,3.74,Shale,true);
        if(S<0)B(70.,Y0-3.91,-8.72,10.,.38,6.,Shale,true);
        else{
            B(66.14,Y0+3.91,-8.72,2.28,.38,6.,Shale,true);
            B(72.61,Y0+3.91,-8.72,4.78,.38,6.,Shale,true);
        }
        B(82.,Y0+S*4.91,-7.22,10.,.44,6.51,Shale,true);
        for(double X:{65.,75.,77.,86.6}){
            double W=X<76.?2.53:3.53;
            B(X,Y0+S*(1.32+W*.5),-8.3,.54,W,6.55,Shale,true);
            B(X-.28,Y0+S*1.36,-8.38,.26,.24,5.74,Rope);
            B(X-.34,Y0+S*1.36,-6.58,.32,.32,.18,Bronze);
        }
        for(int I=0;I<5;I++){
            double X=65.88+2.*I;
            if(S<0 || I!=1)B(X,Y0+S*3.65,-8.1,.26,.4,4.33,Rope);
            if(S<0 || I!=1)B(X,Y0+S*3.65,-7.3,.28,.45,.13,Bronze);
            B(X+12.,Y0+S*4.43,-6.58,.48,.78,5.51,Patina);
        }
    }
    for(double X:{65.,75.,77.,86.6}){
        B(X,Y0,-5.53,.65,3.01,2.11,Shale,true);
        B(X-.39,Y0,-6.56,.14,3.37,.24,Rope);
        SaltEdge(X-.48,Y0-1.63,-6.61,3.2);
    }
    for(int I=0;I<11;I++){
        if(I!=3 && I!=4)B(65.4+I*.92,Y0,-5.55,.89,8.16,.33,Rope,true);
        if(I%2==0)B(65.4+I*.92,Y0,-5.86,.16,8.27,.28,Basalt);
    }
    // Stone bed, stacked ceramics, table and the tally of a growing child.
    B(69.,.82,-9.79,3.75,1.57,.97,Rope,true);
    B(69.,.82,-9.25,3.94,1.66,.14,Rope);
    SaltEdge(67.01,.12,-9.24,1.42);
    for(int J=0;J<36;J++){
        double X=67.12+M.Random()*3.72;
        V C=P(X,1.59,-9.20);
        M.Rod(C,C+V{-.04,.07,-.12-.36*M.Random()},.057,.007,Salt,6);
    }
    for(int I=0;I<6;I++){
        const auto Mark=M.Faces.size();
        Urn(67.71+.54*I,.62,-9.18,.42+.51*M.Random());
        if(Basket && I<2) M.Faces.resize(Mark); // consume the original random sequence
    }
    B(71.9,6.22,-9.76,2.75,1.62,1.04,Rope,true);
    Urn(71.9,6.24,-9.24,1.53);
    for(int I=0;I<9;I++){
        B(64.56,2.32,-9.52+I*.09,.027,.09+.11*M.Random(),.021,Salt);
        B(73.22,1.48,-9.87+.27*I,.48,.48,.26,I%2?Bronze:Rope);
    }
    // Customs counter. The last tally carries a different colour and no closing bar.
    B(81.,1.2,-8.74,4.51,1.87,1.1,Rope,true);
    B(81.,1.2,-8.14,4.68,2.08,.16,Bronze);
    B(81.,1.2,-8.055,4.41,1.97,.05,Ink);
    for(int I=0;I<5;I++){
        double X=79.34+.82*I;
        B(X,1.18,-8.01,.72,1.22,.073,I==4?Patina:Bronze);
        for(int J=0;J<5;J++)B(X-.22+.11*J,1.3,-7.965,.025,.31+.39*M.Random(),.018,I==4?Light:Ink);
        for(int J=0;J<=I;J++)B(X-.24+.11*J,.76,-7.966,.05,.085,.022,Salt);
        B(X,-.68,-7.48,.67,.28,2.64,Rope);
        for(int J=0;J<14;J++)B(X,-.46,-8.81+J*.189,.57,.35,.151,M.Random()>.23?Patina:Bronze);
    }
    // Collapsed canopy. The timber grid still holds a few roof boards.
    for(int I=0;I<5;I++){
        B(78.+I*1.83,Y0,-4.58,.26,9.79,.32,Rope,true);
        B(78.+I*1.83,Y0,-4.76,.28,.69,.089,Bronze);
    }
    for(int S:{-1,1})for(int J=0;J<6;J++){
        double Width=1.51+1.08*M.Random();
        B(78.+1.5*J,Y0+S*(4.89-Width*.5),-4.35,1.44,Width,.22,Rope);
    }
    for(int I=0;I<4;I++){
        const double X=78.41+I*1.55;
        Bar(P(X,1.,-4.63),P(X,1.,-5.31),.024,Bronze);
        M.Rod(P(X,1.,-5.34),P(X,1.,-5.62),.18,.26,Patina,8);
        M.Rod(P(X,1.,-5.62),P(X,1.,-5.69),.17,.13,Light,9);
    }
    // A copper lock and the gate leading to berth five.
    B(85.36,5.79,-8.12,1.04,1.77,2.33,Basalt,true);
    M.Ring(P(84.78,5.55,-7.77),.68,.086,false,Bronze);
    SaltHarbor::Prow([&](double A,double D,double C,double E){
        Bar(P(84.67,5.55+A*.43,-7.77+D*.43),P(84.67,5.55+C*.43,-7.77+E*.43),.024,Light);
    });
    Door.Brick(P(86.58,Y0,-7.89),{.42,2.79,2.91},Patina);
    for(int I=-5;I<=5;I++)Door.Brick(P(86.33,Y0+.231*I,-7.88),{.16,.058,2.75},Bronze);
    Door.Ring(P(86.24,Y0,-7.85),.83,.069,false,Bronze);
    for(int I=0;I<11;I++){
        double X=87.25+I*.5,Z=-9.02+I*.24;
        Slab(X-.25,X+.25,Z,3.84);
        for(int S:{-1,1}){
            B(X,Y0+S*1.79,Z+.38,.5,.28,1.6,Basalt,true);
            B(X,Y0+S*1.79,Z+1.21,.49,.28,.05,Light);
        }
    }
    Slab(92.5,96.,-6.62,6.);
    B(95.86,Y0,-6.04,.32,6.,1.37,Patina,true);
    for(int S:{-1,1}){
        if(S<0)B(94.25,Y0-2.86,-6.04,3.5,.31,1.37,Shale,true);
        else{
            // Open sightline under the bronze rail. Keep a continuous capsule stop.
            B(94.25,6.51,-6.52,3.5,.33,.37,Shale);
            B(94.25,6.51,-6.31,3.5,.34,.063,Bronze);
            M.Blocks.push_back({P(94.25,6.51,-6.04),{3.5,.31,1.37}});
            Bar(P(92.55,6.51,-5.45),P(95.84,6.51,-5.45),.035,Patina);
            for(double X:{92.98,95.18}){
                M.Rod(P(X,6.51,-6.33),P(X,6.51,-5.39),.142,.109,Patina,12);
                for(int I=0;I<5;++I)
                    B(X,6.374,-6.12+.088*I,.115,.035,.03,I==4?Light:Bronze);
            }
        }
        B(92.57,Y0+S*2.34,-6.04,.21,1.31,1.37,Shale,true);
    }
    for(int S:{-1,1}){
        for(int I=0;I<4;I++){
            double Y=Y0+S*2.44;
            B(65.27,Y,-6.67-.46*I,1.01,1.35-.25*I,.28,Patina);
        }
        B(64.77,Y0+S*2.91,-8.01,.5,.48,4.78,Shale);
        B(64.74,Y0+S*2.91,-6.58,.74,.68,.23,Bronze);
        B(64.48,Y0+S*2.91,-7.19,.12,.19,.36,Light);
        SaltEdge(64.44,Y0+S*2.91-.25,-6.71,.54);
    }
    // A capsized market skiff moored in the flooded lane.
    for(int J=-12;J<=12;J++){
        const double T=J/12.,W=.22+1.19*(1.-T*T),X=70.+T*5.,Z=-10.4+T*T*.76;
        for(int S:{-1,1}){
            V A=P(X,-4.,Z),C=P(X,-4.+S*W,Z+1.21+.49*S);
            Bar(A,C,.09,Rope);
            if(J==-12)continue;
            double U=(J-1)/12.;
            for(int K=0;K<4;K++){
                if(J>2 && J<7 && K==3)continue;
                double H=.37+.19*K;
                Bar(A+(C-A)*H,P(X-5./12.,-4.+S*(.22+1.19*(1.-U*U))*H,
                    -10.4+U*U*.76+(1.21+.49*S)*H),.126,K==3?Bronze:Rope);
            }
        }
    }
    Bar(P(70.,-4.,-10.),P(72.,-6.,-3.),.124,Rope);
    // Salt-crusted ferrymen hold the remains of a broken gallery.
    for(int S:{-1,1}){
        double X=S>0?51.:59.,Y=S>0?11.:-7.5;
        V Base=P(X,Y,-9.7);
        M.Rod(Base-V{0,0,16.},Base,2.54,2.14,Shale,9);
        auto Shaft=[&](double Z,double H,double W,double D,int Skin){
            M.Rod(Base+V{0,0,Z},Base+V{0,0,Z+H},W,D,Skin,11);
        };
        Shaft(0,6.4,2.09,1.21,Granite);Shaft(6.4,3.42,1.2,2.29,Patina);
        Shaft(9.82,.54,2.39,1.38,Bronze);Shaft(10.36,1.83,.92,1.24,Granite);
        Shaft(12.19,.62,1.63,.81,Patina);
        for(int I:{-1,1}){
            V Hand=Base+V{-1.91,I*.68,7.44};
            Bar(Base+V{0,I*1.78,9.4},Base+V{-.71,I*2.17,6.33},.58,Granite);
            Bar(Base+V{-.71,I*2.17,6.33},Hand,.48,Patina);
            B(X-1.05,Y+I*.48,1.95,.38,.44,.11,Bronze);
        }
        Bar(Base+V{-1.93,0,0},Base+V{-1.93,0,9.1},.119,Bronze);
        for(int J=0;J<113;J++){
            double A=M.Random()*Pi*2.;
            V D{std::cos(A),std::sin(A),0};
            V C=Base+D*2.18+V{0,0,9.84};
            M.Rod(C,C+D*.09-V{0,0,.33+1.43*M.Random()},.126,.007,Salt,6);
        }
    }
    for(int S:{-1,1}){
        for(int I=0;I<8;I++){
            double X=38.+I*4.,Y=S*(20.+I*.74);
            if(I==4 || I==5)continue;
            B(X,Y,6.8-I*.36,4.12,3.8,1.17,Shale);
            for(int K=0;K<5;K++){
                V A=P(X+K*.63-1.81,Y-S*2.,6.89-I*.36);
                M.Rod(A,A+V{.21,.13,-.4-M.Random()*2.},.26,.09,Granite,5);
            }
            if(I%3==0)Bar(P(X,Y,-22.),P(X,Y,6.6-I*.36),1.12,Basalt);
        }
    }
}
}
