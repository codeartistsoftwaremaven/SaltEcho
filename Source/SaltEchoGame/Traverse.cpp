#include "EchoGameMode.h"
#include "SaltEchoHarbor.h"
#include "Components/SceneComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

void ASurveyor::LeaveStation()
{
    Bow=SaltSurvey::Station{};
    StepSide=0;
    LastFoot=FVector::ZeroVector;
    SurveyPress=false;
    PanelTime=0.f;
    FacingPlates=ReadPlates=false;
    SetNearVisibility(1.f);
    auto* Move=GetCharacterMovement();
    Move->SetMovementMode(MOVE_Walking);
    Move->bOrientRotationToMovement=true;
}

void ASurveyor::Traverse(float Dt,bool Press,bool Scope,float DX,float DY)
{
    if(Dt<=0.) return;
    using namespace SaltSurvey;
    auto* Move=GetCharacterMovement();
    const auto Here=GetActorLocation()*.01;
    const Pose At{Here.X,Here.Y,Here.Z};
    const bool WasMounted=Bow.Mounted();
    if(Press && Bow.Perched()) Bow.Lower();
    else if(Press && !WasMounted && Move->IsMovingOnGround() && Bow.Begin(At)){
        Move->StopMovementImmediately();
        Move->DisableMovement();
        ConsumeMovementInputVector();
    }
    if(Bow.Mounted()){
        // Substep the swept capsule even on a long frame. Stop on an
        // unexpected obstruction and give control back to walking physics.
        double Remaining=Dt;
        while(Remaining>0. && Bow.InMotion()){
            double Step=FMath::Min(Remaining,1./90.);
            Remaining-=Step;
            Bow.Advance(Step);
            const auto P=Bow.Position();
            FHitResult Hit;
            SetActorLocation(FVector(P.X,P.Y,P.Z)*100.,true,&Hit);
            if(Hit.bBlockingHit){
                UE_LOG(LogTemp,Warning,TEXT("Salt Echo: blocked mantle at %.3f"),Bow.T);
                Bow.State=Stage::Flats;
                Bow.Glass=false;
                break;
            }
        }
        if(!Bow.Mounted()){
            Move->SetMovementMode(MOVE_Falling);
            LastFoot=FVector::ZeroVector;
        }
    }
    Bow.Observe(Scope,DX,DY,Dt);
    if(FacingPlates){
        PanelTime+=FMath::Min(Dt,.1f);
        if(PanelTime>=.85f) ReadPlates=true;
    } else PanelTime=0.f;
    if(Site.IsValid()) Site->Sighted=Bow.Logged;
    StepSide=float(SideStep(At));
    if(Site.IsValid() && Site->Basin.Inside)
        StepSide=float(SaltHarbor::Ease((At.X-4.9)/1.12)*SaltHarbor::Ease((15.3-At.X)/1.3));
    Move->bOrientRotationToMovement=!Bow.Mounted() && StepSide<=.01f;
    if(!Move->bOrientRotationToMovement){
        const float Heading=StepSide>0.f?-90.f:float(90.-84.*SaltHarbor::Ease((Bow.T-.83)/.17));
        SetActorRotation(FRotator(0,FMath::FixedTurn(float(GetActorRotation().Yaw),Heading,Dt*295.f),0));
    }
}

