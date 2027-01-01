#include "EchoGameMode.h"
#include "SaltEchoHarbor.h"
#include "Components/SceneComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

void ASurveyor::LeaveStation()
{
    Bow=SaltSurvey::Station{};
    Journal=false;FieldQueue.Written=-1;DripTime=0.;LastBeat=-1;PackTilt=PackRate=0.f;Pace=Exertion=0.;SoundCount=SoundType=0;
    StepSide=0;
    LastFoot=FVector::ZeroVector;
    SurveyPress=false;Haul=-1.f;FacingRunes=false;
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
        if(Here.X<14.6){
            if(Basin.Inscribed && FacingRunes) return TEXT("石刻上的三道水纹，最上面一道结了盐。");
            return FacingRunes?TEXT(""):TEXT("侧过身，转动手电查看岩壁");
        }
        if(Here.X<23.) return TEXT("");
        if(Basin.Online()){
            if(Basin.Age<8.1) return TEXT("");
            if(Here.X<34.){
                if(Basin.Age<13.)return TEXT("整座城，还在等最后一班渡船。");
                return TEXT("闸台右侧的石梯通向下层水道");
            }
            if(Haul>=0.f){
                if(!ClimbingUp)return TEXT("沿铜箍退回石梯……");
                if(Haul>=.355f)return TEXT("翻上断渠……");
                return TEXT("按住 A 或 D　悬挂横移　·　松手翻上断渠");
            }
            if(Here.X<40.)return TEXT("沉没的街区　 /　 东岸旧渠");
            if(Here.X>=52.5 && Here.X<=56.4 && FMath::Abs(Here.Y-3.65)<=1.51 && Basin.StairOpen() && GetCharacterMovement()->IsMovingOnGround())return Here.X<54.45?
                TEXT("E　抓住铜箍，翻上断渠"):TEXT("E　沿断渠退回石梯");
            const auto& Finds=Basin.Finds;
            if(Finds.Reconstruct)return TEXT("测绘复原　 /　 窗下曾经有一架织机。松开 Q 返回。");
            if(Finds.Active==1)return TEXT("拓录门框上的身高刻痕……");
            if(Finds.Active==2)return TEXT("俯身查看陶罐旁的小圆片……");
            if(Finds.Active==3)return TEXT("拭去盐霜，辨认石板上的刻字……");
            if(Finds.Active==4)return TEXT("取一小片靛蓝色的沉积物……");
            if(Finds.Active==5)return TEXT("比对铜轮上折断的齿槽……");
            if(Finds.Active==6)return TEXT("描下停在半梭的菱形纹……");
            if(Finds.Running)return TEXT("工坊回响　 /　 织机又走了一梭。两枚菱纹，一大一小。");
            const double X=Here.X,Y=Here.Y;
            switch(Finds.Pending(X,Y)){
            case 1:return TEXT("E　查看左侧门框上的身高刻痕");
            case 2:return TEXT("E　查看左侧陶器旁的圆片");
            case 3:return TEXT("E　擦去右侧石板上的盐霜");
            case 4:return TEXT("E　采集染池边的靛蓝残渣");
            case 5:return TEXT("E　检查断裂的传动铜轮");
            case 6:return TEXT("E　记录巨型织机上的半幅布");
            default:break;
            }
            if(Finds.ToRegistry(X,Y))
                return TEXT("两架织机的记录已经补全。沿水道前往东岸登记所。");
            if(const int Id=Finds.Discovery(X,Y)){
                const TCHAR* Lines[]={TEXT(""),
                    TEXT("九道身高刻痕，最浅的那道旁边刻着一只小手。"),
                    TEXT("陶纺轮。孔里还缠着一截褪色的蓝线。"),
                    TEXT("「织完这匹布，就带你去看船。」"),
                    TEXT("池底还留着蓝靛。水退下去后，颜色更深了。"),
                    TEXT("断口向外。有人用力扳停过这架织机。"),
                    TEXT("最后一排小菱纹，只织了一半。")};
                FString Line(Lines[Id]);
                if(Finds.CanRestore(X,Y))Line+=TEXT("　 按住 Q 复原织机");
                if(Finds.CanRun(X,Y))Line+=TEXT("　 按住 Q 复原传动");
                return Line;
            }
            if(Finds.CanRestore(X,Y)){
                if(Finds.Restored)return TEXT("右墙蓝线通往织造工坊　　 Q　复原旧居　·　J　日志");
                return TEXT("按住 Q　复原旧居织机　　 按住 J　查看考古日志");
            }
            if(Finds.CanRun(X,Y))return TEXT("按住 Q　复原传动装置　　 J　工坊记录　　 沿蓝线返回旧居");
            if(Finds.Workshop(X,Y))return TEXT("东岸织造工坊　 /　 两侧有染池和铜轮，正前方是织机。　J　日志");
            if(Finds.House(X,Y) && X>=65.)return TEXT("右墙有一条蓝线，通往织造工坊。　J　查看日志");
            if(Basin.Unsealed){
                if(Basin.Gate<1.)return TEXT("第五泊位　 /　 水门开启");
                const auto& Signal=Basin.Signal;
                if(Finds.Detail(Signal.End))return TEXT("第九枚菱纹，只织了一半。和工坊里留下的那一排，完全一样。");
                if(Finds.Epilogue(Signal.End)>=7.)return TEXT("第五泊位　 /　 本章完　　 J　日志　　 V　返回地表");
                if(Finds.Restored && Signal.End>=1.55 && Signal.End<3.7)return TEXT("织物纹样匹配成功。　 /　 来源　东岸住宅区");
                if(Finds.Restored && Signal.End>=3.7 && Signal.End<6.4)return TEXT("登船人员　 /　 一名成人，一名儿童。");
                if(Finds.Epilogue(Signal.End)>=1.6)return TEXT("距离靠岸还有 23 小时 59 分。");
                if(Signal.End>=0.)return TEXT("检测到进港信号。");
                if(Signal.Glass){
                    if(Signal.Aligned())return FString::Printf(TEXT("信号重合　 /　 保持测绘镜稳定　 %d%%"),int(Signal.Fix*100.));
                    if(FMath::Abs(Signal.Horizontal())>FMath::Abs(Signal.Vertical()))
                        return Signal.Horizontal()>0.?TEXT("向右微调，对准桅杆上的菱形"):TEXT("向左微调，对准桅杆上的菱形");
                    return Signal.Vertical()>0.?TEXT("抬高测绘镜，对准菱形"):TEXT("压低测绘镜，对准菱形");
                }
                if(Basin.OnPier(Here.X) && Signal.Time>=SaltBasin::Arrival::HornTime)return TEXT("按住 Q　架起测绘镜，查看右侧水面");
                if(Basin.OnPier(Here.X) && Signal.Time>=1.45)return TEXT("右边的缆绳……被什么拉住了。");
                return Here.X>88.?TEXT("明天靠岸？　向右转，低头看缆绳下方的水面。"):TEXT("沿石阶进入第五泊位");
            }
            const auto Focus=Basin.Interaction(Here.X,Here.Y);
            if(Focus==SaltBasin::Focus::Seal){
                if(Basin.Page==2){
                    if(Basin.AtDesk(Here.X,Here.Y) && Basin.HoldNote>2.)
                        return TEXT("第五艘船预计明天返航　　 E　将船牌嵌入闸锁");
                    return TEXT("E　将第五枚船牌嵌入闸锁");
                }
                return TEXT("锁眼是船牌的形状。先读完左侧案台的返航簿。");
            }
            if(Focus==SaltBasin::Focus::Desk){
                if(!Basin.Page)return TEXT("E　展开船舶登记所的返航簿");
                if(Basin.Page==1)return TEXT("一至四号船　 /　 已返航，距今六千余年　　 E　翻到末页");
                if(Basin.HoldNote>2.)return TEXT("第五艘船　 /　 预计返航时间：明天");
                return TEXT("带上第五枚船牌，到门前右侧的闸锁");
            }
            if(Here.X>75.)return TEXT("船舶登记所　 /　 左侧案台上有字迹");
            return TEXT("");
        }
        if(Here.X<29. || FMath::Abs(Here.Y)>=4.2) return TEXT("崖边的青铜闸台还连着下方的水道。");
        if(Basin.Held>0.) return TEXT("保持 F　·　齿轮正在咬合");
        if(Basin.Detent==SaltBasin::Target && !Basin.Ready()) return TEXT("浮标还在移动，等水面平稳");
        if(Basin.Feedback>0.) return TEXT("水压不对。再看看裂缝里的水纹。");
        return FString::Printf(TEXT("水位　%d / 4　　 E　调整　　 按住 F　合闸"),Basin.Detent+1);
    }
    if(Site.IsValid() && Site->UpperQuay){
        if(Here.X> -23. && Here.X< -12. && Here.Y>2. && Here.Y<=10.)
            return TEXT("铜钟在前方。左岸的残梯通往高处的卸货廊。");
        if(Here.Y< -24. && Here.Y> -32. && Here.X> -15. && Here.X< -7.2)
            return TEXT("左岸旧梯　·　沿补过的木踏板上行");
        if(Here.Z>10. && Here.X>=13. && Here.X<=35. && Here.Y< -26.){
            if(Here.Y< -32.35 && Here.X<21.)
                return QuayLens?TEXT("七笔货，六笔工钱。第七笔，只刻了个开头。"):TEXT("按住 Q 近看　·　上排记货，下排记工钱。");
            if(Here.Y< -32.35 && Here.X<26.)
                return QuayLens?TEXT("六只碗的印子。剩下这碗盐，已经结成了晶。"):TEXT("按住 Q 近看　·　吊索旁的台面上有一圈圈盐痕。");
            if(Here.X>27.)return TEXT("断廊尽头　·　沿来路下梯，前往铜钟");
            return TEXT("左岸卸货廊　 /　 湖床上方 9.55 米");
        }
    }
    if(Site.IsValid() && Site->State().AtLift({Here.X,Here.Y})){
        if(Site->State().LiftReady({Here.X,Here.Y},ChartView.Blend))
            return TEXT("E　乘升降台下行　·　F　查看沙盘");
        return ChartView.Cancelled?TEXT("正在收起沙盘　·　升降台就在内钟旁"):
            TEXT("F　收起沙盘，查看内钟旁的升降台");
    }
    if(Bow.InMotion()) return TEXT("");
    if(Bow.Glass) return Bow.Logged?TEXT("船徽已记录　·　菱形记号在帆的右侧"):
        TEXT("将十字线对准船徽中心，保持片刻");
    if(Bow.Perched() && ViewingGate)return TEXT("松开 F　返回自由视角");
    if(Bow.Perched()) return Bow.Logged?TEXT("按住 F　望向巨门　　E　下船去听铜钟"):
        TEXT("按住 F　望向巨门　　Q　测绘镜　　E　下船");
    if(CanResume() && SaltHarbor::Distance({Here.X,Here.Y},SaltHarbor::Start)<3.)
        return TEXT("L　继续山腹考察　　 V　独立预览　　 W　从盐滩出发");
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

