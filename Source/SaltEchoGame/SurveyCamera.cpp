#include "ViewportStream.h"
#include "EchoGameMode.h"
#include "Components/PoseableMeshComponent.h"
#include "FieldKit.h"
#include "SaltEchoHarbor.h"
#include "Camera/CameraTypes.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
#include "FieldClips.inl"
double FieldSample(int Clip,int Joint,double Phase)
{
    const double T=Phase/(2.*SaltKit::Pi);
    const double Frame=(T-std::floor(T))*48.;
    const int I=static_cast<int>(Frame)%48;
    return .01*FMath::Lerp(double(FieldMotion[Clip][I][Joint-1]),
                            double(FieldMotion[Clip][(I+1)%48][Joint-1]),Frame-std::floor(Frame));
}
double WeightedGait(int Joint,double Original,double Phase,double Weight,double Run,double Time)
{
    if(Joint<1 || Joint>8)return Original;
    const bool Arm=Joint==3 || Joint==4 || Joint==7 || Joint==8;
    const double Motion=FMath::Lerp(FieldSample(1,Joint,Phase),FieldSample(2,Joint,Phase),Run);
    if(Arm){
        const double Idle=FieldSample(0,Joint,Time*2.*SaltKit::Pi/2.5);
        return FMath::Lerp(Original,FMath::Lerp(Idle,Motion,Weight),.74);
    }
    // Keep stance locked to the metre-driven foot solver. Only the airborne
    // leg borrows flexion from the library, with no change to ground contacts.
    return FMath::Lerp(Original,Motion,.26*Weight*SaltKit::Raise(Phase+(Joint>4?SaltKit::Pi:0.),Run));
}
}