FString ASurveyor::FieldCaption() const
{
    using namespace SaltSurvey;
    const auto Here=GetActorLocation()*.01;
    if(Site.IsValid() && Site->Basin.Inside){
        const auto& Basin=Site->Basin;
        if(Here.X<4.3) return TEXT("昆仑山腹　 /　 盐面以下 145 米");
        if(Here.X<14.6) return TEXT("石刻上的三道水纹，最上面一道结了盐。");
        if(Here.X<23.) return TEXT("");
        if(Basin.Online()){
            if(Basin.Age<9.) return TEXT("");
            if(Basin.Age<15.) return TEXT("整座城，还在等最后一班渡船。");
            return TEXT("");
        }
        if(Here.X<29. || FMath::Abs(Here.Y)>=4.2) return TEXT("崖边的青铜闸台还连着下方的水道。");
        if(Basin.Held>0.) return TEXT("保持 F　·　齿轮正在咬合");
        if(Basin.Feedback>0.) return TEXT("水压不对。再看看裂缝里的水纹。");
        return FString::Printf(TEXT("水位　%d / 4　　 E　调整　　 按住 F　合闸"),Basin.Detent+1);
    }
    if(Site.IsValid() && Site->State().Answer>=SaltHarbor::CreditsEnd &&
        SaltHarbor::Distance({Here.X,Here.Y},SaltHarbor::Inner)<6.5 && ChartView.Blend<=0.)
        return TEXT("E　乘升降台下行　·　F　查看沙盘");
    if(Bow.InMotion()) return TEXT("");
    if(Bow.Glass) return Bow.Logged?TEXT("船徽已记录　·　菱形记号在帆的右侧"):
        TEXT("将十字线对准船徽中心，保持片刻");
    if(Bow.Perched()) return Bow.Logged?TEXT("E　下船　·　去听铜钟，留意渡船经过的水位标"):
        TEXT("按住 Q　架起测绘镜　　 E　沿断板下船");
    if(CanClimb({Here.X,Here.Y,Here.Z})) return Bow.Logged?
        TEXT("E　再次登船　　　旧港铜钟在巨门前"):TEXT("E　抓住铜边，翻上船头");
    if(Here.X< -14.4 && Here.X> -23. && Here.Y>10. && !Bow.Logged)
        return TEXT("右侧船头的三道白痕，像是踏木。");
    if(Here.X< -9. && Here.X>=-14.4 && Here.Y>8. && Here.Y<14.25 && !Bow.Logged)
        return TEXT("靠近右侧断板上的白痕　·　也可直行前往铜钟");
    if(StepSide>.05f){
        if(ReadPlates && FacingPlates) return TEXT("前四格都有盐痕。第五格，连铜锈也没有。");
        return TEXT("左壁的铜片上有盐痕。");
    }
    if(Here.X>63. && Here.X<71.7 && Here.Y<33. && Here.Y>26.)
        return TEXT("左边，船徽下有一道能侧身通过的裂缝。");
    if(Site.IsValid() && Bow.Logged){
        const auto& S=Site->State();
        if(S.Sailing() && S.Voyage>8.4 && S.Voyage<11.8)
            return TEXT("船徽亮了。渡船在石屏后面转向。");
    }
    return Site.IsValid()?Site->Caption():FString();
}

void ASurveyor::SwitchDepth(bool Enter)
{
    if(!Site.IsValid()) return;
    auto& Basin=Site->Basin;
    auto* Move=GetCharacterMovement();
    Move->StopMovementImmediately();
    ConsumeMovementInputVector();
    if(Enter){
        ReturnTo=GetActorLocation();
        ReturnLook=FRotator(Pitch,Yaw,0);
        Yaw=0.f;Pitch=-2.6f;
    }else{
        Yaw=float(ReturnLook.Yaw);Pitch=float(ReturnLook.Pitch);
    }
    Basin.Inside=Enter;
    Site->StreamRing=false;
    Basin.Held=0.;
    StepSide=0;
    Move->bOrientRotationToMovement=true;
    ArmFraction=1.;
    LastFoot=FVector::ZeroVector;
    Guide=SaltHarbor::FerryLook{};
    ChartView=SaltHarbor::ChartLook{};
    ChartView.Cancelled=true;
    SetActorLocationAndRotation(Enter?FVector(0,0,(SaltBasin::Floor+.98)*100.):ReturnTo,
        FRotator(0,Yaw,0),false,nullptr,ETeleportType::TeleportPhysics);
    Move->SetMovementMode(MOVE_Falling);
}