void ASurveyor::SwitchDepth(bool Enter,bool Preview)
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
    SaltBasin::Transfer(Basin,Site->StoryBasin,Enter,Preview);
    Haul=-1.f;FacingRunes=false;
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

// A single broken reach of the aqueduct, with a grip, a vertical pull and
// a roll onto dry stone. Both directions use the same swept path.
void ASurveyor::CanalStep(float Dt,bool Use,float Side)
{
    auto* Move=GetCharacterMovement();
    if(Haul<0.f){
        const FVector P=GetActorLocation()*.01;
        if(!Use || !Site->Basin.StairOpen() || !Move->IsMovingOnGround() ||
           P.X<52.5 || P.X>56.4 || FMath::Abs(P.Y-3.65)>1.51) return;
        ClimbingUp=P.X<54.45;
        GrabFrom=GetActorLocation();
        Move->StopMovementImmediately();
        ConsumeMovementInputVector();
        Move->DisableMovement();
        SetActorRotation(FRotator(0.,0.,0.));
        Haul=ClimbingUp?0.f:1.f;
    }
    double Left=Dt;
    while(Left>0.){
        const double Slice=FMath::Min(1./90.,Left);
        Left-=Slice;
        // Hold the lip while traversing. Release resumes the same swept climb.
        if(ClimbingUp && Haul>=.32f && Haul<.355f && Side!=0.f){
            GrabFrom.Y=100.*SaltBasin::AlongLip(GrabFrom.Y*.01,Side,Slice);
        }else Haul=FMath::Clamp(Haul+float(Slice*(ClimbingUp?1.:-1.)/1.7),0.f,1.f);
        const double T=Haul;
        const double Low=ClimbingUp?GrabFrom.X:5350.;
        const double High=ClimbingUp?5560.:GrabFrom.X;
        const double X=FMath::Lerp(Low,5397.,SaltHarbor::Ease(T/.27))+
            (High-5397.)*SaltHarbor::Ease((T-.65)/.35);
        const double Z=100.*(SaltBasin::Floor-10.92+.948+
            1.66*SaltHarbor::Ease((T-.16)/.49)+.08*FMath::Sin(PI*float(T)));
        FHitResult Hit;
        SetActorLocation(FVector(X,GrabFrom.Y,Z),true,&Hit);
        if(Hit.bBlockingHit || T==0. || T==1.){
            if(Hit.bBlockingHit)UE_LOG(LogTemp,Warning,TEXT("Canal sweep stopped at %.2f"),T);
            Move->SetMovementMode(MOVE_Falling);
            Haul=-1.f;
            LastFoot=FVector::ZeroVector;
            break;
        }
    }
}