void ASurveyor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    FlushField(); // Retry even on the surface and during a stream pause.
    APlayerController* PC=Cast<APlayerController>(GetController());
    if (!PC) return;
    float DX=0,DY=0;
    PC->GetInputMouseDelta(DX,DY);
    static const bool Cloud=FParse::Param(FCommandLine::Get(),TEXT("SaltEchoStream"));
    const int Stage=SaltViewport::Probe();
    const int32 Keys=Cloud && Stage!=0 ? PollStream(DX,DY) : 0;
    const float Forward=Cloud ? float(bool(Keys&1))-float(bool(Keys&2)) : float(PC->IsInputKeyDown(EKeys::W))-float(PC->IsInputKeyDown(EKeys::S));
    const float Right=Cloud ? float(bool(Keys&8))-float(bool(Keys&4)) : float(PC->IsInputKeyDown(EKeys::D))-float(PC->IsInputKeyDown(EKeys::A));
    const double T=Site.IsValid()?Site->State().Voyage:-1.;
    const float Dt=(Cloud && Site.IsValid() && Site->StreamPaused)?0.f:DeltaSeconds;
    const bool Scope=Cloud?bool(Keys&64):PC->IsInputKeyDown(EKeys::Q);
    // A separate pitch protects third-person framing on release and on room exit.
    if(Dt>0.f){
        const FVector P=GetActorLocation();
        const bool Inspect=Scope && Site.IsValid() && Site->UpperQuay && !Site->Basin.Inside &&
            P.X>1600. && P.X<2700. && P.Y< -3160. && P.Y> -3450. && P.Z>1010.;
        if(Inspect && !QuayLens)QuayPitch=Pitch;
        QuayLens=Inspect;
    }
    const bool HadGlass=Bow.Glass;
    bool Pressed=Cloud?SurveyPress:PC->WasInputKeyJustPressed(EKeys::E);
    const bool VaultKey=Cloud?bool(Keys&128):PC->IsInputKeyDown(EKeys::V);
    const bool Held=Cloud ? (Keys&32)!=0 : PC->IsInputKeyDown(EKeys::F);
    const bool WasClimbing=Haul>=0.f;
    if(Site.IsValid() && Dt>0.){
        const auto Here=GetActorLocation()*.01;
        const bool Lift=Site->State().LiftReady({Here.X,Here.Y},ChartView.Blend);
        const bool Preview=SaltHarbor::Distance({Here.X,Here.Y},SaltHarbor::Start)<6. && !Site->State().Sailing();
        const bool Hot=StreamVault || (VaultKey && !VaultHeld);
        Journal=Cloud?bool(Keys&256):PC->IsInputKeyDown(EKeys::J);
        const bool ReturnKey=Cloud?bool(Keys&512):PC->WasInputKeyJustPressed(EKeys::L);
        if(ReturnKey && Preview && !Site->Basin.Inside && CanResume() && ResumeField()){
            Pressed=false;
        }else if(Site->Basin.Inside){
            if(Hot)SwitchDepth(false);
            else {
                Site->Basin.Observe(FacingRunes,Dt);
                Site->Basin.Step(Dt,Here.X,Here.Y,Pressed && Haul<0,Held);
                auto& Basin=Site->Basin;
                Basin.Finds.Step(Dt,Here.X,Here.Y,Pressed,Forward!=0 || Right!=0,Scope);
                Basin.Signal.Step(Dt,Basin.OnPier(Here.X),Scope,DX,DY);
                if(Basin.Signal.End==0.)Basin.Finds.Identify();
                CanalStep(Dt,Pressed,Right);
                if(!FirstPlay)RecordField();
                Site->StreamRing=false;
            }
            Pressed=false;
        }else if((Hot && Preview && Site->State().Answer<0.) || (Lift && Pressed)){
            SwitchDepth(true,!Lift);
            Pressed=false;
        }
        VaultHeld=VaultKey;
    }
    const bool Deep=Site.IsValid() && Site->Basin.Inside;
    Traverse(Dt,Pressed,Scope,DX,DY);
    SurveyPress=false;
    const bool AtLens=Deep && (Site->Basin.Signal.Glass || Site->Basin.Finds.Reconstruct || Site->Basin.Finds.Running);
    const bool Studying=Deep && Site->Basin.Finds.Active!=0;
    if(AtLens || Studying)GetCharacterMovement()->StopMovementImmediately();
    if(Studying){
        const auto P=GetActorLocation();
        const int Id=Site->Basin.Finds.Active;
        const FVector To=Id==1?FVector(6456,232,P.Z):Id==2?FVector(6900,147,P.Z):Id==3?FVector(7190,540,P.Z):
            Id==4?FVector(7300,1140,P.Z):Id==5?FVector(6430,1140,P.Z):FVector(6875,1630,P.Z);
        SetActorRotation(FRotator(0,FMath::FixedTurn(float(GetActorRotation().Yaw),float((To-P).Rotation().Yaw),Dt*420.f),0));
    }
    if(AtLens || Studying || Bow.Glass || HadGlass || Dt==0) DX=DY=0;
    // Holding F explicitly lends the camera to the ferry. Release preserves
    // the current world-space view, even while the ferry is moving.
    if(!Deep && Site.IsValid() && !ChartView.AcceptLook(Site->State().Answer,Dt,DX,DY))
        DX=DY=0;
    // F at the rail borrows a second set of bearings. Never write the free look axes.
    const bool CanFrame=!Deep && Bow.Perched() && !Scope && T<0.;
    if(Dt>0.f){
        if(!CanFrame)HarborFocus=0.f;
        if(CanFrame && Held){
            if(!ViewingGate){LookBearing=-18.96f;LookElevation=3.3f;}
            LookBearing=FRotator::NormalizeAxis(LookBearing+DX*.108f);
            LookElevation=FMath::Clamp(LookElevation+DY*.102f,-18.f,66.f);
            DX=DY=0;
        }
        ViewingGate=CanFrame && Held;
        HarborFocus=FMath::Clamp(HarborFocus+Dt*(ViewingGate?2.4f:-5.f),0.f,1.f);
    }
    const bool Tracking=!Deep && Guide.Track(T,Dt,DX,DY,Forward!=0 || Right!=0,Held && !ViewingGate);
    if (Tracking)
    {
        const FVector At=GetActorLocation();
        const FVector From=At+FRotator(0,Yaw,0).RotateVector(FVector(-ArmLength,Shoulder,93));
        const double Aim=(Site->FerryPosition()-From).Rotation().Pitch;
        const float Elevation=T<2.42?52.f:float(FMath::Clamp(Aim,7.,61.));
        const float Heading=float(SaltHarbor::FerryLook::Pan(T,{At.X*.01,At.Y*.01}));
        Pitch=FMath::FInterpTo(Pitch,Elevation,Dt,4.4f);
        Yaw=FMath::FixedTurn(Yaw,Heading,130.f*Dt);
    }
    else
    {
        Yaw=FRotator::NormalizeAxis(Yaw+DX*.155f);
        if(QuayLens)QuayPitch=FMath::Clamp(QuayPitch+DY*.145f,-40.f,66.f);
        else Pitch=FMath::Clamp(Pitch+DY*.145f,-18.f,66.f);
    }
    if (!Deep && Site.IsValid() && Dt>0)
    {
        const auto Here=GetActorLocation();
        const bool Near=SaltHarbor::Distance({Here.X*.01,Here.Y*.01},SaltHarbor::Inner)<7.;
        if(Cloud && StreamChart)ChartView.WasHeld=false;
        ChartView.Step(Site->State().Answer,Dt,DX!=0 || DY!=0 || Forward!=0 || Right!=0,Held,Near);
    }
    // QA plates are opt-in and can only be reached on a disposable trial.
    if(Cloud && !Deep && FParse::Param(FCommandLine::Get(),TEXT("SaltPlates")) &&
       FParse::Param(FCommandLine::Get(),TEXT("SaltEchoFirstPlay"))){
        int32 Plate=0;
        if(FMath::Abs(Pitch-16.f)<.13f)Plate=1;
        if(FMath::Abs(Pitch-21.f)<.13f)Plate=2;
        if(FMath::Abs(Pitch-24.f)<.13f)Plate=3;
        if(Plate){
            FVector Mark=Plate==1?FVector(1400,-1460,94.15):FVector(2441.22,64.7,94.15);
            GetCharacterMovement()->StopMovementImmediately();
            SetActorLocationAndRotation(Mark,FRotator(0,0,0),false,nullptr,ETeleportType::TeleportPhysics);
            Yaw=Plate==3?23:0;
            Pitch=Plate==1?6.8f:5.f;
        }
    }
