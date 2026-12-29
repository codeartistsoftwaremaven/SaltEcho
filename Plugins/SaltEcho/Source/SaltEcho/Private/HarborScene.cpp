#include "HarborScene.h"
#include "PortKit.h"
#include "FerryMark.h"
#include "BowSurvey.h"
namespace SaltScene
{
void Mesh::BuildHarbor(Mesh* Port,bool Sample,bool GuardFoot)
{
    if(Port)SaltMasonry::Dress(*Port,Sample);
    if(Port && !Sample && GuardFoot)SaltMasonry::FootGuards(*this);
    #include "Spall.inl"
    auto Box=[&](double X,double Y,double Z,double W,double D,double H,int M)
    {
        const double Shade=.86+.14*Random();
        if(Port && !Sample && X==70.5 && Y==-28.){
            // Keep the original collision shell. Breach owns the replacement bed.
            const auto Start=Faces.size();
            Brick({X,Y,Z},{W,D,H},M,true,Shade);
            Reface(Start,nullptr);
            return;
        }
        if(Z==H*.5 && H>=8 && (X<=-47 || std::abs(Y)>=45 || X==116 || (X>=76 && X<=79 && H>=26)))
            Fault({X,Y,Z},{W,D,H},M);
        else Brick({X,Y,Z},{W,D,H},M,true,Shade);
        // Keep the infill behind the dial. The central standing seam and
        // lower bronze leaves project 72 cm beyond its visible front.
        if(X==71.2 && Y==0. && W==8.2){
            Blocks.back().Center.X=70.84;
            Blocks.back().Size.X=8.92;
        }
    };
    #include "HarborLayout.inl"
    #include "Cliffs.inl"
    // Each berth has a unique Y. Retire both parts only where Dress built an axle.
    auto RefaceAxle=[&](double Y,std::size_t Start){
        if(!Port)return;
        for(const auto& S:SaltMasonry::Layout)
            if(S.Purpose==SaltMasonry::Axle && S.Y==Y && (!Sample || S.Sample)){
                Reface(Start,Port);
                return;
            }
    };
    for (double Y : {-26.,-14.,14.})
    {
        const auto Mount=Faces.size();
        double X=Y==-26.?63.76:62.42;
        Rod({X+.71,Y,11.57},{X-.13,Y,11.57},.37,.31,Bronze,14);
        Ring({X,Y,10},1.51,.223,true,Patina);
        RefaceAxle(Y,Mount);
        for (int I=0;I<51;++I)
        {
            double H=.08+.61*Random();
            const double TraceOffset=Random();
            const double TraceWidth=Random();
            const double TraceShade=Random();
            Brick({64.977,Y+TraceOffset*4.6-2.3,8.45+H*.5},{.083,.06+TraceWidth*.15,H},Salt,false,.72+.26*TraceShade);
        }
    }
    // Coursed stone, salt efflorescence and the corbelled gate's bronze sun.
    for (int Side : {-1,1})
    {
        for (int I=0; I<16; ++I)
        {
            double Y=Side*(.38+.72*(I%12)), H=2+1.26*I;
            Brick({67.00,Y,H},{.21,.083,1.85},Bronze);
            Brick({67.00,Y+.25*Side,H+.88},{.21,.56,.094},Bronze);
        }
        const auto Veneer=Faces.size();
        for (int I=0;I<12;++I)
        {
            double Y=Side*(10.5+I*1.28);
            Brick({65.47,Y,27.84},{.64,.58,1.21},Shale);
            for (int J=0;J<7;++J)
                Brick({65.62,Y,1.48+3.84*J},{.19,1.26,2.93},Sandstone,false,.64+.33*Random());
        }
        if(Port && !Sample)Reface(Veneer,Port);
    }
    for (double R : {2.75,3.1,3.72}) Ring({66.61,0,12.92},R,.107,false,Bronze);
    for (int I=0;I<48;++I)
    {
        double A=I*Pi/24;
        V O{66.61,0,12.92}, D{0,std::cos(A),std::sin(A)};
        Rod(O+D*3.14,O+D*(I%4?3.52:4.3),.041,.061,Bronze,6);
    }
    for (int I=0;I<185;++I)
    {
        double H=.06+.71*Random(), Y=-44.+87.*Random();
        if (Y>26 && Y<36) continue;
        const double SaltWidth=Random();
        const double SaltShade=Random();
        Brick({std::abs(Y)<10?65.82:64.99,Y,7.74-H*.5},{.084,.05+SaltWidth*.31,H},Salt,false,.56+.31*SaltShade);
    }
    // A recessed roof turns the last quay into a cavern. Leave a light well.
    Box(82,31,19.6,14,30,3,Basalt);
    Box(105,31,19.6,12,30,3,Basalt);
    for (int S : {-1,1})
    {
        Box(94,31+S*10,20,10,10,3,Shale);
        for (int I=0; I<8; ++I)
        {
            double X=77+I*4.46;
            Brick({X,31+S*13.8,11.75},{1.35,2.45,12.6},Basalt);
            Brick({X,31+S*12.7,17.1},{1.94,5.46,1.9},Shale);
        }
    }
    Bell(SaltHarbor::Outer); Bell(SaltHarbor::Inner);
    Blocks.push_back({{98.9,31,.545},{5.96,5.96,1.09}});
    auto Disc=[&](double Z,double H,double R,double T,int M)
    { Rod({98.9,31,Z},{98.9,31,Z+H},R,T,M,80); };
    Disc(0,.94,2.89,2.67,Patina); Disc(.91,.15,2.98,3.,Bronze);
    Disc(1.06,.03,2.88,2.88,Basalt);
    for (int I=-6;I<=6;++I) for (int S : {-1,1})
    {
        const double X=I*.328, Y=S*(1.44+.21*std::sin(2.*X));
        Rod({98.9+X,31+Y,1.09},{98.9+X+.11,31+Y,1.28+.58*Random()},.37,.068,Patina,6);
    }
    // Engraved azimuth ring with a worn division at every fifth notch.
    for (int I=0;I<100;++I)
    {
        const double T=I*Pi/50;
        V Axis{std::cos(T),std::sin(T),0}, O{98.9,31,1.094};
        Rod(O+Axis*(I%5?2.74:2.63),O+Axis*2.83,.013,.012,I%5?Patina:Bronze,5);
        if (I%5==0) Rod(O+Axis*2.91,O+Axis*2.98,.023,.021,Patina,6);
    }
    for (int I=0;I<2;++I)
    {
        const auto P=SaltHarbor::Chart(I?SaltHarbor::Count-1:0);
        Rod({P.X,P.Y,1.09},{P.X,P.Y,1.12},.146,.123,Bronze,16);
    }
    #include "RuinDetail.inl"
    #include "Quay.inl"
    #include "Manifest.inl"
    #include "Talus.inl"
    #include "Strand.inl"
    #include "Gallery.inl"
    #include "Bowworks.inl"
    // Mineral edges across the bed.
    for (int I=-34;I<75;++I) for (int J=-22;J<23;++J)
    {
        auto Cell=[&](int K)
        {
            double A=K*Pi/3;
            double X=I*1.5+std::cos(A), Y=(J+(I%2!=0?.5:0))*std::sqrt(3.)+std::sin(A);
            return V{X+.22*std::sin(9*Y+X),Y+.25*std::cos(18*X-Y),.007};
        };
        for (int K=0;K<3;++K)
        {
            if (Random()<.59) continue;
            V A=Cell(K),B=Cell(K+1),W=Normal(Cross(B-A,{0,0,1}))*(.004+.015*Random());
            Quad(A+W,B+W,B-W,A-W,Salt,.46+.49*Random());
        }
    }
    #include "Watershed.inl"
    for (int Layer=0;Layer<2;++Layer)
    {
        double D=240+Layer*170;
        auto Peak=[&](int I,int J)
        {
            double A=I*2*Pi/384;
            double Mass=.5+.5*std::cos(5*A+.32+Layer*1.83);
            double H=55+36*Layer+40*Mass+12*std::cos(A*17)+6*std::sin(A*37)
                +3*std::cos(A*81)+1.8*std::sin(A*141);
            double L=D-(9-J)*10+12*std::cos(27*A+J*.41)+4*std::sin(A*72+J);
            return V{40+L*std::cos(A),L*std::sin(A),H*J/9.-14+4*std::sin(A*53+J*8.6)};
        };
        for (int I=0;I<384;++I) for (int J=0;J<9;++J)
        {
            V A=Peak(I,J), B=Peak(I+1,J), C=Peak(I+1,J+1), D1=Peak(I,J+1);
            int M=A.Z>64+Layer*34+12*std::cos(I*2.5)?Snow:Granite;
            Quad(A,D1,C,B,M,.7+Random()*.3);
        }
    }
}
}
