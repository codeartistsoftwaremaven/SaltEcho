#include "SaltEchoHarbor.h"
#include "HarborScene.h"
#include "Components/AudioComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

ASaltEchoHarbor::ASaltEchoHarbor()
{
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Origin")));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Mat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Shape(TEXT("/Engine/BasicShapes/Cube.Cube"));
    Base=Mat.Object;
    Cube=Shape.Object;
}

void ASaltEchoHarbor::BeginPlay()
{
    Super::BeginPlay();
    MakePalette();
    { SaltScene::Mesh Site; Site.BuildHarbor(); MakeMesh(Site); }
    { SaltScene::Mesh Ship; Ship.BuildFerry(); Ferry=MakeMesh(Ship); }
    { SaltScene::Mesh Water; Water.BuildLake(); Lake=MakeMesh(Water); }
    Ferry->SetVisibility(false);
    Ferry->SetCastShadow(false);
    Lake->SetVisibility(false);
    Lake->SetCastShadow(false);
    Traces=NewObject<UInstancedStaticMeshComponent>(this);
    Traces->SetupAttachment(RootComponent);
    Traces->SetStaticMesh(Cube);
    Traces->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Traces->SetCanEverAffectNavigation(false);
    Traces->SetMaterial(0,Swatches[SaltScene::Light]);
    Traces->SetCastShadow(false);
    Traces->RegisterComponent();
    Glow=NewObject<UPointLightComponent>(this);
    Glow->SetupAttachment(RootComponent);
    Glow->SetLightColor(FLinearColor(.065f,.77f,1.f));
    Glow->SetIntensity(0);
    Glow->SetCastShadows(false);
    Glow->SetAttenuationRadius(1500);
    Glow->RegisterComponent();
    LoadBells();
#if WITH_EDITOR
    if (FParse::Param(FCommandLine::Get(),TEXT("SaltEchoSmoke"))) SmokePhase=1;
#endif
}

void ASaltEchoHarbor::EndPlay(const EEndPlayReason::Type Reason)
{
    for (auto& Voice:Voices) if (Voice.IsValid()) Voice->Stop();
    Super::EndPlay(Reason);
}

void ASaltEchoHarbor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (StreamPaused) return;
    Age+=DeltaSeconds;
    for (int32 I=0;I<3;++I)
    {
        if (Life[I]<=0) continue;
        Life[I]-=DeltaSeconds;
        if (Life[I]<=0 && Voices[I].IsValid()) Voices[I]->Stop();
    }
    APlayerController* PC=UGameplayStatics::GetPlayerController(this,0);
    if (!PC || !PC->GetPawn()) return;
    bool KeyPressed=PC->WasInputKeyJustPressed(EKeys::E);
    KeyPressed|=StreamRing;
    StreamRing=false;
#if WITH_EDITOR
    if (SmokePhase!=0) KeyPressed=SmokeInput(PC->GetPawn());
#endif
    const FVector Here=GetActorTransform().InverseTransformPosition(PC->GetPawn()->GetActorLocation())/100.;
    Visitor={Here.X,Here.Y};
    InReach=FMath::Abs(Here.Z)<3.5;
    const bool Pressed=InReach && KeyPressed;
    const SaltHarbor::Events Signals=Story.Step(DeltaSeconds,Visitor,Pressed);
#if WITH_EDITOR
    if (SmokePhase!=0)
    {
        SmokeFirst+=int32(Signals.ReplyA);
        SmokeSecond+=int32(Signals.ReplyB);
    }
    else
#endif
    {
        if (Signals.Ring) Strike(0);
        if (Signals.ReplyA) Strike(1);
        if (Signals.ReplyB) Strike(2,Signals.SecondDelay());
    }
    if (Story.Sailing()) ShowMemory();
    else if (Ferry->IsVisible())
    {
        Ferry->SetVisibility(false);
        Lake->SetVisibility(false);
        Glow->SetIntensity(0);
        Traces->ClearInstances();
    }
    if (Story.Answer>=SaltHarbor::ReplyOne && !MapDrawn) ShowMap();
}

FString ASaltEchoHarbor::Caption() const
{
    using namespace SaltHarbor;
    if (Story.Answer>=0)
    {
        if (Story.Answer<ReplyOne) return TEXT("");
        if (Story.Answer<ReplyTwo) return TEXT("［ 山腹深处，第一声 ］");
        if (Story.Answer<4.45) return TEXT("［ 第二声 ］");
        if (Story.Answer<ChartEnd) return TEXT("");
        if (Story.Answer<EndTitle) return TEXT("那里还有人。");
        if (Story.Answer<EndTitle+5) return TEXT("第一章  ·  最后一班渡船     完");
        return TEXT("");
    }
    if (InReach && Story.Near(Visitor,Inner)) return TEXT("E     敲响船坞的钟");
    if (Story.Sailing() && Story.Voyage<2.25) return TEXT("抬头看。");
    if (InReach && Story.Near(Visitor,Outer) && !Story.Sailing())
        return Story.HasRung?TEXT("E     再敲一次"):TEXT("E     拉动钟绳");
    if (InReach && !Story.Sailing() && Story.Near(Visitor,{15.4,-3.77}) && Visitor.X<16.7)
        return TEXT("五个凹槽。只有最后一个没有嵌铜。");
    if (InReach && Story.Near(Visitor,{51.2,24.43}) && Visitor.X<52.5)
        return TEXT("船徽下的刻度，一直延伸到盐壳里。");
    if (Age<5) return TEXT("昆仑山北麓    /    退水后第 17 日");
    if (Age<11 && !Story.HasRung) return TEXT("测绘任务    ·    找到旧船坞");
    return TEXT("");
}

void ASaltEchoHarbor::StreamReset()
{
    Story=SaltHarbor::Sequence{};
    Age=0;
    StreamRing=InReach=MapDrawn=false;
    Ferry->SetVisibility(false);
    Lake->SetVisibility(false);
    Glow->SetIntensity(0);
    Traces->ClearInstances();
}
