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
    for(auto& Part:Joints) Part->SetVisibility(true);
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
    const bool WasMounted=Bow.Mounted(),WasGlass=Bow.Glass;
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
    if(WasGlass!=Bow.Glass)
        for(auto& Part:Joints) Part->SetVisibility(!Bow.Glass);
    if(Site.IsValid()) Site->Sighted=Bow.Logged;
    StepSide=float(SideStep(At));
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
    if(StepSide>.05f) return TEXT("青铜片上还有盐。最后一格，又是空的。");
    if(Here.X>63. && Here.X<71.7 && Here.Y<33. && Here.Y>26.)
        return TEXT("左边，船徽下有一道能侧身通过的裂缝。");
    if(Site.IsValid() && Bow.Logged){
        const auto& S=Site->State();
        if(S.Sailing() && S.Voyage>8.4 && S.Voyage<11.8)
            return TEXT("船徽亮了。渡船在石屏后面转向。");
    }
    return Site.IsValid()?Site->Caption():FString();
}
