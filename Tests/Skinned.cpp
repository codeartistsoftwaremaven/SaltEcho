#include "FieldKit.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <vector>

struct Probe {
    SaltScene::V P;
    double Weight[6];
    SaltScene::V Accumulated{};
};
int main(){
    using namespace SaltKit;
    std::ifstream Data("Saved/Surveyor/legs.dat");
    std::vector<Probe> Vertices;
    Probe B;
    while(Data>>B.P.X>>B.P.Y>>B.P.Z){
        for(auto& W:B.Weight)if(!(Data>>W))return 2;
        Vertices.push_back(B);
    }
    if(Vertices.size()<1000)return 2;
    int Fail=0,Total=0;
    for(double Initial:{53.47,54.07}){
        int Frames=0,Hits=0;
        for(int Rate:{15,24,30,60,120,144})for(int Dir:{1,-1}){
            float U=Dir>0?0.f:1.f;
            for(;;){
                for(double Left=1.f/Rate;Left>0.;){
                    const double Dt=std::min(Left,1./90.);
                    U+=float(Dir*Dt/1.7); Left-=Dt;
                }
                if(U<=0.f || U>=1.f)break;
                const double Lift=SaltHarbor::Ease(U/.114)*SaltHarbor::Ease((1.-U)/.14);
                const double Load=Lift*SaltHarbor::Ease((U-.40)/.38),Lean=18.*Load+5.*Lift;
                const double From=Dir>0?Initial:53.5;
                const double X=From+(53.97-From)*SaltHarbor::Ease(U/.27)+1.63*SaltHarbor::Ease((U-.65)/.35);
                const double Z=-10.92+.948+1.66*SaltHarbor::Ease((U-.16)/.49)+.08*std::sin(U*Pi);
                const double Tilt=VaultLean(U);
                const StepOver Plant(U,X-54.45,Z+9.26,Lean,Load,1.15);
                V Root{X+Plant.OffsetX,0.,Z+Plant.OffsetZ};
                bool Hit=false;
                double Deck=100.;
                for(int Leg:{1,5}){
                    V Base[4];
                    double C[4],S[4];
                    auto R=[&](V V0,int K){return V{C[K]*V0.X-S[K]*V0.Z,V0.Y,S[K]*V0.X+C[K]*V0.Z};};
                    double A=-Plant.Pitch;
                    int Idx[]={0,Leg,Leg+1,Leg==1?9:10};
                    Base[0]=Root;
                    for(int K=0;K<4;K++){
                        const int I=Idx[K];
                        if(K){
                            Base[K]=Base[K-1]+R(Pivot[I]-Pivot[Idx[K-1]],K-1);
                            const double Rest=Angle(I,0.,0.);
                            const double Original=CanalLeg(I,U,Rest+Lift*(Mantle(I,U)-Rest));
                            A+=Plant.Leg(I,Original+(K==1?Tilt:0.));
                        }
                        C[K]=std::cos(A*Pi/180.); S[K]=std::sin(A*Pi/180.);
                    }
                    const CanalTurn Turn(U,Leg==5);
                    const V Axis=Normal(Base[3]-Base[1]);
                    for(auto& Vtx:Vertices){
                        // Inner seam vertices can be driven by both thighs.
                        // Accumulate each leg relative to the pelvis once.
                        const V Hip=Root+R(Vtx.P,0);
                        if(Leg==1)Vtx.Accumulated=Hip;

                        for(int J=1;J<4;J++){
                            const double W=Vtx.Weight[(Leg==1?0:3)+J-1];
                            const V At=Base[J]+R(Vtx.P-Pivot[Idx[J]],J);
                            Vtx.Accumulated=Vtx.Accumulated+(Turn.Apply(At,Base[1],Axis,J)-Hip)*W;
                        }
                        if(Leg==1)continue;
                        const V P=Vtx.Accumulated;
                        if(Vtx.P.Z<.22 && P.X>=54.45)Deck=std::min(Deck,P.Z+9.26);
                        Hit|=P.X>54.45 && P.Z< -9.26;
                        Hit|=P.X>=52.72 && P.X<=54.45 && P.Z< -10.92;
                        for(int J=0;J<3;++J){
                            const double D=std::abs(P.Z+9.35+.28*J);
                            Hit|=std::abs(P.X-54.40)<.06 && D<.0525;
                            Hit|=std::abs(P.X-54.325)<.03 && D<.027 && std::abs(P.Y)<.225;
                        }
                    }
                }
                if(U>=.555 && U<=.9 && Deck>.05)return 3;
                Hits+=Hit; Frames++;
            }
        }
        std::printf("FBX legs %zu start %.3f: %d intersections in %d poses\n",Vertices.size(),Initial,Hits,Frames);
        Fail+=Hits;Total+=Frames;
    }
    return Fail>0 || Total<2600;
}