#if !UE_BUILD_SHIPPING
    if(Cloud && FirstPlay && !Deep && FParse::Param(FCommandLine::Get(),TEXT("SaltWallTest"))){
        GetCharacterMovement()->StopMovementImmediately();
        SetActorLocation(FVector(6350,-2860,94.8),false,nullptr,ETeleportType::TeleportPhysics);
        Pitch=0.f;
    }
#endif
    PC->SetControlRotation(FRotator(Pitch,Yaw,0));
    GetCharacterMovement()->MaxWalkSpeed=(Cloud ? bool(Keys&16) : PC->IsInputKeyDown(EKeys::LeftShift))?520.f:310.f;
    auto* Walk=GetCharacterMovement();
    Walk->MaxWalkSpeed=FMath::Lerp(Walk->MaxWalkSpeed,105.f,StepSide);
    if(Deep && GetActorLocation().X>3300.)
        Walk->MaxWalkSpeed=GetActorLocation().Z<(SaltBasin::Floor-9.1)*100.?164.f:293.f;
    if(!AtLens && !Bow.Mounted() && Haul<0.f && Dt>0){
        AddMovementInput(FRotator(0,Yaw,0).Vector(),Forward);
        AddMovementInput(FRotator(0,Yaw+90,0).Vector(),Right);
    }
    const float Speed=GetVelocity().Size2D();
    const float WalkWeight=FMath::Clamp(Speed/245.f,0.f,1.f);
    const float Run=FMath::Clamp((Speed-310.f)/210.f,0.f,1.f);
    const FVector Feet=GetActorLocation();
    double Travel=LastFoot.IsZero()?0.:FVector::Dist2D(Feet,LastFoot)*.01;
    LastFoot=Feet;
    const bool Approach=Bow.InMotion() && Bow.T<0.;
    const float Weight=Approach?float(FMath::Min(1.,Travel/(.001+Dt*2.4))):WalkWeight;
    if(Weight>.01f && Dt>0 && Travel<2.)
        Stride=float(SaltKit::MatchStep(Stride,Travel,PreviousGait,Run,Weight));
    if(Dt>0.)PreviousGait=Run;
    const double U=Haul>=0.f?double(Haul):Bow.T;
    const double Lift=SaltHarbor::Ease(U/.114)*SaltHarbor::Ease((1.-U)/.14);
    const auto Sway=SaltKit::Sway(Stride,Weight,Run);
    const double Load=Lift*SaltHarbor::Ease((U-.40)/.38);
    const double Study=Deep?Site->Basin.Finds.Kneel():0.;
    const int Item=Studying?Site->Basin.Finds.Active:0;
    const bool HighMark=Item==1 || Item==5 || Item==6;
    const double Lean=Load*18.+Lift*5.+Run*5.+Study*(HighMark?11.:26.);
    const double Crouch=(HighMark?.105:.39)*Study;
    // Roll the torso over the planted palms. Counter-rotate the hips so
    // the pivot stays behind the brass lip instead of pushing knees into it.
    const double Tilt=Lin && Haul>=0?SaltKit::VaultLean(U):0.;
    const bool Vault=Lin && Haul>=0.f;
    const SaltKit::StepOver Plant(Vault?U:0.,Feet.X*.01-54.45,Feet.Z*.01-SaltBasin::Floor+9.26,
        Lean,Load,ClimbingUp?1.15:GrabFrom.X*.01-54.45);
    Joints[0]->SetRelativeLocation(Vault?FVector(100.*Plant.OffsetX,0.,100.*Plant.OffsetZ):
        FVector(-Lean*1.49,Sway.Y*100.,-92.+Sway.Z*100.-Load*6.2-Crouch*100.));
    Joints[0]->SetRelativeRotation(FRotator(Vault?-Plant.Pitch:-Lean,Vault?0.:2.1*Weight*FMath::Sin(Stride),0));
    const double Grip=Haul<0.f?0.:SaltHarbor::Ease((.487-U)/.135);
    const double Slope=Lean*SaltKit::Pi/180.;
    const double ShoulderX=Feet.X*.01-Lean*.0149+1.405*std::sin(Slope);
    const double ShoulderZ=Feet.Z*.01-.92-Load*.062+1.405*std::cos(Slope);
    const auto Pose=SaltKit::ApproachRail(U,54.303-ShoulderX,ShoulderZ-(SaltBasin::Floor-9.235));
    // A damped harness on the pack. Substep to avoid overshoot on slow frames.
    const double AimTilt=Weight*4.1*std::sin(Stride*2.-.39)+Load*4.+Study*5.;
    for(double Left=FMath::Min(.15,double(Dt));Left>0.;){
        const double H=FMath::Min(Left,1./120.);
        PackRate+=float((370.*(AimTilt-PackTilt)-21.*PackRate)*H);
        PackTilt+=float(PackRate*H);
        Left-=H;
    }
    for(int I=1;I<SaltKit::JointCount;++I){
        double A=SaltKit::Angle(I,Stride,Weight,Run);
        if(Lin && Haul<0 && !Bow.InMotion() && !Studying)
            A=WeightedGait(I,A,Stride,Weight,Run,GetWorld()->GetTimeSeconds());
        if(I==1 || I==5) A+=5.*Run;
        A+=Lift*(SaltKit::Mantle(I,U)-A);
        if(Haul>=0.f)A=SaltKit::CanalLeg(I,U,A);
        if(I==1 || I==5)A+=Tilt;
        if(Tilt>0.){
            const double Clear=SaltHarbor::Ease((U-.48)/.067)*SaltHarbor::Ease((.745-U)/.124);
            if(I==3 || I==7)A+=Clear*(Lean+Tilt+8.-A);
            if(I==4 || I==8)A+=Clear*(19.-A);
        }
        if(Vault)A=Plant.Leg(I,A);
        double Roll=0;
        if(I==3 || I==7)A+=Grip*(Pose.Upper+Lean-A);
        if(I==4 || I==8)A+=Grip*(Pose.Lower-A);
        if(I==12 || I==13)A+=Grip*(Pose.Wrist-A);
        // Keep the original solved glove profile on approach and in a hang.
        if((I==15 || I==16) && Haul>=0.f)A*=1.-Grip;
        if(I==11){
            const float Turn=FRotator::NormalizeAxis(Yaw-float(GetActorRotation().Yaw));
            Joints[I]->SetRelativeRotation(FRotator(Pitch*.23-Study*(HighMark?3.:14.)+Lift*(12.-26.*U)-Weight*1.35*std::sin(Stride*2.-.27),FMath::Clamp(Turn,-50.f,50.f)*.52*(1.-Study),0));
            continue;
        }
        if(I==14)A=PackTilt;
        if(Study>0.){
            const double Brush=std::sin(Site->Basin.Finds.Time*12.);
            const double Bend=SaltKit::Inspect(I,Item,Site->Basin.Finds.Time);
            A+=Study*(Bend-A);
            if(I==8)Roll=(Item==3?22.:5.)*Brush*Study;
            if(I==13)Roll=Study*(Item==3?-13.*Brush:8.);
        }
        if(StepSide>0.f){
            const bool Left=I<=4 || I==9;
            if(I==1 || I==5) Roll=12.*std::sin(Stride)*Weight;
            if(I==9 || I==10) Roll=-12.*std::sin(Stride)*Weight;
            if(I==3 || I==7) Roll=Left?26.:-26.;
            const double Brace=(I==3 || I==7)?16.:((I==4 || I==8)?63.:0.);
            A+=StepSide*(Brace-A);
            Roll*=StepSide;
        }
        Joints[I]->SetRelativeRotation(FRotator(A,0,Roll));
    }
    if(Lin)AnimateLin(Dt,Weight,Study,Scope);
    else if(Dt>0.f)SkinClothing();
    if(Site.IsValid() && Dt>0.f){
        auto Foley=[&](int Id){
            ++SoundCount;SoundType=Id;
            if(!Cloud){
                const FVector Source=Id==5?FVector(68.75,15.91,SaltBasin::Floor-6.57)*100.:
                    Id==6?FVector(73.04,11.48,SaltBasin::Floor-9.)*100.:Feet;
                Site->FieldSound(Id,Source);
            }
        };
        if(Travel<1. && Walk->IsMovingOnGround() && !Bow.Mounted() && Haul<0.f){
            Pace+=Travel;
            const double Step=Run>.3f?1.14:.71;
            if(Pace>=Step){
                Pace=std::fmod(Pace,Step);
                Foley(Deep && Feet.Z<(SaltBasin::Floor-9.1)*100.?2:1);
            }
        }
        if((!WasClimbing && Haul>=0.f) ||
            (Studying && Site->Basin.Finds.Time<=Dt))Foley(3);
        if(Run>.3f || Haul>=0.f)Exertion+=Dt;
        else Exertion=FMath::Max(0.,Exertion-Dt*.23);
        if(Exertion>3.3){Foley(4);Exertion=0.;}
        const auto& Dig=Site->Basin.Finds;
        const int Beat=Deep && Dig.Running?int(Dig.Cycle):-1;
        if(Beat>=0 && Beat!=LastBeat)Foley(5);
        LastBeat=Beat;
        if(Deep && Dig.Workshop(Feet.X*.01,Feet.Y*.01) && !Dig.Running){
            DripTime+=Dt;
            if(DripTime>4.3 && !Studying && Weight<.1f){Foley(6);DripTime=-.8*std::sin(Site->Basin.Age);}
        }else DripTime=0.;
    }
    if (Cloud && Stage!=0) ReportStream(DeltaSeconds,Weight);
}

