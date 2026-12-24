#pragma once
// Headless inspection of the actual triangle buffers. No dependency on UE.
#include "HarborScene.h"
#include <algorithm>
#include <cstdio>
namespace Proof
{
using namespace SaltScene;
inline double Axis(V P,int I){ return I==0?P.X:(I==1?P.Y:P.Z); }
inline V Min(V A,V B){return {std::min(A.X,B.X),std::min(A.Y,B.Y),std::min(A.Z,B.Z)};}
inline V Max(V A,V B){return {std::max(A.X,B.X),std::max(A.Y,B.Y),std::max(A.Z,B.Z)};}
inline V Mul(V A,V B){ return {A.X*B.X,A.Y*B.Y,A.Z*B.Z}; }
inline V Mix(V A,V B,double T){ return A+(B-A)*T; }
struct Ray { V A,D,Inv; Ray(V P,V U):A(P),D(U),Inv{1/(U.X+1e-25),1/(U.Y+1e-25),1/(U.Z+1e-25)}{} };
struct Cell
{
    V Lo{1e6,1e6,1e6},Hi{-1e6,-1e6,-1e6};
    int Start=0,End=0,Child=0;
    bool Hits(const Ray& R,double Far) const
    {
        V A=Mul(Lo-R.A,R.Inv), B=Mul(Hi-R.A,R.Inv);
        V C=Min(A,B), D=Max(A,B);
        return std::max(std::max(0.,C.X),std::max(C.Y,C.Z))<=std::min(std::min(Far,D.X),std::min(D.Y,D.Z));
    }
};
struct Tree
{
    Mesh Site;
    std::vector<Cell> Cells;
    int Build(int L,int R)
    {
        int K=int(Cells.size());
        Cells.emplace_back();
        Cell& C=Cells.back();
        C.Start=L; C.End=R;
        auto& Faces=Site.Faces;
        for (int I=L;I<R;I++)
        {
            auto& F=Faces[I];
            C.Lo=Min(C.Lo,Min(F.A,Min(F.B,F.C)));
            C.Hi=Max(C.Hi,Max(F.A,Max(F.B,F.C)));
        }
        if (R-L>6)
        {
            V W=C.Hi-C.Lo;
            int D=W.X>W.Y?0:1;
            if (W.Z>Axis(W,D)) D=2;
            int M=(L+R)/2;
            std::nth_element(Faces.begin()+L,Faces.begin()+M,Faces.begin()+R,[D](const Face& A,const Face& B){
                return Axis(A.A+A.B+A.C,D)<Axis(B.A+B.B+B.C,D);
            });
            Build(L,M);
            int Child=Build(M,R);
            Cells[K].Child=Child;
        }
        return K;
    }
    int Hit(const Ray& R,double& MaxT,bool Shadow=false,int K=0) const
    {
        const auto& C=Cells[K];
        if (!C.Hits(R,MaxT)) return -1;
        if (C.Child)
        {
            int A=Hit(R,MaxT,Shadow,K+1);
            if (Shadow && A>=0) return A;
            int B=Hit(R,MaxT,Shadow,C.Child);
            return B<0?A:B;
        }
        int Found=-1;
        for (int I=C.Start;I<C.End;++I)
        {
            const auto& F=Site.Faces[I];
            if (Shadow && F.Tone>=Light && F.Tone<=Foam) continue;
            V U=F.B-F.A,W=F.C-F.A,P=Cross(R.D,W),T=R.A-F.A;
            double Det=Dot(U,P);
            if (std::abs(Det)<1e-12) continue;
            double X=Dot(T,P)/Det;
            if (X<0 || X>1) continue;
            V Q=Cross(T,U);
            double Y=Dot(R.D,Q)/Det;
            if (Y<0 || Y+X>1) continue;
            double Dist=Dot(W,Q)/Det;
            if (Dist<.0001 || Dist>MaxT) continue;
            MaxT=Dist; Found=I;
            if (Shadow) break;
        }
        return Found;
    }
};
}
