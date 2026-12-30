#include "ViewportStream.h"
#include "Async/Async.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "ImageUtils.h"
#include "IImageWrapperModule.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Rendering/SlateRenderer.h"
#include "RHIGPUReadback.h"
#include "RHICommandList.h"
#include "UnrealClient.h"
#include <cstdio>

namespace
{
struct FMailbox
{
    const FString Base=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Stream"));
    const FString Temp=Base/TEXT("view.tmp"), Dest=Base/TEXT("view"), Frame=Base/TEXT("frame");
    TAtomic<uint32> Count{0};
};
FMailbox& Box(){static FMailbox Mail; return Mail;}

void Publish(int32 Width,int32 Height,const TArray<FColor>& Pixels,const TArray<uint8>& Header)
{
    TArray64<uint8> Encoded;
    if (!FImageUtils::CompressImage(Encoded,TEXT("jpg"),FImageView(Pixels.GetData(),Width,Height),84)) return;
    if (auto* File=std::fopen(TCHAR_TO_UTF8(*Box().Temp),"wb"))
    {
        const bool Ok=std::fwrite(Header.GetData(),1,Header.Num(),File)==size_t(Header.Num())
            && std::fwrite(Encoded.GetData(),1,Encoded.Num(),File)==size_t(Encoded.Num());
        if (!std::fclose(File) && Ok && !std::rename(TCHAR_TO_UTF8(*Box().Temp),TCHAR_TO_UTF8(*Box().Dest)))
            ++Box().Count;
    }
}

// Sync path for non-Slate targets and diagnostic comparisons.
void PublishView(int32 Width, int32 Height, const TArray<FColor>& Pixels)
{
    if (Width<=0 || Height<=0 || Pixels.Num()!=Width*Height || SaltViewport::Probe()==2) return;
    TArray<uint8> Header;
    if (FFileHelper::LoadFileToArray(Header,*Box().Frame)) Publish(Width,Height,Pixels,Header);
}

// The offscreen executable owns one game window. Render commands attach an
// immutable header before Slate presents that tick. Never re-read a newer
// mailbox while waiting on the GPU. Skip capture under load, never queue JPGs.
struct FViewRing
{
    struct FSlot
    {
        TUniquePtr<FRHIGPUTextureReadback> Read;
        TArray<uint8> Header;
        FIntPoint Size{};
        bool Swap=false;
    };
    FSlot Slots[3];
    int Head=0, Used=0;
    TArray<uint8> Pending;
    TFuture<void> Encoder;
    FDelegateHandle Handle;
    TAtomic<bool> Unsupported{false};
    FDelegateHandle Shutdown;

    void Present(SWindow&,const FTexture2DRHIRef& Surface)
    {
        while(Used && Slots[Head].Read->IsReady())
        {
            auto& S=Slots[Head];
            if(!Encoder.IsValid() || Encoder.IsReady()){
                int32 Pitch=0;
                const auto* Src=static_cast<const FColor*>(S.Read->Lock(Pitch));
                const FIntPoint Size=S.Size;
                if(Src && Pitch>=Size.X){
                    TArray<FColor> Out;
                    Out.SetNumUninitialized(Size.X*Size.Y);
                    for(int32 Y=0;Y<Size.Y;++Y)
                        FMemory::Memcpy(Out.GetData()+Size.X*Y,Src+Pitch*Y,Size.X*sizeof(FColor));
                    Encoder=Async(EAsyncExecution::ThreadPool,
                        [Size,Swap=S.Swap,Pixels=MoveTemp(Out),Header=MoveTemp(S.Header)]() mutable {
                            if(Swap) for(FColor& P:Pixels) ::Swap(P.R,P.B);
                            Publish(Size.X,Size.Y,Pixels,Header);
                        });
                }else Unsupported=true;
                S.Read->Unlock();
            }
            Head=(Head+1)%3; --Used;
        }
        if(Pending.IsEmpty()) return;
        if(Used==3){Pending.Reset();return;}
        const auto Format=Surface->GetFormat();
        if(Format!=PF_B8G8R8A8 && Format!=PF_R8G8B8A8){
            UE_LOG(LogTemp,Warning,TEXT("SALT_CAPTURE unsupported format %d; switching to synchronous capture"),int(Format));
            Unsupported=true; Pending.Reset();return;
        }
        auto& S=Slots[(Head+Used)%3];
        if(!S.Read) S.Read=MakeUnique<FRHIGPUTextureReadback>(TEXT("SaltView"));
        S.Header=MoveTemp(Pending);
        S.Size=Surface->GetSizeXY();
        S.Swap=Format==PF_R8G8B8A8;
        // Slate's offscreen surface finishes in shader-read layout. Vulkan
        // requires an explicit source transition for texture readback.
        FRHICommandListImmediate& Cmd=FRHICommandListExecutor::GetImmediateCommandList();
        Cmd.Transition(FRHITransitionInfo(Surface.GetReference(),ERHIAccess::Unknown,ERHIAccess::CopySrc));
        S.Read->EnqueueCopy(Cmd,Surface.GetReference());
        Cmd.Transition(FRHITransitionInfo(Surface.GetReference(),ERHIAccess::CopySrc,ERHIAccess::SRVMask));
        ++Used;
    }

