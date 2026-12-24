#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HarborLogic.h"
#include "SaltEchoHarbor.generated.h"

class APawn;
class UAudioComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class UProceduralMeshComponent;
class UStaticMesh;
namespace SaltScene { struct Mesh; }

UCLASS()
class SALTECHO_API ASaltEchoHarbor : public AActor
{
    GENERATED_BODY()
public:
    ASaltEchoHarbor();
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    const SaltHarbor::Sequence& State() const { return Story; }
    bool StreamPaused=false, StreamRing=false;
    void StreamReset();
    FString Caption() const;
    FVector FerryPosition() const;
protected:
    virtual void BeginPlay() override;
private:
    UPROPERTY() TObjectPtr<UMaterialInterface> Base;
    UPROPERTY() TObjectPtr<UStaticMesh> Cube;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> Swatches;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Ferry;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Lake;
    UPROPERTY(Transient) TObjectPtr<UPointLightComponent> Glow;
    UPROPERTY(Transient) TObjectPtr<UInstancedStaticMeshComponent> Traces;
    TWeakObjectPtr<UAudioComponent> Voices[3];
    TArray<uint8> BellPCM,ReplyPCM;
    float Life[3]={};
    SaltHarbor::Sequence Story;
    SaltHarbor::Point Visitor{};
    double Age=0;
    bool InReach=false;
    bool HasWater=false, HasPalette=false;
#if WITH_EDITOR
    int32 SmokePhase=0, SmokeFirst=0, SmokeSecond=0;
    bool SmokeInput(APawn* Pawn);
    void FinishSmoke(bool Passed, const TCHAR* Detail);
#endif
    bool MapDrawn=false;
    void MakePalette();
    UProceduralMeshComponent* MakeMesh(const SaltScene::Mesh& Data);
    void LoadBells();
    void Strike(int32 Index, double LeadIn=0.);
    void ShowMemory();
    void ShowMap();
    void Stroke(FVector A,FVector B,double Radius);
};
