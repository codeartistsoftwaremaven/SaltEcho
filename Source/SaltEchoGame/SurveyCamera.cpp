#include "EchoGameMode.h"
#include "SaltEchoHarbor.h"
#include "Camera/CameraTypes.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

void ASurveyor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    APlayerController* PC=Cast<APlayerController>(GetController());
    if (!PC) return;
    float DX=0,DY=0;
    PC->GetInputMouseDelta(DX,DY);
    static const bool Cloud=FParse::Param(FCommandLine::Get(),TEXT("SaltEchoStream"));
    const int32 Keys=Cloud ? PollStream(DX,DY) : 0;
    const bool Sailing=Site.IsValid() && Site->State().Sailing();
    if (Sailing && !PreviousVoyage) Tracking=true;
    PreviousVoyage=Sailing;
    if (!Sailing || FMath::Abs(DX)+FMath::Abs(DY)>.3f) Tracking=false;
    Yaw=FRotator::NormalizeAxis(Yaw+DX*.155f);
    Pitch=FMath::Clamp(Pitch+DY*.145f,-66.f,78.f);
    const float Forward=Cloud ? float(bool(Keys&1))-float(bool(Keys&2)) : float(PC->IsInputKeyDown(EKeys::W))-float(PC->IsInputKeyDown(EKeys::S));
    const float Right=Cloud ? float(bool(Keys&8))-float(bool(Keys&4)) : float(PC->IsInputKeyDown(EKeys::D))-float(PC->IsInputKeyDown(EKeys::A));
    if (Forward!=0 || Right!=0) Tracking=false;
    if (Tracking)
    {
        // Lift the view just through the flyover. Keep the fork a discovery.
        double T=Site->State().Voyage;
        if (T>=4.85) Tracking=false;
        const FVector From=GetActorLocation()+FVector(-400,120,93);
        const FRotator Aim=(Site->FerryPosition()-From).Rotation();
        float Goal=T<2.42?52.f:float(FMath::Clamp(Aim.Pitch,6.,64.));
        if (T>4.12) Goal=9;
        Pitch=FMath::FInterpTo(Pitch,Goal,DeltaSeconds,3.8f);
        Yaw=FMath::FixedTurn(Yaw,0.f,130.f*DeltaSeconds);
    }
    PC->SetControlRotation(FRotator(Pitch,Yaw,0));
    GetCharacterMovement()->MaxWalkSpeed=(Cloud ? bool(Keys&16) : PC->IsInputKeyDown(EKeys::LeftShift))?520.f:310.f;
    AddMovementInput(FRotator(0,Yaw,0).Vector(),Forward);
    AddMovementInput(FRotator(0,Yaw+90,0).Vector(),Right);
    const float Speed=GetVelocity().Size2D();
    const float Weight=FMath::Clamp(Speed/310.f,0.f,1.f);
    Stride=FMath::Fmod(Stride+DeltaSeconds*Speed*.03f,2*UE_PI);
    for (int I=0;I<8;I+=4)
    {
        const float S=(I==0?1.f:-1.f)*Weight;
        const float Swing=FMath::Sin(Stride)*S;
        const float Bend=FMath::Max(0.f,FMath::Cos(Stride)*S);
        Joints[I]->SetRelativeRotation(FRotator(29*Swing+8*Bend,0,0));
        Joints[I+1]->SetRelativeRotation(FRotator(-37*Bend,0,0));
        Joints[I+2]->SetRelativeRotation(FRotator(-21*Swing-6,0,0));
        Joints[I+3]->SetRelativeRotation(FRotator(17+9*Weight,0,0));
    }
    if (Cloud) ReportStream(DeltaSeconds,Weight);
}

void ASurveyor::CalcCamera(float DeltaTime,FMinimalViewInfo& OutResult)
{
    const FRotator Flat(0,Yaw,0);
    const FVector Pivot=GetActorLocation()+FVector(0,0,70);
    const float Down=FMath::Max(-Pitch,0.f);
    const float Reach=400*FMath::Cos(FMath::DegreesToRadians(Down));
    const float Height=23+400*FMath::Sin(FMath::DegreesToRadians(Down));
    const FVector Target=Pivot+Flat.RotateVector(FVector(-Reach,Tracking?120:76,Height));
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(SaltCamera),false,this);
    const bool Blocked=GetWorld()->SweepSingleByChannel(Hit,Pivot,Target,FQuat::Identity,
        ECC_Camera,FCollisionShape::MakeSphere(15.f),Params);
    OutResult.Location=Blocked?Hit.Location:Target;
    OutResult.Rotation=FRotator(Pitch,Yaw,0);
    OutResult.FOV=86.f;
}