    void Close()
    {
        if(!Handle.IsValid())return;
        if(FSlateApplication::IsInitialized())
            FSlateApplication::Get().GetRenderer()->OnBackBufferReadyToPresent().Remove(Handle);
        Handle.Reset();
        FlushRenderingCommands();
        if(Encoder.IsValid())Encoder.Wait();
        for(auto& S:Slots)S.Read.Reset();
        Used=0; Head=0; Pending.Reset();
    }

    bool Submit()
    {
        if(Unsupported){ Close(); return false; }
        if(!Handle.IsValid()){
            if(!FSlateApplication::IsInitialized())return false;
            FModuleManager::LoadModuleChecked<IImageWrapperModule>(TEXT("ImageWrapper"));
            Handle=FSlateApplication::Get().GetRenderer()->OnBackBufferReadyToPresent().AddRaw(this,&FViewRing::Present);
            if(!Shutdown.IsValid()) Shutdown=FCoreDelegates::OnEnginePreExit.AddRaw(this,&FViewRing::Close);
        }
        TArray<uint8> Header;
        if(FFileHelper::LoadFileToArray(Header,*Box().Frame)){
            ENQUEUE_RENDER_COMMAND(SaltFrameHeader)([this,Data=MoveTemp(Header)](FRHICommandListImmediate&) mutable {
                Pending=MoveTemp(Data);
            });
        }
        return true;
    }
};
}

uint32 SaltViewport::Published(){return Box().Count.Load();}

bool SaltViewport::Enabled()
{
    static const bool Active=FParse::Param(FCommandLine::Get(),TEXT("SaltEchoStream"))
        && FParse::Param(FCommandLine::Get(),TEXT("SaltEchoViewport"));
    return Active;
}

void SaltViewport::Capture(bool Paused)
{
    if (!Enabled() || Probe()==1) return;
    static double Next=0;
    const double Now=FPlatformTime::Seconds();
    if ((Paused && Now<Next) || FScreenshotRequest::IsScreenshotRequested()) return;
    Next=Now+.50;
    static const bool AsyncView=FParse::Param(FCommandLine::Get(),TEXT("RenderOffScreen"))
        && !FParse::Param(FCommandLine::Get(),TEXT("SaltSyncView"));
    static FViewRing Ring;
    if(AsyncView && (Probe()<0 || Probe()==4) && Ring.Submit())return;
    Ring.Close(); // Drain before the sync writer reuses view.tmp.
    static const FDelegateHandle Handler=UGameViewportClient::OnScreenshotCaptured().AddStatic(&PublishView);
    if (Handler.IsValid()) FScreenshotRequest::RequestScreenshot(false);
}
