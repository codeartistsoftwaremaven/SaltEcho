#include "SaltEchoHarbor.h"
#include "FerryMark.h"
#include "HarborScene.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

FVector ASaltEchoHarbor::FerryPosition() const
{
    return Ferry ? Ferry->GetComponentLocation() : GetActorLocation();
}

void ASaltEchoHarbor::Stroke(FVector A,FVector B,double Radius)
{
    // Build one unlit mesh section for the whole frame. This uses the same
    // vertex factory as the ferry even in a cooked build without ISM shaders.
    const FVector D=B-A;
    if (D.SizeSquared()<.000001) return;
    FVector U,V;
    D.GetSafeNormal().FindBestAxisVectors(U,V);
    U*=Radius*50.;
    V*=Radius*50.;
    const int32 BaseIndex=TraceVertices.Num();
    for (FVector P : {A*100.,B*100.})
    {
        TraceVertices.Add(P-U-V);
        TraceVertices.Add(P+U-V);
        TraceVertices.Add(P+U+V);
        TraceVertices.Add(P-U+V);
    }
    static constexpr int32 Sides[]={0,1,5,0,5,4, 1,2,6,1,6,5, 2,3,7,2,7,6, 3,0,4,3,4,7,
                                    0,2,1,0,3,2, 4,5,6,4,6,7};
    for (int32 I:Sides) TraceIndices.Add(BaseIndex+I);
}

void ASaltEchoHarbor::FlushStrokes()
{
    if (TraceIndices.IsEmpty()) Traces->ClearAllMeshSections();
    else Traces->CreateMeshSection(0,TraceVertices,TraceIndices,TArray<FVector>(),TArray<FVector2D>(),
        TArray<FColor>(),TArray<FProcMeshTangent>(),false);
    TraceVertices.Reset();
    TraceIndices.Reset();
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
    // A measured emblem responds when the ferry reaches the bend.
    if(Sighted && Time>=8.4 && Time<11.8){
        const double On=Ease((Time-8.4)/.52)*Ease((11.8-Time)/.65);
        Prow([&](double A,double B,double C,double D){
            Stroke({52.19,24.43+1.09*A,1.82+1.09*B},{52.19,24.43+1.09*C,1.82+1.09*D},.113*On);
        });
        for(int J=0;J<9 && J<On*9.;++J){
            const double Z=.81+.236*J;
            Stroke({52.19,23.17,Z},{52.19,23.38,Z},.04);
        }
    }
    FlushStrokes();
}

void ASaltEchoHarbor::ShowMap()
{
    using namespace SaltHarbor;
    const double T=Story.Answer;
    Swatches[SaltScene::Light]->SetScalarParameterValue(TEXT("Reveal"),1.f);
    // Carry the glint from the missing insert to the chart.
    const double Transfer=Ease((T-LiftAt)/(Above-LiftAt));
    const bool Flash=T>=FifthOn && T<Above;
    Glow->SetRelativeLocation(Flash?FMath::Lerp(FVector(10160,3998,150),FVector(9890,3100,217),Transfer):FVector(9890,3100,217));
    Glow->SetAttenuationRadius(850);
    Glow->SetIntensity(float(850+(Flash?2100.:0.)+1850*std::exp(-3*(T-(T<ReplyTwo?ReplyOne:ReplyTwo)))));
    RegisterAndChart(T,[this](double X,double Y,double Z,double A,double B,double C,double W){
        Stroke({X,Y,Z},{A,B,C},W);
    });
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
    FlushStrokes();
    MapDrawn=T>=ChartEnd;
}

// Deterministic wind over the exposed lake bed. The clock stops on pause.
// Each fleck tapers to zero at the upwind and downwind ends of its run.
void ASaltEchoHarbor::Drift()
{
    const bool Init=Grains.IsEmpty();
    constexpr int32 N=580;
    if(Init) Grains.SetNumUninitialized(3*N);
    const FVector Wind(.62,-.78,0);
    const FVector Across(.78,.62,0);
    FRandomStream Rng(77023);
    const FVector Centre(Visitor.X*100.,Visitor.Y*100.,0);
    for(int32 I=0;I<N;++I)
    {
        const double Seed=Rng.FRand();
        const double Lane=2700.*Rng.FRand();
        const double Lift=145.*Rng.FRand();
        const double T=FMath::Frac(Seed+Age*(.085+.11*Rng.FRand()));
        const double Gust=FMath::Sin(4.*T+Lane*.013+Age*1.22);
        const double H=12.+Lift*Lift/148.+Gust*8.;
        const double W=2900.*T;
        // Wrap in world-space tiles, fading by distance to the pawn.
        const double Along=W+2900.*FMath::RoundToDouble((FVector::DotProduct(Centre,Wind)-W)/2900.);
        const double L=Lane+2700.*FMath::RoundToDouble((FVector::DotProduct(Centre,Across)-Lane)/2700.);
        const FVector P=Wind*Along+Across*(L+16.*Gust)+FVector(0,0,H);
        const double Range=FVector::Dist2D(Centre,P);
        const double Fade=FMath::Clamp((1220.-Range)/480.,0.,1.)*FMath::Clamp((7100.-P.X)/1250.,0.,1.);
        const double Size=Fade*(1.-FMath::Abs(2.*T-1.))*(.46+1.27*Rng.FRand());
        Grains[3*I]=P-Wind*(Size*1.84);
        Grains[3*I+1]=P+Wind*(Size*1.84);
        Grains[3*I+2]=P+FVector(0,0,Size);
    }
    if(Init)
    {
        TArray<int32> Idx;
        for(int32 I=0;I<3*N;++I) Idx.Add(I);
        SaltDrift->CreateMeshSection(0,Grains,Idx,TArray<FVector>(),TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>(),false);
    }
    else SaltDrift->UpdateMeshSection(0,Grains,TArray<FVector>(),TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>());
}
