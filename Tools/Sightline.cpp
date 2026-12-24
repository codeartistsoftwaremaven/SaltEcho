#include <cstdlib>
#include "Sightline.h"
using namespace Proof;
using SaltHarbor::Unit;
struct Photo : Tree
{
    V Source{};
    int Stage;
    explicit Photo(int Index):Stage(Index)
    {
        Site.BuildHarbor();
        if (Stage==1 || Stage==2)
        {
            Mesh Ship,Sea;
            Sea.BuildLake();
            Ship.BuildFerry();
            double U=Stage==1?.355:.727;
            auto P=SaltHarbor::Sample(U);
            double A=SaltHarbor::Heading(U);
            Source={P.X,P.Y,8};
            auto Move=[&](V Q){return V{Q.X*std::cos(A)-Q.Y*std::sin(A),Q.Y*std::cos(A)+Q.X*std::sin(A),Q.Z}+Source;};
            for (auto F:Ship.Faces) Site.Tri(Move(F.A),Move(F.B),Move(F.C),F.Tone);
            V Up{0,0,8};
            for (auto F:Sea.Faces) Site.Tri(F.A+Up,F.B+Up,F.C+Up,F.Tone,F.Shade);
            for (int S:{-1,1}) for (int I=0;I<26;I++)
            {
                auto Wake=[&](int J){
                    double L=U-.019-.006*J;
                    auto W=SaltHarbor::Sample(L);
                    double T=SaltHarbor::Heading(L),D=S*(.56+.052*J);
                    return V{W.X-D*std::sin(T),W.Y+D*std::cos(T),7.94};
                };
                if (I%6!=5) Site.Rod(Wake(I),Wake(I+1),.038-.0012*I,.037-.0012*I,Light,4);
            }
        }
        if (Stage==3)
        {
            Source={98.9,31,2.17};
            for (int I=1;I<SaltHarbor::ChartCount;++I)
            {
                auto A=SaltHarbor::Chart(I-1),B=SaltHarbor::Chart(I);
                Site.Rod({A.X,A.Y,1.15},{B.X,B.Y,1.15},.033,.033,Light,8);
            }
        }
        Build(0,int(Site.Faces.size()));
    }
    V Shade(Ray R,int Depth=0) const
    {
        double T=10000;
        int I=Hit(R,T);
        V Air{.68,.73,.82};
        if (I<0) return Mix(Air,{.091,.238,.42},Unit(std::sqrt(std::abs(R.D.Z))));
        const auto& F=Site.Faces[I];
        V N=Normal(Cross(F.B-F.A,F.C-F.A)), P=R.A+R.D*T;
        if (Dot(N,R.D)>0) N=N*(-1.);
        V C=Colors[F.Tone]*F.Shade;
        if (F.Tone==Lake && Depth<3)
            return Mix(Shade(Ray(P+R.D*.002,R.D),Depth+1),C,.29);
        if (F.Tone>=Light && F.Tone<=Foam)
            return C*(F.Tone==Light?4.:(F.Tone==Hull?.45:1.4));
        V Sun=Normal({-.72,-.45,.65});
        double MaxT=180.;
        bool Lit=Dot(N,Sun)>0 && Hit(Ray(P+N*.002,Sun),MaxT,true)<0;
        double Grain=std::sin(Dot(P,{21.,78.,42.}))*6187.357;
        double G=.87+.16*(Grain-std::floor(Grain))+.07*std::cos(17*P.Z+std::sin(P.Y+P.X)*3.);
        V LightIn=V{.27,.35,.48}*(.63+.34*N.Z);
        if (Lit) LightIn=LightIn+V{1.5,1.15,.83}*Dot(N,Sun);
        if (Stage)
        {
            V D=Source-P;
            double Fall=Stage==3?3.:26.;
            LightIn=LightIn+V{.08,.94,1.28}*(Fall*Unit(Dot(N,Normal(D)))/(1+Dot(D,D)));
        }
        return Mix(Mul(C,LightIn)*G,Air,1.-std::exp(-T*.0033));
    }
};

int main(int argc,char** argv)
{
    if (argc<2) return 1;
    int I=std::atoi(argv[1]);
    V Eyes[]={{-4,.76,1.85},{20,1.2,1.85},{52,38,1.85},{94.80,30.18,4.19}};
    V At[]={{45,.76,7.0},{43,8.0,8.1},{65,34,7.8},{98.9,31,1.16}};
    Photo Shot(I);
    V A=Eyes[I],F=Normal(At[I]-A),U=Normal(Cross({0,0,1},F)),W=Cross(F,U);
    constexpr int Width=1280,Height=720;
    std::vector<unsigned char> Data(Width*Height*3);
    auto Byte=[](double X){return (unsigned char)(255*std::pow(Unit(X*1.23/(X+.68)),.55));};
    #pragma omp parallel for schedule(dynamic,4) num_threads(6)
    for (int Y=0;Y<Height;++Y) for (int X=0;X<Width;++X)
    {
        double DX=(X+.5-Width*.5)/Width,DY=(Height*.5-Y-.5)/Width;
        V RGB=Shot.Shade(Ray(A,Normal(F*.54+U*DX+W*DY)))*(1-.48*(DX*DX+DY*DY));
        int K=(Y*Width+X)*3;
        Data[K]=Byte(RGB.X); Data[K+1]=Byte(RGB.Y); Data[K+2]=Byte(RGB.Z);
    }
    std::printf("P6\n%d %d\n255\n",Width,Height);
    std::fwrite(Data.data(),1,Data.size(),stdout);
}
