#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HarborLogic.h"
#include "LostBasin.h"
#include "SaltEchoHarbor.generated.h"

class APawn;
class UInstancedStaticMeshComponent;
class UBoxComponent;
class UAudioComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class USpotLightComponent;
class UDirectionalLightComponent;
class UProceduralMeshComponent;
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
    SaltBasin::Control Basin,StoryBasin;
    void Lighting(const FVector& Eye,const FRotator& Direction,float Narrow);
    void FieldSound(int Id,const FVector& At){FoleyAt=At;Strike(Id+3);}
    bool Sighted=false;
    bool UpperQuay=false;
    bool StreamPaused=false, StreamRing=false;
    int StreamSeen=2;
    void StreamReset();
    FString Caption() const;
    FVector FerryPosition() const;
protected:
    virtual void BeginPlay() override;
private:
    void BuildBasin();
    TMap<TWeakObjectPtr<UDirectionalLightComponent>,float> Daylight;
    bool Below=false;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> StairGrille;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> WaterGate;
    UPROPERTY(Transient) TObjectPtr<UBoxComponent> StairStop;
    UPROPERTY(Transient) TObjectPtr<UBoxComponent> SealStop;
    UPROPERTY(Transient) TArray<TObjectPtr<UProceduralMeshComponent>> DepthParts;
    UPROPERTY(Transient) TArray<TObjectPtr<UPointLightComponent>> Pools;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> Lines;
    UPROPERTY(Transient) TObjectPtr<USpotLightComponent> Torch;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Meter;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Wheel;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Crest;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Phantom;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Breakers;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Mooring;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> TidePane;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Spindle;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Hoarfrost;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Warp;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> GhostDrive;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> MovingShuttle;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> MillWheel;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> MillTeeth;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> MillReed;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> MillDust;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> BluePennant;
    UPROPERTY() TObjectPtr<UMaterialInterface> Base;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> Swatches;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Ferry;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Lake;
    UPROPERTY(Transient) TObjectPtr<UPointLightComponent> Glow;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Traces;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> SaltDrift;
    TArray<FVector> Grains;
    void Drift();
    TArray<FVector> TraceVertices;
    TArray<int32> TraceIndices;
    void FlushStrokes();
    TWeakObjectPtr<UAudioComponent> Voices[10];
    FVector FoleyAt=FVector::ZeroVector;
    TArray<uint8> Footage[6];
    TArray<uint8> BellPCM,ReplyPCM,HornPCM;
    bool Sounded=false;
    float Life[10]={};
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
    int32 ShorePass=2;
    UPROPERTY(Transient) TObjectPtr<class UStaticMeshComponent> TideLock;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> HighCloud;
    UPROPERTY(Transient) TArray<TObjectPtr<UInstancedStaticMeshComponent>> ShoreGroups;
    UPROPERTY(Transient) TArray<TObjectPtr<UInstancedStaticMeshComponent>> CellarGroups;
    UPROPERTY(Transient) TObjectPtr<UInstancedStaticMeshComponent> MillStones;
    bool BasketReady=false;
    void DressShore(bool Footing,bool Rebuilt,bool Sea,bool Patina);
    void MakePalette();
    UProceduralMeshComponent* MakeMesh(const SaltScene::Mesh& Data);
    void LoadBells();
    void Strike(int32 Index);
    void ShowMemory();
    void ShowMap();
    void Stroke(FVector A,FVector B,double Radius);
};
