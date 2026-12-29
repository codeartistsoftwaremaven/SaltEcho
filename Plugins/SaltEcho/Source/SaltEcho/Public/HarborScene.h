#pragma once
#include "HarborLogic.h"
#include <cmath>
#include <cstdint>
#include <vector>

// Shared by the runtime and the headless sight-line tests. Triangles use
// outward mathematical cross products. The UE bridge reverses the index order.
namespace SaltScene
{
constexpr double Pi = 3.141592653589793;
struct V
{
    double X,Y,Z;
    V operator+(V B) const { return {X+B.X,Y+B.Y,Z+B.Z}; }
    V operator-(V B) const { return {X-B.X,Y-B.Y,Z-B.Z}; }
    V operator*(double D) const { return {X*D,Y*D,Z*D}; }
};
inline V Cross(V A,V B) { return {A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X}; }
inline double Dot(V A,V B) { return A.X*B.X+A.Y*B.Y+A.Z*B.Z; }
inline V Normal(V A) { return A*(1/std::sqrt(1e-24+Dot(A,A))); }
enum Skin { Bed, Sandstone, Shale, Basalt, Salt, Patina, Bronze, Snow, Granite,
            Light, Hull, Silk, Lake, Foam, Rope, Ink, Timber, Coursed, SkinCount };
constexpr V Colors[SkinCount] = {
    {.78,.728,.654}, {.445,.163,.082}, {.224,.072,.045}, {.046,.032,.031},
    {.964,.90,.756}, {.074,.237,.181}, {.50,.251,.081}, {.89,.935,1},
    {.217,.215,.248}, {.13,.96,1}, {.029,.227,.285}, {.265,.75,.787},
    {.025,.328,.57}, {.315,.878,1}, {.32,.162,.072}, {.065,.085,.09}, {.245,.126,.068}, {.39,.149,.071}
};
struct Face { V A,B,C; int Tone; double Shade; };
// Weathered Brown Planks has horizontal grain. Map each repair to one
// uninterrupted strip of a scanned plank. M_Boards multiplies UVs by .56.
inline bool RepairPlank(const Face& F){
    if(F.Tone!=Timber || F.A.X< -7.2 || F.A.X>14. || std::abs(F.A.Y+28.97)>1.65)return false;
    return std::abs(F.B.Y-F.A.Y)>3. || std::abs(F.C.Y-F.A.Y)>3.;
}
inline V PlankUV(const Face& F,V P,bool Flat){
    const double L=std::min(F.A.X,std::min(F.B.X,F.C.X));
    const double H=std::max(F.A.X,std::max(F.B.X,F.C.X));
    const double Z=std::max(F.A.Z,std::max(F.B.Z,F.C.Z));
    const int Row=int(std::floor(11.*(L+H+16.)))%6;
    // Centres of six hand-picked grain bands in the 1K colour/normal maps.
    constexpr double Band[]={.078,.153,.235,.374,.46,.618};
    const double Across=Flat?P.X-(L+H)*.5:P.Z-Z+.1015;
    return {(P.Y+28.97)*.54+.39*Row,(Band[Row]+.208*Across)/.56,0.};
}
// Only surfaces near the camera boom need a second collision channel.
// Let the thin pull cords pass between the camera and the character.
inline bool CameraFace(const Face& F)
{
    if (F.Tone==Rope || (F.Tone==Bronze && F.A.Z<1.12 && F.B.Z<1.12 && F.C.Z<1.12)) return false;
    if (F.A.Z<.30 && F.B.Z<.30 && F.C.Z<.30) return false;
    if (F.A.Z>5.5 && F.B.Z>5.5 && F.C.Z>5.5) return false;
    return true;
}
struct Solid { V Center, Size; };
struct Mesh
{
    std::vector<Face> Faces;
    std::vector<Solid> Blocks;
    uint32_t Seed=941;
    double Random() { Seed=1664525u*Seed+1013904223u; return (Seed>>8)/16777216.; }
    void Tri(V A,V B,V C,int M,double S=1)
    {
        const V N=Cross(B-A,C-A);
        if (Dot(N,N)>1e-20) Faces.push_back({A,B,C,M,S});
    }
    void Quad(V A,V B,V C,V D,int M,double S=1)
    {
        Tri(A,B,C,M,S); Tri(A,C,D,M,S);
    }
    void Brick(V P,V Size,int M,bool SolidBox=false,double S=1)
    {
        if (SolidBox) Blocks.push_back({P,Size});
        const V X{Size.X*.5,0,0}, Y{0,Size.Y*.5,0}, Z{0,0,Size.Z*.5};
        auto Pair=[&](V U,V W,V N)
        {
            Quad(P-U-W+N,P+U-W+N,P+U+W+N,P-U+W+N,M,S);
            Quad(P-U+W-N,P+U+W-N,P+U-W-N,P-U-W-N,M,S);
        };
        Pair(X,Y,Z); Pair(Y,Z,X); Pair(Z,X,Y);
    }
    // A tapered beam with optional end caps. The axis may be oblique.
    void Rod(V A,V B,double R,double End,int M,int N=10,bool Caps=true)
    {
        const V D=Normal(B-A);
        const V U=Normal(Cross(D,std::abs(D.Z)<.95?V{0,0,1}:V{0,1,0}));
        const V W=Cross(D,U);
        auto Edge=[&](int I){double T=I*2*Pi/N; return U*std::cos(T)+W*std::sin(T);};
        for (int I=0; I<N; ++I)
        {
            V E=Edge(I), F=Edge(I+1);
            Quad(A+E*R,A+F*R,B+F*End,B+E*End,M);
            if (Caps) { Tri(A,A+F*R,A+E*R,M); Tri(B,B+E*End,B+F*End,M); }
        }
    }
    // The polished scar cuts into the lower arc where the mooring line pulled.
    void Ring(V P,double R,double Tube,bool Worn,int M)
    {
        const int N=Worn?88:48;
        auto At=[&](int I,int J)
        {
            const double T=I*2*Pi/N, F=J*2*Pi/14;
            const double Wear=Worn?std::pow(.5-.5*std::sin(T),110):0;
            const double D=Tube*(1-.34*Wear);
            const double L=R+D*std::cos(F);
            return P+V{D*std::sin(F),L*std::cos(T),L*std::sin(T)};
        };
        for (int I=0;I<N;++I) for (int J=0;J<14;++J)
        {
            int Tone=(Worn && std::sin((I+.5)*2*Pi/N)<-.982)?Bronze:M;
            Quad(At(I,J),At(I+1,J),At(I+1,J+1),At(I,J+1),Tone,.80+.24*Random());
        }
    }
    void Bell(SaltHarbor::Point P)
    {
        for (int Side : {-1,1})
        {
            double Y=P.Y+Side*1.55;
            Brick({P.X,Y,1.94},{.46,.46,3.88},Shale,true);
            Brick({P.X,Y,.25},{.90,.90,.50},Basalt,true);
            for (double H : {.53,.64,3.52,3.69}) Brick({P.X,Y,H},{.53,.53,.075},Bronze);
            Brick({P.X,Y,3.84},{.70,.82,.21},Patina);
            Rod({P.X,Y,4.15},{P.X,Y,4.52},.16,.074,Bronze);
        }
        Brick({P.X,P.Y,4},{.58,4.20,.36},Shale,true);
        Brick({P.X,P.Y,4.2},{.64,4.48,.06},Bronze);
        Ring({P.X,P.Y,3.65},.17,.045,false,Bronze);
        auto C=[&](double H){return V{P.X,P.Y,H};};
        const double Z[]={2.49,2.54,2.61,2.64,2.72,2.94,3.20,3.31,3.47,3.51};
        const double R[]={.84,.84,.74,.72,.68,.62,.59,.54,.30,.12};
        for (int I=0; I<9; ++I)
            Rod(C(Z[I]),C(Z[I+1]),R[I],R[I+1],I==0||I==2||I==6?Bronze:Patina,48,false);
        Rod(C(2.48),C(2.50),.821,.821,Basalt,48);
        Rod(C(2.21),C(2.51),.10,.16,Bronze,14);
        Rod(C(.89),C(2.28),.031,.036,Rope);
        for (int I=0;I<7;++I) Rod(C(.88+I*.034),C(.915+I*.034),.079,.066,Bronze);
        for (int I=0;I<24;++I)
        {
            double T=I*Pi/12;
            V D{std::cos(T),std::sin(T),0};
            Rod(C(2.83)+D*.65,C(2.83)+D*.691,.042,.022,Bronze,6);
        }
    }
    // Replace the visible layer only. Preserve the unmodified camera triangles,
    // the order of walking solids and every random draw in the old generator.
    std::vector<Face> RetiredCamera;
    void Reface(std::size_t Start,Mesh* Replacement,bool KeepStone=false)
    {
        for(auto I=Start;I<Faces.size();I++){
            Face F=Faces[I];
            if(CameraFace(F))RetiredCamera.push_back(F);
            if(KeepStone){
                if(F.Tone==Shale)F.Tone=Sandstone;
                Replacement->Faces.push_back(F);
            }
        }
        Faces.resize(Start);
    }
    void BuildHarbor(Mesh* Port=nullptr,bool Sample=false,bool GuardFoot=true);
    void BuildFerry();
    void BuildLake();
};
}
