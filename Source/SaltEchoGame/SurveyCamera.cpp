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
    const float Forward=Cloud ? float(bool(Keys&1))-float(bool(Keys&2)) : float(PC->IsInputKeyDown(EKeys::W))-float(PC->IsInputKeyDown(EKeys::S));
    const float Right=Cloud ? float(bool(Keys&8))-float(bool(Keys&4)) : float(PC->IsInputKeyDown(EKeys::D))-float(PC->IsInputKeyDown(EKeys::A));
    const double T=Site.IsValid()?Site->State().Voyage:-1.;
    const float Dt=(Cloud && Site.IsValid() && Site->StreamPaused)?0.f:DeltaSeconds;
    const bool Tracking=Guide.Track(T,Dt,DX,DY,Forward!=0 || Right!=0);
    Shoulder=FMath::FInterpTo(Shoulder,Tracking?120.f:76.f,Dt,7.f);
    if (Tracking)
    {
        const FVector At=GetActorLocation();
        const FVector From=At+FRotator(0,Yaw,0).RotateVector(FVector(-400,Shoulder,93));
        const double Aim=(Site->FerryPosition()-From).Rotation().Pitch;
        const float Elevation=T<2.42?52.f:float(FMath::Clamp(Aim,7.,61.));
        const float Heading=float(SaltHarbor::FerryLook::Pan(T,{At.X*.01,At.Y*.01}));
        Pitch=FMath::FInterpTo(Pitch,Elevation,Dt,4.4f);
        Yaw=FMath::FixedTurn(Yaw,Heading,130.f*Dt);
    }
    else
    {
        Yaw=FRotator::NormalizeAxis(Yaw+DX*.155f);
        Pitch=FMath::Clamp(Pitch+DY*.145f,-18.f,66.f);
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
    const float Wide=float(SaltHarbor::Ease(-GetActorLocation().X/2250.));
    const float Reach=(400+145*Wide)*FMath::Cos(FMath::DegreesToRadians(Down));
    const float Height=23+400*FMath::Sin(FMath::DegreesToRadians(Down));
    const FVector Target=Pivot+Flat.RotateVector(FVector(-Reach,Shoulder+62*Wide,Height+29*Wide));
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(SaltCamera),false,this);
    const bool Blocked=GetWorld()->SweepSingleByChannel(Hit,Pivot,Target,FQuat::Identity,
        ECC_Camera,FCollisionShape::MakeSphere(15.f),Params);
    // Shorten immediately. Dampen only the return, never interpolate through a wall.
    const float Limit=Blocked?FMath::Max(0.f,Hit.Time-.008f):1.f;
    ArmFraction=FMath::Min(Limit,FMath::FInterpTo(ArmFraction,Limit,DeltaTime,9.f));
    OutResult.Location=Pivot+(Target-Pivot)*ArmFraction;
    OutResult.Rotation=FRotator(Pitch,Yaw,0);
    OutResult.FOV=86.f;
}
