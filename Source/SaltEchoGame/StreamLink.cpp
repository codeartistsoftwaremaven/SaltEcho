#include "EchoGameMode.h"
#include "RenderTimer.h"
#include "DynamicRHI.h"
#include "ViewportStream.h"
#include "SaltEchoHarbor.h"
#include "Camera/CameraTypes.h"
#include "Components/SceneComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/PlatformProcess.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"
#include <cstdio>
#include <cstring>

namespace
{
FString StreamFile(const TCHAR* Leaf)
{
    return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Stream")/Leaf);
}
}

// Local mailbox only, enabled explicitly by -SaltEchoStream.
// Mouse and action counters are cumulative so a frame drop cannot lose an edge.
int32 ASurveyor::PollStream(float& DX,float& DY)
{
    if (!Site.IsValid()) return 0;
    char Actions[129]{};
    int Count=0,Serial=0,AuxV=0,AuxL=0,AuxF=0;
    StreamVault=StreamChart=false;
    int Seq=0,Keys=0,X=0,Y=0,Bell=0,Reset=0,Seen=0;
    static const FString Input=StreamFile(TEXT("input"));
    if (auto* File=std::fopen(TCHAR_TO_UTF8(*Input),"r"))
    {
        Count=std::fscanf(File,"%d%d%d%d%d%d%d%d %128s%d%d%d",&Seq,&Keys,&X,&Y,&Bell,&Reset,&Seen,&Serial,Actions,&AuxV,&AuxL,&AuxF);
        if(Count<6)
            Seq=Keys=0;
        std::fclose(File);
    }
    const double Now=FPlatformTime::Seconds();
    DX=DY=0;
    static bool Initial=true;
    if (Initial)
    {
        SetActorLocationAndRotation(FVector(SaltHarbor::Start.X*100.,SaltHarbor::Start.Y*100.,99),FRotator(0,SaltHarbor::StartYaw,0),false,nullptr,ETeleportType::TeleportPhysics);
        Initial=false;
    }
    if (Seq && Seq!=LastPacket)
    {
        if (Reset!=LastReset)
        {
            Site->StreamReset();
            LeaveStation();
            VaultHeld=false;ActionCursor=0;
            GetCharacterMovement()->StopMovementImmediately();
            SetActorLocationAndRotation(FVector(SaltHarbor::Start.X*100.,SaltHarbor::Start.Y*100.,99),FRotator(0,SaltHarbor::StartYaw,0),false,nullptr,ETeleportType::TeleportPhysics);
            Yaw=float(SaltHarbor::StartYaw); Stride=0;
            Pitch=5;
            Guide=SaltHarbor::FerryLook{};
            ChartView=SaltHarbor::ChartLook{};
            ArmFraction=1;
        }
        else
        {
            DX=float(X-LastX);
            DY=float(Y-LastY);
            if (Count<9 && Bell!=LastBell) { SurveyPress=true; Site->StreamRing=true; }
        }
        Site->StreamSeen=Seen;
        LastPacket=Seq;
        LastContact=Now;
        LastX=X; LastY=Y; LastBell=Bell; LastReset=Reset;
    }
    Site->StreamPaused=SaltViewport::Probe()<0 && (!Seq || LastContact<0 || Now-LastContact>.48);
    if (Site->StreamPaused)
    {
        FPlatformProcess::Sleep(.06f);
        return 0;
    }
    if(Count>=9){
        // The sender rewrites the mailbox between ticks. Consume the journal
        // exactly once in order, including key presses released before a tick.
        Keys&=~(128|512);
        if(Serial>ActionCursor && Actions[0]!='-'){
            const int First=Serial-int(std::strlen(Actions));
            ActionCursor=FMath::Max(ActionCursor,First);
            const char Edge=Actions[ActionCursor-First];
            ++ActionCursor;
            StreamVault=Edge=='V';
            StreamChart=Edge=='F';
            if(Edge=='L')Keys|=512;
            if(Edge=='E') {SurveyPress=true; Site->StreamRing=true;}
        }
    }
    // Only the surface chart is a toggle. Preserve continuous F for
    // tracking the ferry and for the pressure lock. Old senders use level F.
    if(Count>=12 && !Site->Basin.Inside && Site->State().Answer>=0.)
        Keys=(Keys&~32) | (StreamChart?32:0);
    return Keys;
}

