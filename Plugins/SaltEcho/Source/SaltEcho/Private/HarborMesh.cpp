#include "SaltEchoHarbor.h"
#include "HarborScene.h"
#include "Components/BoxComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

void ASaltEchoHarbor::MakePalette()
{
    using namespace SaltScene;
    auto Material=[](const TCHAR* Path) { return LoadObject<UMaterialInterface>(nullptr,Path); };
    UMaterialInterface* Stone=Material(TEXT("/Game/Harbor/M_Site.M_Site"));
    UMaterialInterface* Echo=Material(TEXT("/Game/Harbor/M_Echo.M_Echo"));
    UMaterialInterface* Tide=Material(TEXT("/Game/Harbor/M_Lake.M_Lake"));
    HasWater=Tide!=nullptr;
    HasPalette=Stone && Echo && Tide;
    if (!HasPalette)
    {
        UE_LOG(LogTemp, Warning, TEXT("Salt Echo: run Tools/Materials.py in the editor for the full palette and water."));
    }
    for (int32 I=0;I<SkinCount;++I)
    {
        UMaterialInterface* Parent=I==SaltScene::Lake ? Tide : (I>=Light && I<=Foam ? Echo : Stone);
        UMaterialInstanceDynamic* MI=UMaterialInstanceDynamic::Create(Parent?Parent:Base.Get(),this);
        const V C=Colors[I];
        MI->SetVectorParameterValue(TEXT("Color"),FLinearColor(C.X,C.Y,C.Z,1));
        const bool Metal=I==Bronze || I==Patina;
        MI->SetScalarParameterValue(TEXT("Metal"),Metal?.68f:0.f);
        MI->SetScalarParameterValue(TEXT("Rough"),Metal?.38f:.83f);
        MI->SetScalarParameterValue(TEXT("Power"),I==Light?3.7f:(I==Hull?.34f:(I==Foam?.59f:1.3f)));
        Swatches.Add(MI);
    }
}

UProceduralMeshComponent* ASaltEchoHarbor::MakeMesh(const SaltScene::Mesh& Data)
{
    using namespace SaltScene;
    auto Vec=[](V A){return FVector(A.X,A.Y,A.Z);};
    UProceduralMeshComponent* Part=NewObject<UProceduralMeshComponent>(this);
    Part->SetupAttachment(RootComponent);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetCanEverAffectNavigation(false);
    for (int32 I=0;I<SkinCount;++I)
    {
        if (I==SaltScene::Lake && !HasWater) continue;
        TArray<FVector> Vertices,Normals;
        TArray<FVector2D> UV;
        TArray<int32> Indices;
        TArray<FColor> Shades;
        TArray<FProcMeshTangent> Tangents;
        for (const Face& F:Data.Faces)
        {
            if (F.Tone!=I) continue;
            const V N=Normal(Cross(F.B-F.A,F.C-F.A));
            FVector T=Vec(Normal(F.B-F.A));
            int32 K=Vertices.Num();
            for (V P : {F.A,F.B,F.C})
            {
                Vertices.Add(Vec(P)*100.);
                Normals.Add(Vec(N));
                UV.Add(FVector2D(P.X+.61*P.Y,P.Z+.87*P.Y));
                Tangents.Emplace(T,false);
                uint8 Shade=uint8(FMath::Clamp(255.*F.Shade,0.,255.));
                Shades.Emplace(Shade,Shade,Shade,255);
            }
            Indices.Add(K); Indices.Add(K+2); Indices.Add(K+1);
        }
        if (Vertices.IsEmpty()) continue;
        Part->CreateMeshSection(I,Vertices,Indices,Normals,UV,Shades,Tangents,false);
        Part->SetMaterial(I,Swatches[I]);
    }
    Part->RegisterComponent();
    for (auto B:Data.Blocks)
    {
        UBoxComponent* Box=NewObject<UBoxComponent>(this);
        Box->SetupAttachment(RootComponent);
        Box->InitBoxExtent(Vec(B.Size)*50.);
        Box->SetRelativeLocation(Vec(B.Center)*100.);
        Box->SetCollisionProfileName(TEXT("BlockAll"));
        Box->SetGenerateOverlapEvents(false);
        Box->SetCanEverAffectNavigation(false);
        Box->RegisterComponent();
    }
    return Part;
}
