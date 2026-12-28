#include <array>
#include <algorithm>
#include <cassert>
#include <cstdio>
#include "BowSurvey.h"
#include "FerryCamera.h"
#include "FerryMark.h"
#include "FieldKit.h"
#include "PortKit.h"
#include "../Tools/Sightline.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>

namespace
{
using namespace SaltScene;
using namespace SaltHarbor;
void Check(bool Ok,const char* Message)
{
    if (!Ok) { std::fprintf(stderr,"FAIL: %s\n",Message); std::exit(1); }
}
bool Crosses(V A,V B,const Solid& Box)
{
    V P=A-Box.Center,D=B-A,H=Box.Size*.5;
    double Start=0,End=1;
    auto Clip=[&](double X,double Y,double L)
    {
        if (std::abs(Y)<1e-9) return std::abs(X)<L;
        double U=(-L-X)/Y, W=(L-X)/Y;
        Start=std::max(Start,std::min(U,W));
        End=std::min(End,std::max(U,W));
        return Start<End;
    };
    return Clip(P.X,D.X,H.X)&&Clip(P.Y,D.Y,H.Y)&&Clip(P.Z,D.Z,H.Z);
}
#include "Lookout.inl"
void Sightlines(const Mesh& Site)
{
    auto Visible=[&](V A,V B)
    {
        for (auto Box:Site.Blocks) if (Crosses(A,B,Box)) return false;
        return true;
    };
    V Eye{20,1.2,1.85};
    Check(Visible(Eye,{48,10,8}),"starboard turn obscured");
    for (int Y=27;Y<=35;++Y)
    {
        Check(!Visible(Eye,{70.,double(Y),2}),"entry revealed too soon");
        Check(Visible({60,37,1.8},{70.,double(Y),2}),"entry invisible around bend");
    }
    // Visibility against the actual triangles, including nonblocking dressings.
    Proof::Tree Tree;
    Tree.Site.Faces=Site.Faces;
    Tree.Build(0,int(Tree.Site.Faces.size()));
    LookoutChecks(Site,Tree);
    auto Sees=[&](V A,V B) {
        double T=.999999;
        int K=Tree.Hit(Proof::Ray(A,B-A),T);
        return K<0;
    };
    for (int Y=27;Y<=35;++Y)
    {
        Check(!Sees(Eye,{70.,double(Y),2.}),"mesh gives away the entrance");
        // The ray to Y=35 grazes the exact corner (65,36) of the right
        // pier from (60,37). Check both the reveal and the next half step.
        if (Y<35) Check(Sees({60,37,1.8},{70.,double(Y),2.}),"channel not revealed");
        Check(Sees({60,36.5,1.8},{70.,double(Y),2.}),"rock obstructs the channel");
    }
    const Point Turn=Sample(.355);
    Check(Sees(Eye,{Turn.X,Turn.Y,8.}),"turn masked by decorative pieces");
    Check(Sees(Eye,{27.,0.,8.}),"overhead view obstructed");
    // The first visible surface must belong to the targeted bell.
    auto BellVisible=[&](V A,V B) {
        double T=1.0;
        int K=Tree.Hit(Proof::Ray(A,B-A),T);
        if (K<0) return false;
        int M=Tree.Site.Faces[K].Tone;
        return (M==Patina || M==Bronze) && Dot(B-A,B-A)*(1-T)*(1-T)<1.;
    };
    Check(BellVisible({-4,.76,1.85},{27.,0.,2.9}),"bell invisible at spawn");
    Check(BellVisible({91.5,31.75,1.78},{94.,31.,2.96}),"dock bell obstructed");
    Check(Sees({94.8,30.18,4.19},{98.9,31.,1.15}),"chart obstructed");
    // Sweep a conservative player box along a complete route, including props.
    const V Walk[]={{Start.X,Start.Y,1},{24,.75,1},{29,0,1},{48,16,1},{51,36,1},
        {55,38,1},{59,38,1},{63,32,1},{70,31,1},{91,31,1},{95,31,1}};
    for (int I=1; I<int(sizeof(Walk)/sizeof(V)); ++I)
        for (auto B:Site.Blocks)
        {
            B.Size=B.Size+V{.84,.84,1.92};
            Check(!Crosses(Walk[I-1],Walk[I],B),"capsule sweep blocked");
        }
}
#include "Camera.inl"
#include "Gate.inl"
#include "Field.inl"
void CheckAxles(const Mesh& Site,const Mesh& Changed,const Mesh& Port,bool Sample)
{
    // Match one triangle per part. The old and new ring radii differ by less than a millimetre.
    auto Copies=[](const Mesh& M,const Mesh& Part){
        const Face& T=Part.Faces.front();
        return std::count_if(M.Faces.begin(),M.Faces.end(),[&](const Face& F){
            V A=F.A-T.A,B=F.B-T.B,C=F.C-T.C;
            return F.Tone==T.Tone && Dot(A,A)+Dot(B,B)+Dot(C,C)<1e-16;
        });
    };
    for(const auto& S:SaltMasonry::Layout)if(S.Purpose==SaltMasonry::Axle){
        const bool Active=!Sample || S.Sample;
        Mesh Ring,Plate,NewRing,NewPlate;
        Ring.Ring({S.X,S.Y,S.H},S.W,.223,true,Patina);
        Plate.Brick({S.X+1.11,S.Y,10.84},{1.03,3.5,6.6},Shale);
        NewRing.Ring({S.X,S.Y,S.H},S.W,S.W*.148,true,Patina);
        NewPlate.Brick({S.X+.56,S.Y,S.H+S.W-.13},{.18,1.76,1.76*1.17},Patina);
        Check(Copies(Site,Ring)==1 && Copies(Site,Plate)==1,"legacy axle missing");
        Check(Copies(Changed,Ring)==!Active,"legacy ring selection");
        Check(Copies(Changed,Plate)==!Active,"legacy plate selection");
        Check(Copies(Port,NewRing)==Active && Copies(Port,NewPlate)==Active,"kit axle selection");
    }
}
void Verify()
{
    Mesh Site,Ship,Sea;
    Site.BuildHarbor(); Ship.BuildFerry(); Sea.BuildLake();
    // The art pass can move triangles between batches, never through a door.
    auto Camera=[](const Mesh& M){
        std::vector<std::array<double,9>> C;
        for(const auto* Layer:{&M.Faces,&M.RetiredCamera})
            for(const Face& F:*Layer)if(CameraFace(F))
                C.push_back({F.A.X,F.A.Y,F.A.Z,F.B.X,F.B.Y,F.B.Z,F.C.X,F.C.Y,F.C.Z});
        std::sort(C.begin(),C.end());
        return C;
    };
    for(bool Sample:{true,false}){
        Mesh Changed,Port;
        Changed.BuildHarbor(&Port,Sample);
        CheckAxles(Site,Changed,Port,Sample);
        const auto Guard=Camera(Changed),Base=Camera(Site);
        assert(Changed.Seed==Site.Seed && std::includes(Guard.begin(),Guard.end(),Base.begin(),Base.end()));
        assert(Guard.size()==Base.size()+(Sample?0:50));
        if(!Sample){
            // The five lowered outcrops behind the breach must have
            // watertight crowns. Each side quad precedes a cap triangle.
            int Crowns=0;
            for(std::size_t N=2;N+21<Changed.Faces.size();++N){
                const auto& Apex=Changed.Faces[N].C;
                if(Apex.X<71. || Apex.Y<=-34. || Apex.Y>=-22. || Apex.Z<14.)continue;
                bool Closed=true;
                for(std::size_t J=0;J<8;++J){
                    const auto& F=Changed.Faces[N+3*J];
                    const auto& G=Changed.Faces[N+3*((J+1)%8)];
                    V D=F.C-Apex,E=F.B-G.A;
                    Closed&=Dot(D,D)<1e-16 && Dot(E,E)<1e-16;
                }
                if(Closed)++Crowns;
            }
            Check(Crowns==5,"closed rockfall crowns");
            for(const auto* Layer:{&Changed.Faces,&Port.Faces})for(const auto& F:*Layer){
                V P=(F.A+F.B+F.C)*(1./3.);
                Check(!(P.X>65. && P.X<69.99 && P.Y>-28.79 && P.Y<-26.35 && P.Z>22.),"sealed breach");
            }
        }
        assert(Changed.Blocks.size()==Site.Blocks.size() && Port.Blocks.empty()==Sample);
        for(std::size_t J=0;J<Site.Blocks.size();++J){
            auto P=Changed.Blocks[J],B=Site.Blocks[J];
            auto L=P.Center-B.Center,D=P.Size-B.Size;
            assert(Dot(L,L)+Dot(D,D)==0.);
        }
        assert(Port.Faces.size()>3000);
        for(auto& F:Port.Faces)assert(std::isfinite(Dot(F.A,F.B)+F.Shade));
        std::printf("Stone sample=%d, %zu faces, %zu camera triangles\n",int(Sample),Port.Faces.size(),Guard.size());
    }
    for (const Mesh* M:{&Site,&Ship,&Sea}) for (auto T:M->Faces)
    {
        V N=Cross(T.B-T.A,T.C-T.A);
        Check(T.Tone>=0 && T.Tone<SkinCount && std::isfinite(Dot(N,N)) && Dot(N,N)>1e-20,"mesh data");
    }
    double R=0;
    for (auto F:Ship.Faces) for (V P:{F.A,F.B,F.C})
    {
        R=std::max(R,std::hypot(P.X,P.Y));
        Check(P.Z>=-1 && P.Z<=4,"ship height");
    }
    Check(R<=2.7,"ship beam and stems");
    double Gap=100;
    for (int I=0;I<=4000;++I)
    {
        Point P=Sample(I/4000.);
        for (auto B:Site.Blocks)
        {
            V D=B.Size*.5,C=B.Center;
            if (C.Z-D.Z>12 || C.Z+D.Z<7) continue;
            double G=std::hypot(std::max(0.,std::abs(P.X-C.X)-D.X),std::max(0.,std::abs(P.Y-C.Y)-D.Y))-R;
            Gap=std::min(Gap,G);
        }
    }
    // Also bound the mesh added after the original layout. Restrict to
    // faces near the water; compare against each continuous route segment.
    for (const auto& F:Site.Faces)
    {
        V L=Proof::Min(F.A,Proof::Min(F.B,F.C)), H=Proof::Max(F.A,Proof::Max(F.B,F.C));
        if (L.Z>12 || H.Z<7 || L.X>90 || H.X<14 || L.Y>42 || H.Y< -4) continue;
        for (int J=1;J<Count;++J)
        {
            V A{Route[J-1].X,Route[J-1].Y,8},B{Route[J].X,Route[J].Y,8};
            // Squared distance to a box is convex along the segment.
            auto D=[&](double U){
                V Q=A+(B-A)*U;
                double X=std::max(0.,std::max(L.X-Q.X,Q.X-H.X));
                double Y=std::max(0.,std::max(L.Y-Q.Y,Q.Y-H.Y));
                return X*X+Y*Y;
            };
            double Lo=0.,Hi=1.;
            for (int K=0;K<24;++K)
            {
                double U=(Hi-Lo)/3;
                if (D(Lo+U)<D(Hi-U)) Hi-=U; else Lo+=U;
            }
            Gap=std::min(Gap,std::sqrt(D((Lo+Hi)*.5))-R);
        }
    }
    std::printf("Site %zu, ferry %zu, lake %zu triangles. %zu solids. Radius %.3f m, min clearance %.3f m.\n",
        Site.Faces.size(),Ship.Faces.size(),Sea.Faces.size(),Site.Blocks.size(),R,Gap);
    Check(Gap>0.03,"ferry intersects scenery");
    Sightlines(Site);
    CameraTest(Site);
    GateAndReplay(Site);
    KitAndMarks();
    const double Over=Rise+(Playback-Rise-Fade)*9/ArcLength();
    Check(Distance(Sample(VoyageProgress(Over)),Outer)<1e-6,"ferry never overhead");
    Check(Tide(0)==0 && Tide(Over)==1 && Tide(Playback)==0,"water envelope");
    for (int I=0;I<ChartCount;++I)
        Check(Distance(Chart(I),{98.9,31})<2.8,"map leaves tabletop");
    for (int Fps : {15,24,30,60,120,144})
    {
        Sequence S;
        Check(S.Step(0,Inner,true).Ring,"shortcut");
        int A=0,B=0;
        for (int I=0;I<Fps*22;++I)
        {
            auto E=S.Step(1./Fps,Outer,true);
            A+=E.ReplyA; B+=E.ReplyB;
            Check(!E.Ring,"repeated inputs");
        }
        Check(S.SurfaceMapped() && A==1 && B==1,"surface survey");
        S.Answer=60.;
        Check(S.AtLift(Inner) && !S.LiftReady(Inner,1.) && S.LiftReady(Inner,0.)
            && !S.AtLift({Inner.X+6.5,Inner.Y}),"lift prompt after chart");
        S.Answer=CreditsEnd-.001;
        Check(!S.LiftReady(Inner,0.),"early lift");
        S.Answer=CreditsEnd;
    }
    std::printf("PASS: full walk, sightlines, 4001 hull checks, overhead %.2fs, chart, replies at six frame rates.\n",Over);
}
}
int main() { Verify(); }
