#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "FerryCamera.h"
#include "EchoGameMode.generated.h"

class ASaltEchoHarbor;
class UStaticMeshComponent;

UCLASS()
class AEchoGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AEchoGameMode();
    virtual void InitGame(const FString& MapName,const FString& Options,FString& ErrorMessage) override;
    UPROPERTY(Transient) TObjectPtr<ASaltEchoHarbor> Harbor;
};

UCLASS()
class ASurveyor : public ACharacter
{
    GENERATED_BODY()
public:
    ASurveyor();
    virtual void Tick(float DeltaSeconds) override;
    virtual void CalcCamera(float DeltaTime,FMinimalViewInfo& OutResult) override;
protected:
    virtual void BeginPlay() override;
private:
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Parts;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Joints;
    TWeakObjectPtr<ASaltEchoHarbor> Site;
    float Stride=0, Pitch=5, Yaw=float(SaltHarbor::StartYaw);
    SaltHarbor::FerryLook Guide;
    float Shoulder=76, ArmFraction=1;
    int32 LastPacket=0, LastX=0, LastY=0, LastBell=0, LastReset=0;
    double LastContact=-1.;
    int32 PollStream(float& DX, float& DY);
    void ReportStream(float DeltaSeconds, float Weight);
};

UCLASS()
class AEchoHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