void ASurveyor::CalcCamera(float DeltaTime,FMinimalViewInfo& OutResult)
{
#if !UE_BUILD_SHIPPING
    // Orthogonal to player controls. Only for a separately launched, isolated survey.
    static const bool MapProof=FParse::Param(FCommandLine::Get(),TEXT("SaltAtlas")) &&
        FParse::Param(FCommandLine::Get(),TEXT("SaltEchoFirstPlay"));
    if(MapProof){
        OutResult.Location=FVector(-7400.,8600.,12700.);
        OutResult.Rotation=(FVector(2400.,0.,740.)-OutResult.Location).Rotation();
        OutResult.FOV=65.f;
        return;
    }
#endif

    const FRotator Flat(0,Yaw,0);
    if(FParse::Param(FCommandLine::Get(),TEXT("SaltLookbook"))){
        const FRotator Orbit(0,Yaw+GetActorRotation().Yaw,0);
        const bool Close=FMath::Abs(Yaw+47.)<1.;
        const bool Portrait=FMath::Abs(Yaw+145.)<1.;
        const FVector Detail=GetActorRotation().RotateVector(FVector(0,-21,-10));
        OutResult.Location=GetActorLocation()+(Close?Detail:FVector(0,0,Portrait?60.:-4.))-Orbit.Vector()*(Close?61.:Portrait?90.:212.);
        OutResult.Rotation=Orbit;
        OutResult.FOV=Portrait?53.:86.;
        SetNearVisibility(1);
        return;
    }
    FacingPlates=FacingRunes=false;
    if(Site.IsValid() && Site->Basin.Inside){
        const auto& Dig=Site->Basin.Finds;
#if !UE_BUILD_SHIPPING
        int32 Inspection=0;
        if(FirstPlay && Dig.Active==2 && FParse::Value(FCommandLine::Get(),TEXT("SaltStudyView="),Inspection)){
            const FVector Aim=GetActorLocation()+FVector(0,0,-22);
            const FRotator Orbit(-8,GetActorRotation().Yaw+Inspection,0);
            OutResult.Location=Aim-Orbit.Vector()*(Inspection==135?94.:172.);
            OutResult.Rotation=Orbit;
            OutResult.FOV=Inspection==135?96.f:68.f;
            SetNearVisibility(1.f);
            Site->Lighting(OutResult.Location,OutResult.Rotation,1.f);
            return;
        }
#endif
        // Detail inserts only follow explicit inspection. Do not turn the
        // controller or let the instrument move the free camera underneath.
        if(Dig.Running || Dig.Reconstruct || (Dig.Active && Dig.Time>.53 && Dig.Time<1.95)){
            const int Shot=Dig.Running?7:Dig.Reconstruct?0:Dig.Active;
            const FVector Eyes[]={{69.35,4.91,-7.84},{63.39,3.03,-8.62},{68.74,2.1,-8.55},{72.32,4.11,-8.43},
                {71.21,10.59,-7.97},{68.56,10.53,-7.63},{69.57,12.95,-7.72},{71.1,8.78,-6.42}};
            const FVector Focus[]={{69.,.68,-7.98},{64.54,2.315,-9.04},{69.,1.315,-9.125},{71.9,5.43,-8.728},
                {73.08,11.6,-9.03},{64.57,11.58,-8.12},{68.74,16.21,-7.98},{66.85,14.32,-6.58}};
            OutResult.Location=(Eyes[Shot]+FVector(0.,0.,SaltBasin::Floor))*100.;
            OutResult.Rotation=(Focus[Shot]-Eyes[Shot]).Rotation();
            OutResult.FOV=Shot==2?48.f:Shot==0?56.f:Shot==7?94.f:Shot==5?78.f:Shot==6?73.f:Shot>=4?65.f:83.f;
            SetNearVisibility(0.f);
            Site->Lighting(OutResult.Location,OutResult.Rotation,1.f);
            return;
        }
    }
    if(Site.IsValid() && Site->Basin.Inside && Site->Basin.Signal.Glass){
        const auto& Signal=Site->Basin.Signal;
        SetNearVisibility(0.f);
        OutResult.Location=FVector(94.,5.74,SaltBasin::Floor-4.67)*100.;
        OutResult.Rotation=FRotator(Signal.Tilt,Signal.Bore,0.);
        OutResult.FOV=60.f;
        if(Site->Basin.Finds.Detail(Signal.End)){
            OutResult.Location=FVector(90.18,13.16,SaltBasin::Floor-8.09)*100.;
            OutResult.Rotation=FRotator(0.,90.,0.);
            OutResult.FOV=64.f;
        }
        Site->Lighting(OutResult.Location,OutResult.Rotation,0.f);
        return;
    }
    if(Bow.Glass){
        SetNearVisibility(0.f);
        const auto P=SaltSurvey::Eye;
        OutResult.Location=FVector(P.X,P.Y,P.Z)*100.;
        OutResult.Rotation=FRotator(Bow.Tilt,Bow.Bore,0);
        OutResult.FOV=12.f;
        return;
    }
    const FVector Pivot=GetActorLocation()+FVector(0,0,70);
    const float FocusAlpha=Bow.Perched()?float(SaltHarbor::Ease(HarborFocus)):0.f;
    const float ViewYaw=Yaw+FRotator::NormalizeAxis(LookBearing-Yaw)*FocusAlpha;
    const float ViewPitch=FMath::Lerp(Pitch,LookElevation,FocusAlpha);
    const float Down=FMath::Max(-ViewPitch,0.f);
    // No location-driven zoom or shoulder shift while crossing the flats.
    const bool Deep=Site.IsValid() && Site->Basin.Inside;
    if(QuayLens && !Deep){
        OutResult.Location=Pivot;
        OutResult.Rotation=FRotator(QuayPitch,Yaw,0.);
        OutResult.FOV=86.f;
        SetNearVisibility(0.f);
        return;
    }
    const float Reveal=Deep?float(Site->Basin.Reveal):0.f;
    const float Braced=float(SaltHarbor::Ease((Bow.T-.54)/.46));
    const float Hang=Haul>=0?float(SaltHarbor::Ease(Haul/.25)*SaltHarbor::Ease((1.-Haul)/.34)):0.f;
    const float Across=FMath::Lerp(FMath::Lerp(Shoulder+Reveal*132.f,128.f,Braced)*(1.f-StepSide),
        float((365.-GetActorLocation().Y)*.43),Hang);
    const float Boom=FMath::Lerp(ArmLength-68.f*Braced+Reveal*266.f-135.f*Hang,215.f,StepSide);
    const float Reach=Boom*FMath::Cos(FMath::DegreesToRadians(Down));
    // Lean over the rail only as the player looks down at the moorings.
    // This changes neither the control rotation nor the walk direction.
    const double Over=Deep?SaltHarbor::Ease((GetActorLocation().X-9150.)/130.)*
        SaltHarbor::Ease((Flat.Vector().Y-.35)/.54)*SaltHarbor::Ease((Down-3.)/14.):0.;
    const float Height=23+Boom*FMath::Sin(FMath::DegreesToRadians(Down))+float(128.*Over);
    const FVector Target=Pivot+FRotator(0,ViewYaw,0).RotateVector(FVector(-Reach,Across,Height+16.f*Braced+Reveal*168.f));
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(SaltCamera),false,this);
    const bool Blocked=GetWorld()->SweepSingleByChannel(Hit,Pivot,Target,FQuat::Identity,
        ECC_Camera,FCollisionShape::MakeSphere(15.f),Params);
    // Shorten immediately. Dampen only the return, never interpolate through a wall.
    const float Limit=Blocked?FMath::Max(0.f,Hit.Time-.008f):1.f;
    ArmFraction=FMath::Min(Limit,FMath::FInterpTo(ArmFraction,Limit,DeltaTime,9.f));
    OutResult.Location=Pivot+(Target-Pivot)*ArmFraction;