void ASurveyor::ReportStream(float DeltaSeconds,float Weight)
{
    static const bool Sample=FParse::Param(FCommandLine::Get(),TEXT("SaltFrameTimes"));
    if(Sample && GDynamicRHI){
        const double Ms=FPlatformTime::GetSecondsPerCycle()*1000.;
        UE_LOG(LogTemp,Display,TEXT("SALT_MS %.3f %.3f %.3f %.2f"),GGameThreadTime*Ms,GRenderThreadTime*Ms,RHIGetGPUFrameCycles()*Ms,GetActorLocation().X*.01);
    }
    if (!Site.IsValid()) return;
    FMinimalViewInfo View;
    CalcCamera(DeltaSeconds,View);
    const auto C=View.Location/100.;
    const auto P=GetActorLocation()/100.;
    const auto& S=Site->State();
#if !UE_BUILD_SHIPPING
    // Optional viewport proof for the packaged route test. The input mailbox
    // cannot choose filenames or enable capture.
    static const bool Proof=FParse::Param(FCommandLine::Get(),TEXT("SaltEchoProof"));
    if (Proof && !SaltViewport::Enabled())
    {
        static bool Harbor=false, Turn=false, Fifth=false, Chart=false;
        auto Capture=[](bool& Done,const TCHAR* Leaf){
            if (Done) return;
            FScreenshotRequest::RequestScreenshot(Leaf,true,false);
            Done=true;
        };
        if (P.X<-23.) Capture(Harbor,TEXT("SaltHarbor.png"));
        if (S.Voyage>7.5 && S.Voyage<8.5 && Guide.Active) Capture(Turn,TEXT("SaltTurn.png"));
        if (S.Answer>SaltHarbor::FifthOn+.4) Capture(Fifth,TEXT("SaltFifth.png"));
        if (S.Answer>SaltHarbor::Question+.45) Capture(Chart,TEXT("SaltChart.png"));
    }
#endif
    static const FString Temp=StreamFile(TEXT("frame.tmp"));
    static const FString Dest=StreamFile(TEXT("frame"));
    const FString Words=FieldCaption();
    const auto& Dig=(Site->Basin.Inside?Site->Basin:Site->StoryBasin).Finds;
    double PalmError=Lin?GloveError:-1.;
    if(!Lin && Haul>=.32f && Haul<.355f){
        for(int Side:{-1,1}){
            const auto* Hand=Joints[Side<0?12:13].Get();
            const FVector Palm=Hand->GetComponentTransform().TransformPosition(FVector(0.,0.,-10.));
            const FVector Rail(5440.3,P.Y*100.+Side*21.5,(SaltBasin::Floor-9.235)*100.);
            PalmError=FMath::Max(PalmError,FVector::Distance(Palm,Rail));
        }
    }
    if (auto* File=std::fopen(TCHAR_TO_UTF8(*Temp),"wb"))
    {
        std::fprintf(File,"%.4f %.4f %.4f %.3f %.3f %.4f %.4f %.4f %.3f %.4f %.3f %.4f %.4f %d %d %d %.3f %d %.3f %.1f %d %d %.3f %.3f %.3f %.3f %d %d %.3f %.3f %.3f %.3f %d %d %d %d %.3f %.3f %d %d %d %.3f %d %.3f %.3f %d %d %.3f %d %d %d %d %d %.4f %d %d %d %d %d %.3f %d %d\n%s\n",
            C.X,C.Y,C.Z,View.Rotation.Yaw,View.Rotation.Pitch,P.X,P.Y,P.Z,double(GetActorRotation().Yaw),
            double(Stride),double(Weight),S.Voyage,S.Answer,int(S.HasRung),LastPacket,LastReset,double(Pitch),S.ReplyStage(),ChartView.Blend,
            double(View.FOV),int(Bow.State),int(Bow.Logged),Bow.Fix,double(StepSide),Bow.T,double(BodyAlpha),int(ReadPlates),
            int(Site->Basin.Inside),Site->Basin.Level,Site->Basin.Age,Site->Basin.Reveal,Site->Basin.Held,
            ActionCursor,int(Site->Basin.Preview),int(Site->Basin.Inscribed),Site->Basin.Page,
            Site->Basin.Gate,double(Haul),Site->Basin.Detent,int(Site->Basin.Unsealed),
            int(Site->Basin.Interaction(P.X,P.Y)),Site->Basin.Signal.Time,int(Site->Basin.Signal.Glass),
            Site->Basin.Signal.Fix,Site->Basin.Signal.End,
            (Site->Basin.Inside?Site->Basin:Site->StoryBasin).Finds.Notes,Site->Basin.Finds.Active,Site->Basin.Finds.Time,
            int(Site->Basin.Finds.Reconstruct),int(Journal),SoundCount,SoundType,int(CanResume()),PalmError,
            Dig.Mill,int(Dig.Restored),int(Dig.Running),int(Dig.Woven),int(Dig.Matched),Dig.Cycle,int(FieldQueue.RetryAt>0.),int(Dig.Ninth),
            TCHAR_TO_UTF8(*Words));
        if (!std::fclose(File) && !std::rename(TCHAR_TO_UTF8(*Temp),TCHAR_TO_UTF8(*Dest)))
            SaltViewport::Capture(Site->StreamPaused);
    }
}


