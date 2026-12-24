#include "EchoGameMode.h"
#include "SaltEchoHarbor.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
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
    World->SpawnActor<APlayerStart>(FVector(0,0,110),FRotator::ZeroRotator);
    Harbor=World->SpawnActor<ASaltEchoHarbor>(FVector::ZeroVector,FRotator::ZeroRotator);
    if (!Harbor) { ErrorMessage=TEXT("Cannot spawn Salt Echo harbor"); return; }
    // Dawn comes across the salt flats, raking the facade from the side.
    auto* Sun=NewObject<UDirectionalLightComponent>(Harbor);
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetWorldRotation(FRotator(-32.,32.,0.));
    Sun->SetIntensity(6.5f);
    Sun->SetLightColor(FLinearColor(1.f,.774f,.55f));
    Sun->SetAtmosphereSunLight(true);
    Sun->RegisterComponent();
    auto* Sky=NewObject<USkyAtmosphereComponent>(Harbor);
    Sky->RegisterComponent();
    auto* Dust=NewObject<UExponentialHeightFogComponent>(Harbor);
    Dust->SetFogDensity(.012f);
    Dust->SetFogHeightFalloff(.16f);
    Dust->SetFogInscatteringColor(FLinearColor(.456f,.506f,.58f));
    Dust->SetStartDistance(1100.f);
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
