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
    UMaterialInterface* Stone=Material(TEXT("/Game/Harbor/M_Weathered.M_Weathered"));
    if (Stone) { UE_LOG(LogTemp,Display,TEXT("Salt Echo: weathered stone, bronze and evaporite")); }
    else Stone=Material(TEXT("/Game/Harbor/M_Strata.M_Strata"));
    if (!Stone) Stone=Material(TEXT("/Game/Harbor/M_Site.M_Site"));
    else { UE_LOG(LogTemp,Display,TEXT("Salt Echo: strata surface loaded")); }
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
        if(I==Bed && ShorePass>=2){
            if(auto* Crust=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Harbor/Shore/M_Evaporite.M_Evaporite"),nullptr,LOAD_NoWarn))
                Parent=Crust;
        }
        UMaterialInstanceDynamic* MI=UMaterialInstanceDynamic::Create(Parent?Parent:Base.Get(),this);
        const V C=Colors[I];
        MI->SetVectorParameterValue(TEXT("Color"),FLinearColor(C.X,C.Y,C.Z,1));
        const bool Metal=I==Bronze || I==Patina;
        const float Kind=I==Bed?0.f:((I==Salt || I==Snow)?3.f:(Metal?2.f:1.f));
        MI->SetScalarParameterValue(TEXT("Surface"),Kind);
        MI->SetScalarParameterValue(TEXT("Metal"),I==Bronze?.73f:(I==Patina?.31f:0.f));
        MI->SetScalarParameterValue(TEXT("Rough"),Metal?.38f:.83f);
        MI->SetScalarParameterValue(TEXT("Power"),I==Light?3.7f:(I==Hull?.34f:(I==Foam?.28f:(I==SaltScene::Lake?.72f:1.25f))));
        if (I==SaltScene::Lake) MI->SetScalarParameterValue(TEXT("Density"),.16f);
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
            const bool Plank=RepairPlank(F);
            const bool Flat=FMath::Abs(N.Z)>.7;
            const V UAxis=Plank?V{0,1,0}:FMath::Abs(N.X)>.7 && FMath::Abs(N.Z)<=.7?V{0,1,0}:V{1,0,0};
            const V VAxis=Plank && Flat?V{1,0,0}:FMath::Abs(N.Z)>.7?V{0,1,0}:V{0,0,1};
            const V Along=Normal(Cross(VAxis,N));
            const bool Flip=Dot(Along,UAxis)<0;
            const FVector T=Vec(Along*(Flip?-1.:1.));
            int32 K=Vertices.Num();
            for (V P : {F.A,F.B,F.C})
            {
                Vertices.Add(Vec(P)*100.);
                Normals.Add(Vec(N));
                if(Plank){
                    const V Map=PlankUV(F,P,Flat);
                    UV.Add(FVector2D(Map.X,Map.Y));
                }
                else if (FMath::Abs(N.Z)>.7) UV.Add(FVector2D(P.X,P.Y));
                else UV.Add(FVector2D(FMath::Abs(N.X)>.7?P.Y:P.X,P.Z));
                Tangents.Emplace(T,Flip);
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
    // Only the static harbor has walking solids. Keep ship and tide intangible.
    if (!Data.Blocks.empty())
    {
        TArray<FVector> Shell;
        TArray<int32> Triangles;
        for(const auto* Layer:{&Data.Faces,&Data.RetiredCamera})
        for (const Face& F:*Layer)
        {
            if (!CameraFace(F)) continue;
            const int32 I=Shell.Num();
            for (V P:{F.A,F.B,F.C}) Shell.Add(Vec(P)*100.);
            Triangles.Add(I); Triangles.Add(I+2); Triangles.Add(I+1);
        }
        UProceduralMeshComponent* Guard=NewObject<UProceduralMeshComponent>(this);
        Guard->SetupAttachment(RootComponent);
        Guard->SetHiddenInGame(true);
        Guard->SetVisibility(false);
        Guard->SetCastShadow(false);
        Guard->SetCanEverAffectNavigation(false);
        Guard->SetGenerateOverlapEvents(false);
        Guard->bUseAsyncCooking=false;
        Guard->bUseComplexAsSimpleCollision=true;
        Guard->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Guard->SetCollisionResponseToAllChannels(ECR_Ignore);
        Guard->SetCollisionResponseToChannel(ECC_Camera,ECR_Block);
        Guard->CreateMeshSection(0,Shell,Triangles,TArray<FVector>(),TArray<FVector2D>(),
            TArray<FColor>(),TArray<FProcMeshTangent>(),true);
        Guard->RegisterComponent();
        UE_LOG(LogTemp,Display,TEXT("Salt Echo: camera only %d triangles"),Triangles.Num()/3);
    }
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