#if !UE_BUILD_SHIPPING
    if(FirstPlay && FParse::Param(FCommandLine::Get(),TEXT("SaltWallTest")))
        UE_LOG(LogTemp,Display,TEXT("SALT_CLEARANCE %.4f %.4f %.4f"),Yaw,Pivot.X,OutResult.Location.X);
#endif
    OutResult.Rotation=FRotator(ViewPitch,ViewYaw,0);
    OutResult.FOV=86.f-8.f*Braced-16.f*FocusAlpha+5.f*Reveal;
    // UE 5.4 defaults to MaintainYFOV with a 4:3 reference gate. Match
    // the actual gate during inspection only, blending out on release.
    if(FocusAlpha>0.f){
        if(auto* Player=Cast<APlayerController>(GetController())){
            int32 Width=0, HeightPx=0;
            Player->GetViewportSize(Width,HeightPx);
            if(Width>0 && HeightPx>0)
                OutResult.AspectRatio=FMath::Lerp(4.f/3.f,float(Width)/HeightPx,FocusAlpha);
        }
    }
#if !UE_BUILD_SHIPPING
    // Explicit QA lens inside the canal parapet. Never follow the player's
    // lateral input in ordinary play or change the input/control rotation.
    static const bool Profile=FParse::Param(FCommandLine::Get(),TEXT("SaltEchoClimbProfile"));
    if(Profile && Deep && Haul>=0.f){
        static const bool RightSide=FParse::Param(FCommandLine::Get(),TEXT("SaltClimbRight"));
        const FVector At=Lin?Lin->GetSocketLocation(FName(TEXT("Pelvis"))):GetActorLocation();
        // The inside face of the parapet is at 524.5 cm on the right.
        OutResult.Location=FVector(At.X,RightSide?498.:232.,At.Z);
        OutResult.Rotation=FRotator(0.,RightSide?-90.:90.,0.);
        OutResult.FOV=111.f;
        SetNearVisibility(1.f);
        return;
    }
