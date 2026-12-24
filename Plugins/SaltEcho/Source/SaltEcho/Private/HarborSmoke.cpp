#include "SaltEchoHarbor.h"

#if WITH_EDITOR
#include "GameFramework/Character.h"
#include "Engine/World.h"
#include "Camera/CameraTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/PlatformMisc.h"
#include "ProceduralMeshComponent.h"

// Only used in the editor's -game -SaltEchoSmoke process. The headless test
// walks the ordinary tick path, substituting two key presses at fixed locations.
void ASaltEchoHarbor::FinishSmoke(bool Passed, const TCHAR* Detail)
{
    SmokePhase=0;
    if (Passed) { UE_LOG(LogTemp,Display,TEXT("SALT_ECHO_SMOKE_PASS %s"),Detail); }
    else { UE_LOG(LogTemp,Error,TEXT("SALT_ECHO_SMOKE_FAIL %s"),Detail); }
    FPlatformMisc::RequestExit(false);
}

bool ASaltEchoHarbor::SmokeInput(APawn* Pawn)
{
    const bool Capture=FParse::Param(FCommandLine::Get(),TEXT("SaltEchoProof"));
    if (Age>45.)
    {
        FinishSmoke(false,TEXT("Timed out waiting for chapter"));
        return false;
    }
    if (SmokePhase==1 && Age>=1.5)
    {
        ACharacter* Character=Cast<ACharacter>(Pawn);
        if (!Character || !Character->GetCharacterMovement()->IsMovingOnGround() ||
            FVector::Dist2D(Pawn->GetActorLocation(),FVector(SaltHarbor::Start.X*100.,SaltHarbor::Start.Y*100.,0))>100.)
        {
            FinishSmoke(false,TEXT("Player did not land at the salt flat spawn"));
            return false;
        }
        if (!HasPalette || BellPCM.IsEmpty() || ReplyPCM.IsEmpty() ||
            !Ferry || !Lake || !Traces || Ferry->GetNumSections()==0 || Lake->GetNumSections()==0)
        {
            FinishSmoke(false,TEXT("Missing meshes, materials or bell recordings"));
            return false;
        }
        UE_LOG(LogTemp,Display,TEXT("SaltEcho smoke: grounded, resources loaded"));
        // Same radius and half-height as ASurveyor. Exercise Chaos after
        // the runtime components have registered on the pawn channel.
        for (int I=0;I<3;++I)
        {
            const double Y=-(1260.+I*424.);
            FHitResult Hit;
            bool Stops=GetWorld()->SweepSingleByChannel(Hit,FVector(6050,Y,94),
                FVector(6580,Y,94),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(38.f,92.f));
            if (!Stops || Hit.bStartPenetrating || FMath::Abs(Hit.Location.X-6334.)>2.)
            {
                FinishSmoke(false,TEXT("Pawn sweep missed fluted pier"));
                return false;
            }
            UE_LOG(LogTemp,Display,TEXT("SaltEcho smoke: pier %d capsule stopped at %.2f cm"),I,Hit.Location.X);
        }
        if (Capture) FScreenshotRequest::RequestScreenshot(TEXT("SaltHarbor.png"),false,false);
        SmokePhase=2;
        return Pawn->TeleportTo(FVector(2400,0,110),FRotator::ZeroRotator);
    }
    if (SmokePhase==2 && Story.Sailing() && Story.Voyage>=3.)
    {
        if (!Ferry->IsVisible() || !Lake->IsVisible() || Traces->GetNumSections()==0)
        {
            FinishSmoke(false,TEXT("Ferry, water or wake missing"));
            return false;
        }
        UE_LOG(LogTemp,Display,TEXT("SaltEcho smoke: outer bell triggered ferry and wake"));
        if (Capture) FScreenshotRequest::RequestScreenshot(TEXT("SaltFerry.png"),false,false);
        SmokePhase=3;
        return Pawn->TeleportTo(FVector(9100,3100,110),FRotator::ZeroRotator);
    }
    if (SmokePhase==3 && Story.Answer>=SaltHarbor::FifthOn+.35)
    {
        if (Capture) FScreenshotRequest::RequestScreenshot(TEXT("SaltFifth.png"),false,false);
        SmokePhase=4;
    }
    if (SmokePhase==4 && Story.Answer>=SaltHarbor::ChartEnd+.8)
    {
        FMinimalViewInfo View;
        Pawn->CalcCamera(0.f,View);
        UE_LOG(LogTemp,Display,TEXT("SaltEcho chart: %.1f %.1f %.1f pitch %.2f"),
            View.Location.X,View.Location.Y,View.Location.Z,View.Rotation.Pitch);
        if (View.Rotation.Pitch>-85. || FMath::Abs(View.Location.X-9835.)>1.)
        {
            FinishSmoke(false,TEXT("Camera did not clear the inner bell"));
            return false;
        }
        if (Capture) FScreenshotRequest::RequestScreenshot(TEXT("SaltChart.png"),false,false);
        SmokePhase=5;
    }
    if (SmokePhase==5 && Story.ChapterComplete())
    {
        const bool Complete=MapDrawn && !Ferry->IsVisible() && Traces->GetNumSections()>0 &&
            SmokeFirst==1 && SmokeSecond==1;
        FinishSmoke(Complete,Complete?TEXT("Landing, voyage, two replies and chart"):TEXT("Unexpected ending"));
    }
    return false;
}
#endif
