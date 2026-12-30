#include "SaltEchoHarbor.h"
#include "HarborScene.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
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
    Base=Mat.Object;
}

void ASaltEchoHarbor::BeginPlay()
{
    Super::BeginPlay();
    FParse::Value(FCommandLine::Get(),TEXT("ShorePass="),ShorePass);
    int32 Pass=1;
    FParse::Value(FCommandLine::Get(),TEXT("PortKitPass="),Pass);
    auto* Ashlar=Pass?LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Harbor/PortKit/M_Ashlar.M_Ashlar"),nullptr,LOAD_NoWarn):nullptr;
    auto* Infill=Pass?LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Harbor/PortKit/M_Infill.M_Infill"),nullptr,LOAD_NoWarn):nullptr;
    auto* Copper=Pass?LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Harbor/PortKit/M_Copper.M_Copper"),nullptr,LOAD_NoWarn):nullptr;
    const bool Ready=Ashlar && Infill;
    UpperQuay=Ready && Pass==1;
    if(ShorePass>0) DressShore(Ready && Pass==1);
    MakePalette();
    if(UpperQuay){
        // The tower and the court share the FBX datum. Walkable treads
        // and blocking gate leaves are retained in the original terrain.
        if(auto* Lock=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Harbor/Ancient/SM_SaltCity.SM_SaltCity"),nullptr,LOAD_NoWarn)){
            TideLock=NewObject<UStaticMeshComponent>(this);
            TideLock->SetupAttachment(GetRootComponent());
            TideLock->SetStaticMesh(Lock);
            TideLock->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            TideLock->SetCanEverAffectNavigation(false);
            TideLock->SetRelativeLocation(FVector(6400.,0.,0.));
            TideLock->RegisterComponent();
        }
        if(auto* Sky=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Harbor/Ancient/M_Dawn.M_Dawn"),nullptr,LOAD_NoWarn)){
            SaltScene::Mesh Vault;
            Vault.Brick({0,0,0},{4200.,4200.,4200.},SaltScene::Snow);
            HighCloud=MakeMesh(Vault);
            HighCloud->SetMaterial(SaltScene::Snow,Sky);
            HighCloud->SetCastShadow(false);
        }
        UE_LOG(LogTemp,Display,TEXT("SALT_CITY gate=%d cloud=%d"),TideLock?1:0,HighCloud?1:0);
    }
    {
        SaltScene::Mesh Site,Port;
        bool GuardFoot=true;
#if !UE_BUILD_SHIPPING
        // Compare identical visuals on a disposable wall replay.
        GuardFoot=!(FParse::Param(FCommandLine::Get(),TEXT("SaltEchoFirstPlay")) &&
                    FParse::Param(FCommandLine::Get(),TEXT("SaltWallTest")) &&
                    FParse::Param(FCommandLine::Get(),TEXT("SaltBareFooting")));
#endif
        Site.BuildHarbor(Ready?&Port:nullptr,Pass==2,GuardFoot);
        auto* Footwall=MakeMesh(Site);
        // The natural shale and the quarry blocks above it share a source
        // stone. Preserve the separate 8 m salt mesh, mortar and wood maps.
        if(Ready && Pass!=2)Footwall->SetMaterial(SaltScene::Shale,Ashlar);
        if(Ready){
            auto* Part=MakeMesh(Port);
            // These planks share the same grain, wear and roughness as the
            // timber in the flooded homes. Keep the ropes on their own slot.
            auto* Boards=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Harbor/Quarter/M_Boards.M_Boards"),nullptr,LOAD_NoWarn);
            if(Boards)Part->SetMaterial(SaltScene::Timber,Boards);
            UE_LOG(LogTemp,Display,TEXT("SALT_QUAY boards=%s"),Boards?TEXT("M_Boards"):TEXT("fallback"));
            Part->SetMaterial(SaltScene::Sandstone,Ashlar);
            Part->SetMaterial(SaltScene::Shale,Infill);
            auto* Courses=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Harbor/PortKit/M_Coursed.M_Coursed"),nullptr,LOAD_NoWarn);
            Part->SetMaterial(SaltScene::Coursed,Courses?Courses:Infill);
            UE_LOG(LogTemp,Display,TEXT("SALT_QUAY wall=%s"),Courses?TEXT("Sandstone Blocks 04"):TEXT("infill"));
            if(Copper)Part->SetMaterial(SaltScene::Patina,Copper);
        }
        UE_LOG(LogTemp,Display,TEXT("SALT_COPPER %s"),Copper?TEXT("on"):TEXT("off"));
        UE_LOG(LogTemp,Display,TEXT("SALT_PORT %s pass=%d triangles=%d solids=%d"),
            Ready?TEXT("on"):(Pass?TEXT("fallback"):TEXT("off")),Pass,int(Port.Faces.size()),int(Site.Blocks.size()));
    }
    { SaltScene::Mesh Ship; Ship.BuildFerry(); Ferry=MakeMesh(Ship); }
    { SaltScene::Mesh Water; Water.BuildLake(); Lake=MakeMesh(Water); }
    Ferry->SetVisibility(false);
    Ferry->SetCastShadow(false);
    Lake->SetVisibility(false);
    Lake->SetCastShadow(false);
    Traces=NewObject<UProceduralMeshComponent>(this);
    Traces->SetupAttachment(RootComponent);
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
    if(auto* Parent=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Harbor/M_Echo.M_Echo")))
    {
        SaltDrift=NewObject<UProceduralMeshComponent>(this);
        SaltDrift->SetupAttachment(RootComponent);
        SaltDrift->SetCastShadow(false);
        SaltDrift->SetCanEverAffectNavigation(false);
        SaltDrift->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        auto* Dust=UMaterialInstanceDynamic::Create(Parent,this);
        Dust->SetVectorParameterValue(TEXT("Color"),FLinearColor(.94f,.76f,.53f));
        Dust->SetScalarParameterValue(TEXT("Reveal"),.24f);
        Dust->SetScalarParameterValue(TEXT("Power"),1.36f);
        SaltDrift->SetMaterial(0,Dust);
        SaltDrift->RegisterComponent();
        Drift();
    }
    BuildBasin();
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
    if (StreamPaused) { StreamRing=false; return; }
    const bool Calling=Basin.Inside && Basin.Signal.Time>=SaltBasin::Arrival::HornTime;
    if(Calling && !Sounded)Strike(3);
    if(!Calling && Sounded && Voices[3].IsValid())Voices[3]->Stop();
    Sounded=Calling;
    for (int32 I=0;I<UE_ARRAY_COUNT(Life);++I)
    {
        if (Life[I]<=0) continue;
        Life[I]-=DeltaSeconds;
        if (Life[I]<=0 && Voices[I].IsValid()) Voices[I]->Stop();
    }
    if(Basin.Inside){StreamRing=false;return;}
    Age+=DeltaSeconds;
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
    if(SaltDrift) Drift();
    InReach=FMath::Abs(Here.Z)<3.5;
    const bool Pressed=InReach && KeyPressed;
    const SaltHarbor::Events Signals=Story.Step(DeltaSeconds,Visitor,Pressed,StreamSeen);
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
        if (Signals.ReplyB) Strike(2);
    }
    if (Story.Sailing()) ShowMemory();
    else if (Ferry->IsVisible())
    {
        Ferry->SetVisibility(false);
        Lake->SetVisibility(false);
        Glow->SetIntensity(0);
        Traces->ClearAllMeshSections();
    }
    if (Story.Answer>=SaltHarbor::ReplyOne && !MapDrawn) ShowMap();
}