// Development measurement only. Tick records the preceding frame before
// changing stage. Reverse pass counterbalances warm-up and GPU time sharing.
int SaltViewport::Probe()
{
#if !UE_BUILD_SHIPPING
    static const bool Run=FParse::Param(FCommandLine::Get(),TEXT("SaltCaptureBench"));
    static const bool Bare=!FParse::Param(FCommandLine::Get(),TEXT("SaltEchoStream"));
    if(Run){
        static uint64 SeenFrame=~uint64(0);
        static int Mode=0, Frame=-120;
        if(SeenFrame!=GFrameCounter){
            SeenFrame=GFrameCounter;
            static constexpr int Stages[]={0,1,2,3,4,4,3,2,1,0};
            constexpr int Skip=24, N=110, Span=Skip+N;
            static double Prev=0, Wall=0, GT=0, RT=0, GPU=0;
            static TArray<double> Samples;
            const double Now=FPlatformTime::Seconds();
            static uint32 StartPublished=0;
            if(Frame>=0 && Frame%Span==Skip-1) StartPublished=Published();
            if(Frame>=0 && Frame%Span>=Skip){
                const double Ms=FPlatformTime::GetSecondsPerCycle()*1000.;
                Samples.Add((Now-Prev)*1000.);
                Wall+=Now-Prev; GT+=GGameThreadTime*Ms; RT+=GRenderThreadTime*Ms;
                if(GDynamicRHI) GPU+=RHIGetGPUFrameCycles()*Ms;
                if(Frame%Span==Span-1){
                    Samples.Sort();
                    UE_LOG(LogTemp,Display,TEXT("SALT_BENCH stage=%d n=%d fps=%.2f p95ms=%.2f GT=%.2f RT=%.2f GPU=%.2f out=%.2f"),Mode,N,N/Wall,Samples[(N*95-1)/100],GT/N,RT/N,GPU/N,(Published()-StartPublished)/Wall);
                    Samples.Reset(); Wall=GT=RT=GPU=0;
                }
            }
            Prev=Now;
            ++Frame;
            if(Frame>=Span*(Bare?2:int(UE_ARRAY_COUNT(Stages)))) FPlatformMisc::RequestExit(false);
            else if(Frame>=0) Mode=Bare?0:Stages[Frame/Span];
        }
        return Mode;
    }
#endif
    return -1;
}