#endif
    const double DistanceXY=FVector::Dist2D(OutResult.Location,GetActorLocation());
    SetNearVisibility(ChartView.Blend>.30?1.f:float(SaltHarbor::Ease((DistanceXY-73.)/60.)));
    if(Site.IsValid()){
        const float Narrow=StepSide*float(SaltHarbor::Ease((180.-DistanceXY)/105.));
        Site->Lighting(OutResult.Location,OutResult.Rotation,Deep?Narrow:StepSide);
    }
    if(Deep){
        const auto Eye=OutResult.Location*.01;
        if(StepSide>.8f && BodyAlpha<.08f && Eye.X>5. && Eye.X<15.){
            // The lamp is coaxial with the lens. A complete tally must be
            // inside its cone, not merely in the corridor trigger.
            for(int J=0;J<9;++J)for(int Side:{-1,1}){
                auto Lit=[&](double Z){
                    auto D=OutResult.Rotation.UnrotateVector(FVector(6.47+J*.89,Side*.59,SaltBasin::Floor+Z)-Eye);
                    return D.X>.18 && D.X<2.2 && FMath::Abs(D.Y)<D.X*.65 && FMath::Abs(D.Z)<D.X*.48;
                };
                if(Lit(1.04) && Lit(1.4)) FacingRunes=true;
            }
        }
        return;
    }
    // Ask for the centre and the empty recess in the rendered frustum.
    // Walking through or just turning towards the first piece is insufficient.
    if(StepSide>.75f && BodyAlpha<.04f && FMath::Abs(GetActorLocation().X-7441.)<90.){
        auto InFrame=[&](double X){
            const FVector Ray=OutResult.Rotation.UnrotateVector(FVector(X,2609.,161.)-OutResult.Location);
            return Ray.X>0. && FMath::Abs(Ray.Y)<Ray.X*.91 && FMath::Abs(Ray.Z)<Ray.X*.49;
        };
        FacingPlates=InFrame(7441.) && InFrame(7503.) && InFrame(7410.);
    }
    if (ChartView.Blend<=0.) return;

    // Clear the 4.52 m bell frame before crossing it. Keep the chart centred
    // through the tilt, without modifying movement or control rotation.
    const double T=ChartView.Blend;
    const FVector Start=OutResult.Location;
    const auto Pos=SaltHarbor::ChartLook::Crane({Start.X*.01,Start.Y*.01,Start.Z*.01},T);
    const FVector To(Pos.East*100.,Pos.North*100.,Pos.Up*100.);
    const FVector Aim(9890,3100,115);
    const FRotator TargetView=(Aim-To).Rotation();
    const double Turn=SaltHarbor::Ease(T/.49);
    OutResult.Location=To;
    OutResult.Rotation=FRotator(FMath::Lerp(double(Pitch),TargetView.Pitch,Turn),
        Yaw+FRotator::NormalizeAxis(TargetView.Yaw-Yaw)*Turn,0);
}