FString ASaltEchoHarbor::Caption() const
{
    using namespace SaltHarbor;
    if (Story.Answer>=0 && Story.Answer<CreditsEnd)
    {
        if (Story.Answer<ReplyOne) return TEXT("静候回声　·　移动或转向可取消俯视");
        if (Story.Answer<ReplyTwo) return TEXT("［ 山腹深处，第一声 ］");
        if (Story.Answer<FifthOn) return TEXT("［ 第二声 ］");
        if (Story.Answer<LiftAt+.6) return Story.Compared()?
            TEXT("和货架上一样。亮的是空的那一格。"):TEXT("右岸，最末一格亮了。");
        if (Story.Answer<Above) return TEXT("F　切换沙盘视角");
        if (Story.Answer<DockAt) return TEXT("");
        if (Story.Answer<Beyond+.58) return TEXT("这条航线，应该到这里为止。");
        if (Story.Answer<ChartEnd) return TEXT("");
        if (Story.Answer<Question) return TEXT("那里还有人。");
        if (Story.Answer<EndTitle) return TEXT("第五艘船，现在在哪里？");
        return TEXT("地表测绘完成。内钟旁，还有一座通往地下的升降台。");
    }
    if (Story.Answer<0 && InReach && Story.Near(Visitor,Inner))
        return TEXT("E     敲响船坞的钟");
    if (Story.Sailing() && Story.Voyage<3.5) return TEXT("头顶有船。按住 F 跟随");
    if (Story.Answer<0 && InReach && Story.Near(Visitor,Outer) && !Story.Sailing())
        return Story.HasRung?TEXT("E     再敲一次"):TEXT("E     拉动钟绳");
    if (Story.Reading==Relief) return TEXT("两人抬着一枚船牌。架上五槽，只有四枚铜片。");
    if (Story.Reading==Gauge) return (Story.Notes & Relief)?
        TEXT("和铜片上同一个船徽。水位刻度一直伸进盐壳里。"):TEXT("船徽下的刻度，一直延伸到盐壳里。");
    if (Story.Reading==Station) return Story.Compared()?
        TEXT("从货架到船坞，空的始终是第五格。"):TEXT("四枚船牌。第五格里，连铜锈也没有。");
    if (InReach)
    {
        switch (Inspectable(Visitor))
        {
        case Relief: return TEXT("E　观察搬运浮雕与货架");
        case Gauge: return TEXT("E　辨认水位标上的船徽");
        case Station: return TEXT("E　查看船坞的船牌");
        default: break;
        }
    }
    if (Story.Answer>=CreditsEnd && Distance(Visitor,Inner)<7.)
        return TEXT("F　切换沙盘视角");
    if (Age<5) return TEXT("昆仑山北麓    /    退水后第 17 日");
    if (Age<11 && !Story.HasRung) return TEXT("测绘任务    ·    找到旧船坞");
    return TEXT("");
}

void ASaltEchoHarbor::StreamReset()
{
    for (auto& Voice:Voices) if (Voice.IsValid()) Voice->Stop();
    Story=SaltHarbor::Sequence{};
    Basin=StoryBasin=SaltBasin::Control{};
    Sighted=false;
    Age=0;
    StreamRing=InReach=MapDrawn=false;
    Ferry->SetVisibility(false);
    Lake->SetVisibility(false);
    Glow->SetIntensity(0);
    Traces->ClearAllMeshSections();
}
