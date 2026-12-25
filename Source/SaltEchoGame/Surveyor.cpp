#include "EchoGameMode.h"
#include "SaltEchoHarbor.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "FieldKit.h"
#include "Engine/World.h"
#include "Misc/Paths.h"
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
    for (int I=0;I<SaltKit::JointCount;++I)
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
    HasField=FPaths::FileExists(FPaths::ProjectSavedDir()/TEXT("SaveGames/Field08.txt"));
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
        const int Tint=Fabric.Num()+Ochre;
        Mat->SetScalarParameterValue(TEXT("Rough"),Tint==Lens?.16f:Tint==Brass?.36f:.78f);
        Fabric.Add(Mat);
    }
    // Small stacked penumbras provide contact on the reflective bed even
    // when the moving surveyor steps into the shadow of the quay.
    if(auto* Veil=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Harbor/M_Echo.M_Echo")))
    {
        auto* Contact=NewObject<UProceduralMeshComponent>(this);
        Contact->SetupAttachment(GetCapsuleComponent());
        Contact->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Contact->SetCanEverAffectNavigation(false);
        Contact->SetCastShadow(false);
        auto* Wash=UMaterialInstanceDynamic::Create(Veil,this);
        Wash->SetVectorParameterValue(TEXT("Color"),FLinearColor(.008f,.012f,.018f));
        Wash->SetScalarParameterValue(TEXT("Power"),1.f);
        Wash->SetScalarParameterValue(TEXT("Reveal"),.086f);
        Contact->SetMaterial(0,Wash);
        TArray<FVector> Ground;
        TArray<int32> Index;
        for(int Layer=0;Layer<6;++Layer)
        {
            const int32 BaseIndex=Ground.Num();
            const double Z=-93.2+.065*Layer;
            Ground.Add(FVector(0,0,Z));
            for(int J=0;J<20;++J)
            {
                const double A=J*UE_PI*.1;
                Ground.Add(FVector((58.-6.2*Layer)*std::cos(A),(41.-4.2*Layer)*std::sin(A),Z));
                Index.Add(BaseIndex); Index.Add(BaseIndex+1+(J+1)%20); Index.Add(BaseIndex+1+J);
            }
        }
        Contact->CreateMeshSection(0,Ground,Index,TArray<FVector>(),TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>(),false);
        Contact->RegisterComponent();
    }
    auto* FadeBase=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Harbor/M_Echo.M_Echo"));
    const Gear Kit;
    int32 Total=0;
    auto Vec=[](V A){return FVector(A.X,A.Y,A.Z);};
    for (int I=0;I<SaltKit::JointCount;++I)
    {
        auto* Part=CastChecked<UProceduralMeshComponent>(Joints[I].Get());
        int Section=0;
        for (int Dye=Ochre;Dye<DyeEnd;++Dye)
        {
            TArray<FVector> Points,Normals;
            TArray<int32> Indices;
            TArray<FVector2D> UV;
            TArray<FProcMeshTangent> Tangents;
            // Smooth only matching cloth panels. Different dyes keep their
            // seams, and hard corners retain the original face normal.
            TMap<FVector,FVector> Panel;
            for(const Face& F:Kit.Pieces[I].Faces){
                if(F.Tone!=Dye) continue;
                const FVector Vn=Vec(Normal(Cross(F.B-F.A,F.C-F.A)));
                for(V A:{F.A,F.B,F.C}) Panel.FindOrAdd(Vec(A),FVector::ZeroVector)+=Vn;
            }
            for(const Face& F:Kit.Pieces[I].Faces)
            {
                if(F.Tone!=Dye) continue;
                const int32 K=Points.Num();
                const FVector N=Vec(Normal(Cross(F.B-F.A,F.C-F.A)));
                const FVector T=Vec(Normal(F.B-F.A));
                for(V A:{F.A,F.B,F.C})
                {
                    Points.Add(Vec(A)*100.);
                    const FVector Smooth=Panel.FindChecked(Vec(A)).GetSafeNormal();
                    const FVector NS=FVector::DotProduct(Smooth,N)>.62?(N*.22+Smooth*.78).GetSafeNormal():N;
                    Normals.Add(NS);
                    UV.Add(FVector2D((A.X+A.Y)*2.,A.Z*2.));
                    Tangents.Emplace((T-NS*FVector::DotProduct(NS,T)).GetSafeNormal(),false);
                }
                Indices.Add(K); Indices.Add(K+2); Indices.Add(K+1);
                ++Total;
            }
            if(Points.IsEmpty()) continue;
            Part->CreateMeshSection(Section,Points,Indices,Normals,UV,TArray<FColor>(),Tangents,false);
            Part->SetMaterial(Section++,Fabric[Dye-Ochre]);
            OpaqueKit.Add(Fabric[Dye-Ochre]);
            if(FadeBase){
                auto* Veil=UMaterialInstanceDynamic::Create(FadeBase,this);
                const V C=Dyes[Dye-Ochre]*(1./255.);
                Veil->SetVectorParameterValue(TEXT("Color"),FLinearColor(C.X*C.X,C.Y*C.Y,C.Z*C.Z));
                Veil->SetScalarParameterValue(TEXT("Power"),.38f);
                Veils.Add(Veil);
            }
        }
    }
    UE_LOG(LogTemp,Display,TEXT("Salt Echo: field kit %d triangles on %d joints"),Total,Joints.Num());
}

// Fade only the local field kit when the camera is squeezed against it.
// The optical view and the cliff walk use the same visibility decision.
void ASurveyor::SetNearVisibility(float Amount)
{
    Amount=FMath::Clamp(Amount,0.f,1.f);
    if(FMath::Abs(Amount-BodyAlpha)<.003f && Amount>0.f && Amount<1.f) return;
    if(BodyAlpha==Amount) return;
    if(Veils.Num()!=OpaqueKit.Num()) Amount=Amount<.5f?0.f:1.f;
    const bool Blended=Amount>0.f && Amount<1.f;
    const bool WasBlended=BodyAlpha>0.f && BodyAlpha<1.f;
    if(Blended) for(auto& Veil:Veils)
        Veil->SetScalarParameterValue(TEXT("Reveal"),Amount*Amount*.67f);
    if(Blended!=WasBlended){
        int Index=0;
        for(auto& Joint:Joints){
            auto* Part=CastChecked<UProceduralMeshComponent>(Joint.Get());
            for(int J=0;J<Part->GetNumSections();J++,Index++)
                Part->SetMaterial(J,Blended?Veils[Index].Get():OpaqueKit[Index].Get());
        }
    }
    if(Amount==0.f || BodyAlpha<=0.f)
        for(auto& Joint:Joints) Joint->SetVisibility(Amount>0.f);
    BodyAlpha=Amount;
}
