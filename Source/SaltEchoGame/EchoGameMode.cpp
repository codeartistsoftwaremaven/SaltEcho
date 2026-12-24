#include "EchoGameMode.h"
#include "ViewportStream.h"
#include "SaltEchoHarbor.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"

AEchoGameMode::AEchoGameMode()
{
    DefaultPawnClass=ASurveyor::StaticClass();
    HUDClass=AEchoHUD::StaticClass();
}

void AEchoGameMode::InitGame(const FString& MapName,const FString& Options,FString& ErrorMessage)
{
    Super::InitGame(MapName,Options,ErrorMessage);
    UWorld* World=GetWorld();
    World->SpawnActor<APlayerStart>(FVector(SaltHarbor::Start.X*100.,SaltHarbor::Start.Y*100.,110),FRotator(0,SaltHarbor::StartYaw,0));
    Harbor=World->SpawnActor<ASaltEchoHarbor>(FVector::ZeroVector,FRotator::ZeroRotator);
    if (!Harbor) { ErrorMessage=TEXT("Cannot spawn Salt Echo harbor"); return; }
    // Dawn comes across the salt flats, raking the facade from the side.
    auto* Sun=NewObject<UDirectionalLightComponent>(Harbor);
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetWorldRotation(FRotator(-19.,-43.,0.));
    Sun->SetIntensity(8.6f);
    Sun->SetLightColor(FLinearColor(1.f,.774f,.55f));
    Sun->SetAtmosphereSunLight(true);
    Sun->RegisterComponent();
    // A cool bounce from the salt flat keeps the pack readable in deep shade.
    auto* Bounce=NewObject<UDirectionalLightComponent>(Harbor);
    Bounce->SetMobility(EComponentMobility::Movable);
    Bounce->SetWorldRotation(FRotator(-46.,17.,0.));
    Bounce->SetIntensity(1.46f);
    Bounce->SetLightColor(FLinearColor(.57f,.74f,1.f));
    Bounce->SetCastShadows(false);
    Bounce->RegisterComponent();
    // The pale lake floor returns cool light into west-facing shadows.
    auto* Ground=NewObject<UDirectionalLightComponent>(Harbor);
    Ground->SetMobility(EComponentMobility::Movable);
    Ground->SetWorldRotation(FRotator(13.,141.,0.));
    Ground->SetIntensity(.88f);
    Ground->SetLightColor(FLinearColor(.59f,.74f,.91f));
    Ground->SetCastShadows(false);
    Ground->RegisterComponent();
    auto* Well=NewObject<UPointLightComponent>(Harbor);
    Well->SetMobility(EComponentMobility::Movable);
    Well->SetWorldLocation(FVector(9280,3060,825));
    Well->SetLightColor(FLinearColor(.51f,.78f,1.f));
    Well->SetIntensity(32100.f);
    Well->SetAttenuationRadius(1930);
    Well->SetCastShadows(false);
    Well->RegisterComponent();
    auto* Sky=NewObject<USkyAtmosphereComponent>(Harbor);
    Sky->RegisterComponent();
    auto* Dust=NewObject<UExponentialHeightFogComponent>(Harbor);
    Dust->SetFogDensity(.032f);
    Dust->SetVolumetricFog(true);
    Dust->SetVolumetricFogDistance(14500.f);
    Dust->SetVolumetricFogScatteringDistribution(.52f);
    Dust->SetVolumetricFogExtinctionScale(1.42f);
    Dust->SetVolumetricFogAlbedo(FColor(226,217,203));
    Dust->SetFogHeightFalloff(.42f);
    Dust->SetFogInscatteringColor(FLinearColor(.50f,.565f,.635f));
    Dust->SetStartDistance(730.f);
    Dust->RegisterComponent();
    auto* Fill=NewObject<USkyLightComponent>(Harbor);
    Fill->SetMobility(EComponentMobility::Movable);
    Fill->SetIntensity(.82f);
    Fill->RegisterComponent();
    Fill->RecaptureSky();
}

void AEchoHUD::DrawHUD()
{
    Super::DrawHUD();
    if (SaltViewport::Enabled()) return; // HTML captions share the captured frame header.
    AEchoGameMode* Mode=GetWorld()->GetAuthGameMode<AEchoGameMode>();
    if (!Canvas || !GEngine || !Mode || !Mode->Harbor) return;
    const FString Caption=Mode->Harbor->Caption();
    if (Caption.IsEmpty()) return;
    UFont* Font=GEngine->GetLargeFont();
    float W=0,H=0;
    const float Scale=FMath::Clamp(Canvas->SizeY/850.f,.78f,2.f);
    GetTextSize(Caption,W,H,Font,Scale);
    const float X=(Canvas->SizeX-W)*.5f,Y=Canvas->SizeY*.846f;
    DrawRect(FLinearColor(.008f,.014f,.021f,.64f),X-22*Scale,Y-10*Scale,W+44*Scale,H+20*Scale);
    DrawRect(FLinearColor(.95f,.64f,.34f,.84f),X-22*Scale,Y-10*Scale,2*Scale,H+20*Scale);
    DrawText(Caption,FLinearColor(.99f,.916f,.77f),X,Y,Font,Scale);
}
