#include "ViewportStream.h"
#include "Engine/GameViewportClient.h"
#include "ImageUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include <cstdio>

namespace
{
// Game thread, after this tick's view is drawn. Keep the metadata and the
// matching image together even if the WebSocket skips several frames.
void PublishView(int32 Width, int32 Height, const TArray<FColor>& Pixels)
{
    static const FString Base=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Stream"));
    static const FString Temp=Base/TEXT("view.tmp");
    static const FString Dest=Base/TEXT("view");
    if (Width<=0 || Height<=0 || Pixels.Num()!=Width*Height) return;
    TArray<uint8> Header;
    if (!FFileHelper::LoadFileToArray(Header,*(Base/TEXT("frame")))) return;
    TArray64<uint8> Encoded;
    if (!FImageUtils::CompressImage(Encoded,TEXT("jpg"),FImageView(Pixels.GetData(),Width,Height),84)) return;
    if (auto* File=std::fopen(TCHAR_TO_UTF8(*Temp),"wb"))
    {
        const bool Ok=std::fwrite(Header.GetData(),1,Header.Num(),File)==size_t(Header.Num())
            && std::fwrite(Encoded.GetData(),1,Encoded.Num(),File)==size_t(Encoded.Num());
        if (!std::fclose(File) && Ok) std::rename(TCHAR_TO_UTF8(*Temp),TCHAR_TO_UTF8(*Dest));
    }
}
}

bool SaltViewport::Enabled()
{
    static const bool Active=FParse::Param(FCommandLine::Get(),TEXT("SaltEchoStream"))
        && FParse::Param(FCommandLine::Get(),TEXT("SaltEchoViewport"));
    return Active;
}

void SaltViewport::Capture(bool Paused)
{
    if (!Enabled()) return;
    static const FDelegateHandle Handler=UGameViewportClient::OnScreenshotCaptured().AddStatic(&PublishView);
    static double Next=0;
    const double Now=FPlatformTime::Seconds();
    if (!Handler.IsValid() || (Paused && Now<Next) || FScreenshotRequest::IsScreenshotRequested()) return;
    Next=Now+.50;
    FScreenshotRequest::RequestScreenshot(false);
}
