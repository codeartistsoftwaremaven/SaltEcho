#include "EchoGameMode.h"
#include "SaltEchoHarbor.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "FieldKit.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"


ASurveyor::ASurveyor()
{
    PrimaryActorTick.bCanEverTick=true;
    bUseControllerRotationYaw=false;
    GetCapsuleComponent()->InitCapsuleSize(38.f,92.f);
    GetCharacterMovement()->bOrientRotationToMovement=true;
    GetCharacterMovement()->RotationRate=FRotator(0,480,0);
    GetCharacterMovement()->MaxStepHeight=32;
    using namespace SaltKit;
    for (int I=0;I<9;++I)
    {
        FName Label(*FString::Printf(TEXT("Joint%d"),I));
        auto* Joint=CreateDefaultSubobject<UProceduralMeshComponent>(Label);
        if (I==0)
        {
            Joint->SetupAttachment(GetCapsuleComponent());
            Joint->SetRelativeLocation(FVector(0,0,-92));
        }
        else
        {
            Joint->SetupAttachment(Joints[Parent[I]]);
            V At=Pivot[I]-Pivot[Parent[I]];
            Joint->SetRelativeLocation(FVector(At.X,At.Y,At.Z)*100.);
        }
        Joint->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Joint->SetCanEverAffectNavigation(false);
        Joints.Add(Joint);
    }
}

void ASurveyor::BeginPlay()
{
    Super::BeginPlay();
    if (auto* Mode=GetWorld()->GetAuthGameMode<AEchoGameMode>()) Site=Mode->Harbor;
    using namespace SaltKit;
    auto* Cloth=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Harbor/M_Site.M_Site"));
    if (!Cloth) Cloth=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    TArray<UMaterialInstanceDynamic*> Fabric;
    for (V Dye:Dyes)
    {
        auto* Mat=UMaterialInstanceDynamic::Create(Cloth,this);
        V C=Dye*(1./255.);
        Mat->SetVectorParameterValue(TEXT("Color"),FLinearColor(C.X*C.X,C.Y*C.Y,C.Z*C.Z,1));
        Mat->SetScalarParameterValue(TEXT("Rough"),.78f);
        Fabric.Add(Mat);
    }
    const Gear Kit;
    int32 Total=0;
    auto Vec=[](V A){return FVector(A.X,A.Y,A.Z);};
    for (int I=0;I<9;++I)
    {
        auto* Part=CastChecked<UProceduralMeshComponent>(Joints[I].Get());
        int Section=0;
        for (int Dye=Ochre;Dye<DyeEnd;++Dye)
        {
            TArray<FVector> Points,Normals;
            TArray<int32> Indices;
            TArray<FVector2D> UV;
            TArray<FProcMeshTangent> Tangents;
            for(const Face& F:Kit.Pieces[I].Faces)
            {
                if(F.Tone!=Dye) continue;
                const int32 K=Points.Num();
                const FVector N=Vec(Normal(Cross(F.B-F.A,F.C-F.A)));
                const FVector T=Vec(Normal(F.B-F.A));
                for(V A:{F.A,F.B,F.C})
                {
                    Points.Add(Vec(A)*100.);
                    Normals.Add(N);
                    UV.Add(FVector2D((A.X+A.Y)*2.,A.Z*2.));
                    Tangents.Emplace(T,false);
                }
                Indices.Add(K); Indices.Add(K+2); Indices.Add(K+1);
                ++Total;
            }
            if(Points.IsEmpty()) continue;
            Part->CreateMeshSection(Section,Points,Indices,Normals,UV,TArray<FColor>(),Tangents,false);
            Part->SetMaterial(Section++,Fabric[Dye-Ochre]);
        }
    }
    UE_LOG(LogTemp,Display,TEXT("Salt Echo: field kit %d triangles on %d joints"),Total,Joints.Num());
}
