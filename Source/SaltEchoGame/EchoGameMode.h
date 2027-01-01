#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "FerryCamera.h"
#include "BowSurvey.h"
#include "CheckpointQueue.h"
#include "EchoGameMode.generated.h"

class ASaltEchoHarbor;
class UMaterialInstanceDynamic;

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
    FString FieldCaption() const;
    bool ReadingNotes() const {return Journal;}
    const SaltSurvey::Station& Survey() const { return Bow; }
    virtual void Tick(float DeltaSeconds) override;
    virtual void CalcCamera(float DeltaTime,FMinimalViewInfo& OutResult) override;
protected:
    virtual void BeginPlay() override;
private:
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Joints;
    TWeakObjectPtr<ASaltEchoHarbor> Site;
    float PreviousGait=0, Stride=0, Pitch=5, Yaw=float(SaltHarbor::StartYaw);
    SaltSurvey::Station Bow;
    float HarborFocus=0.f, LookBearing=-18.96f, LookElevation=6.7f;
    bool ViewingGate=false;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> OpaqueKit;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> Veils;
    void SetNearVisibility(float Amount);
    // Retain bind data only for deformable sleeve and trouser panels.
    struct FPanelSkin
    {
        int32 Bone=0,Section=0;
        TArray<FVector> Rest,Normals,Posed,Lighting;
        TArray<double> ParentWeight;
        FQuat Previous=FQuat::Identity;
    };
    TArray<FPanelSkin> Flexible;
    void SkinClothing();
    UPROPERTY(Transient) TObjectPtr<class UPoseableMeshComponent> Lin;
    TArray<FTransform> BindLin,PoseLin;
    double GloveError=-1.;
    TArray<int32> Drivers;
    float LensTime=0.f;
    bool QuayLens=false;
    float QuayPitch=0.f;
    bool LoadLin();
    void AnimateLin(float Dt,float Weight,float Study,bool Scope);
    float BodyAlpha=-1.f,PanelTime=0.f;
    bool FacingPlates=false,ReadPlates=false;
    bool VaultHeld=false,StreamVault=false,StreamChart=false,FacingRunes=false;
    int32 ActionCursor=0;
    bool Journal=false,HasField=false,FirstPlay=false;
    TCheckpointQueue<FString> FieldQueue;
    bool CanResume() const {return HasField || FieldQueue.Dirty();}
    void FlushField();
    double DripTime=0.;
    int LastBeat=-1;
    float PackTilt=0.f,PackRate=0.f;
    void RecordField();
    bool ResumeField();
    double Pace=0.,Exertion=0.;
    int SoundCount=0,SoundType=0;
    float Haul=-1.f;
    FVector GrabFrom=FVector::ZeroVector;
    bool ClimbingUp=true;
    void CanalStep(float Dt,bool Use,float Side);
    FVector ReturnTo=FVector::ZeroVector;
    FRotator ReturnLook=FRotator::ZeroRotator;
    void SwitchDepth(bool Enter,bool Preview=false);
    float StepSide=0;
    bool SurveyPress=false;
    FVector LastFoot=FVector::ZeroVector;
    void LeaveStation();
    void Traverse(float Dt,bool Press,bool Scope,float DX,float DY);
    SaltHarbor::FerryLook Guide;
    SaltHarbor::ChartLook ChartView;
    static constexpr float ArmLength=400.f, Shoulder=76.f;
    float ArmFraction=1;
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
