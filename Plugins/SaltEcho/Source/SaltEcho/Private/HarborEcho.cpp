#include "SaltEchoHarbor.h"
#include "FerryMark.h"
#include "HarborScene.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

FVector ASaltEchoHarbor::FerryPosition() const
{
    return Ferry ? Ferry->GetComponentLocation() : GetActorLocation();
}

void ASaltEchoHarbor::Stroke(FVector A,FVector B,double Radius)
{
    // Local metres. The component is a pool of one-metre cube instances.
    const FVector D=B-A;
    if (D.SizeSquared()<.000001) return;
    Traces->AddInstance(FTransform(D.Rotation(),(A+B)*50.,FVector(D.Size()+.008,Radius,Radius)));
}

void ASaltEchoHarbor::ShowMemory()
{
    using namespace SaltHarbor;
    const double Time=Story.Voyage;
    const double P=VoyageProgress(Time), Alpha=Tide(Time);
    const Point Center=Sample(P);
    const double Yaw=Heading(P)*180./SaltScene::Pi;
    const FVector Location(Center.X,Center.Y,Water+.057*std::sin(Time*2.3));
    Lake->SetVisibility(true);
    Lake->SetRelativeLocation(FVector(std::sin(Time*.75)*32,Time*5,Water*100.-(1.-Alpha)*27));
    Ferry->SetVisibility(true);
    Ferry->SetRelativeLocationAndRotation(Location*100.,FRotator(.6*std::sin(Time*2),Yaw,1.1*std::sin(Time*1.78)));
    for (int I : {SaltScene::Lake,SaltScene::Foam,SaltScene::Hull,SaltScene::Light,SaltScene::Silk})
        Swatches[I]->SetScalarParameterValue(TEXT("Reveal"),float(Alpha));
    Glow->SetRelativeLocation(Location*100.-FVector(0,0,50));
    Glow->SetIntensity(19000.f*float(Alpha));
    Traces->ClearInstances();
    // A short, broken wake records where the boat has been, never where it will go.
    for (int S : {-1,1})
    {
        FVector Last;
        for (int I=0;I<=26;++I)
        {
            double U=P-.019-.006*I;
            if (U<0) break;
            Point W=Sample(U);
            double Angle=Heading(U), Width=S*(.56+I*.052);
            FVector Q(W.X-Width*std::sin(Angle),W.Y+Width*std::cos(Angle),Water-.054+.042*std::sin(I*.8-Time*4));
            if (I>0 && I%6) Stroke(Last,Q,.079-I*.0028);
            Last=Q;
        }
    }
}

void ASaltEchoHarbor::ShowMap()
{
    using namespace SaltHarbor;
    const double T=Story.Answer;
    Traces->ClearInstances();
    Swatches[SaltScene::Light]->SetScalarParameterValue(TEXT("Reveal"),1.f);
    Glow->SetRelativeLocation(FVector(9890,3100,217));
    Glow->SetAttenuationRadius(850);
    Glow->SetIntensity(float(850+1850*std::exp(-3*(T-(T<ReplyTwo?ReplyOne:ReplyTwo)))));
    const double End=ChartProgress(T)*(ChartCount-1);
    for (int I=0;I<ChartCount-1 && I<End;++I)
    {
        const Point A=Chart(I), B=Mix(A,Chart(I+1),Unit(End-I));
        Stroke({A.X,A.Y,1.15},{B.X,B.Y,1.15},.052);
    }
    for (double At : {ReplyOne,ReplyTwo})
    {
        const double R=(T-At)*1.8;
        if (R<0 || R>2.7) continue;
        auto Ripple=[R](int K)
        {
            const double Angle=K*SaltScene::Pi/18.;
            return FVector(98.9+R*std::cos(Angle),31+R*std::sin(Angle),1.21);
        };
        for (int I=0;I<36;++I) Stroke(Ripple(I),Ripple(I+1),.036-.011*R);
    }
    AnswerMarks(T,[this](double X,double Y,double Z,double U,double W){
        Stroke({X,Y,Z},{X,U,W},.123);
    });
    MapDrawn=T>=ChartEnd;
}
