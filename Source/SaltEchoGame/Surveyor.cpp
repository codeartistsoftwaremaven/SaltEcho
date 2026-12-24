#include "EchoGameMode.h"
#include "SaltEchoHarbor.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ASurveyor::ASurveyor()
{
    PrimaryActorTick.bCanEverTick=true;
    bUseControllerRotationYaw=false;
    GetCapsuleComponent()->InitCapsuleSize(38.f,92.f);
    GetCharacterMovement()->bOrientRotationToMovement=true;
    GetCharacterMovement()->RotationRate=FRotator(0,480,0);
    GetCharacterMovement()->MaxStepHeight=32;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Round(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Square(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Tube(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    auto Body=[&](USceneComponent* Parent,UStaticMesh* Shape,FVector At,FVector Size,int Color)
    {
        FName Label(*FString::Printf(TEXT("Gear%d"),Parts.Num()));
        auto* Part=CreateDefaultSubobject<UStaticMeshComponent>(Label);
        Part->SetupAttachment(Parent);
        Part->SetStaticMesh(Shape);
        Part->SetRelativeLocation(At);
        Part->SetRelativeScale3D(Size*.01);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->ComponentTags.Add(FName(*FString::FromInt(Color)));
        Parts.Add(Part);
    };
    // An articulated stand-in. Local +X faces the gate, feet at -92 cm.
    auto* Core=GetCapsuleComponent();
    Body(Core,Round.Object,{0,0,26},{35,49,72},0);
    Body(Core,Tube.Object,{0,0,3},{34,44,10},1);
    Body(Core,Round.Object,{-3,0,54},{41,49,23},3);
    Body(Core,Round.Object,{2,0,69},{31,32,37},1);
    Body(Core,Round.Object,{12,0,69},{17,30,17},4);
    Body(Core,Round.Object,{1,0,79},{33,34,19},3);
    Body(Core,Square.Object,{-20,0,27},{23,37,48},2);
    Body(Core,Round.Object,{-22,0,49},{23,41,17},1);
    Body(Core,Square.Object,{-32,0,23},{7,30,25},1);
    Body(Core,Square.Object,{-36,0,31},{1,24,3},5);
    Body(Core,Tube.Object,{-25,-21,44},{3,3,68},1);
    Body(Core,Tube.Object,{-25,-21,79},{8,8,4},5);
    for (int S : {-1,1})
    {
        auto Joint=[&](USceneComponent* Parent,FVector Offset)
        {
            FName Label(*FString::Printf(TEXT("Joint%d"),Joints.Num()));
            auto* Pivot=CreateDefaultSubobject<USceneComponent>(Label);
            Pivot->SetupAttachment(Parent);
            Pivot->SetRelativeLocation(Offset);
            Joints.Add(Pivot);
            return Pivot;
        };
        auto* Hip=Joint(Core,{0,S*11.,-2});
        auto* Knee=Joint(Hip,{0,0,-40});
        auto* Arm=Joint(Core,{0,S*23.,44});
        auto* Elbow=Joint(Arm,{0,0,-28});
        Body(Hip,Round.Object,{0,0,-18},{23,20,55},2);
        Body(Knee,Round.Object,{0,0,-18},{18,17,47},2);
        Body(Knee,Round.Object,{5,0,-41},{33,18,16},1);
        Body(Arm,Round.Object,{0,0,-12},{18,17,40},0);
        Body(Arm,Tube.Object,{0,0,-15},{18,18,3},5);
        Body(Elbow,Round.Object,{0,0,-13},{16,15,38},0);
        Body(Elbow,Round.Object,{1,0,-31},{14,12,19},1);
    }
}

void ASurveyor::BeginPlay()
{
    Super::BeginPlay();
    if (auto* Mode=GetWorld()->GetAuthGameMode<AEchoGameMode>()) Site=Mode->Harbor;
    const FLinearColor Ink[]={{.89f,.147f,.028f},{.029f,.026f,.023f},{.094f,.10f,.082f},
        {.415f,.060f,.014f},{.021f,.12f,.14f},{.91f,.72f,.44f}};
    for (auto& Part:Parts)
    {
        auto* MI=Part->CreateDynamicMaterialInstance(0);
        if (MI) MI->SetVectorParameterValue(TEXT("Color"),Ink[FCString::Atoi(*Part->ComponentTags[0].ToString())]);
    }
}
