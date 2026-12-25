#include "SaltEchoHarbor.h"
#include "Components/AudioComponent.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWaveProcedural.h"

void ASaltEchoHarbor::LoadBells()
{
    auto Plugin=IPluginManager::Get().FindPlugin(TEXT("SaltEcho"));
    if (!Plugin) return;
    auto Read=[&](const TCHAR* Name,TArray<uint8>& PCM)
    {
        TArray<uint8> Raw;
        const auto Path=FPaths::Combine(Plugin->GetBaseDir(),TEXT("Resources"),Name);
        // Fixed headers of the bundled mono samples only.
        const uint8 Format[]={1,0,1,0,68,172,0,0,136,88,1,0,2,0,16,0};
        if (FFileHelper::LoadFileToArray(Raw,*Path) && Raw.Num()>44 && Raw.Num()%2==0 &&
            !FMemory::Memcmp(Raw.GetData(),"RIFF",4) &&
            !FMemory::Memcmp(Raw.GetData()+8,"WAVEfmt ",8) &&
            !FMemory::Memcmp(Raw.GetData()+20,Format,16) &&
            !FMemory::Memcmp(Raw.GetData()+36,"data",4))
        {
            PCM.Append(Raw.GetData()+44,Raw.Num()-44);
        }
        else UE_LOG(LogTemp,Error,TEXT("Salt Echo: invalid PCM %s"),*Path);
    };
    Read(TEXT("HarborBell.wav"),BellPCM);
    Read(TEXT("DistantReply.wav"),ReplyPCM);
    Read(TEXT("Inbound.wav"),HornPCM);
    Read(TEXT("Gravel.wav"),Footage[0]);
    Read(TEXT("Wade.wav"),Footage[1]);
    Read(TEXT("Clasp.wav"),Footage[2]);
    Read(TEXT("Breath.wav"),Footage[3]);
    Read(TEXT("Batten.wav"),Footage[4]);
    Read(TEXT("Cistern.wav"),Footage[5]);
}

void ASaltEchoHarbor::Strike(int32 Index)
{
    const TArray<uint8>& PCM=Index>=4?Footage[Index-4]:Index==3?HornPCM:Index?ReplyPCM:BellPCM;
    if (!PCM.Num()) return;
    if (Voices[Index].IsValid()) Voices[Index]->Stop();
    auto* Voice=NewObject<UAudioComponent>(this);
    Voice->bAutoActivate=false;
    Voice->bAutoDestroy=true;
    Voice->bAllowSpatialization=true;
    Voice->bOverrideAttenuation=true;
    auto& Att=Voice->AttenuationOverrides;
    Att.bSpatialize=true;
    Att.bAttenuate=true;
    Att.AttenuationShape=EAttenuationShape::Sphere;
    Att.AttenuationShapeExtents=FVector(Index?1100.:500.,0,0);
    Att.FalloffDistance=Index?7200.f:4200.f;
    Voice->SetupAttachment(RootComponent);
    const auto P=Story.Answer>=0?SaltHarbor::Inner:SaltHarbor::Outer;
    // Two successive returns arrive from opposite galleries.
    const FVector Source=Index>=4?FoleyAt*.01:Index==3?FVector(91.5,15.9,SaltBasin::Floor-7.):Index?FVector(118,Index==1?21.:41.,6):FVector(P.X,P.Y,2.8);
    Voice->SetRelativeLocation(Source*100.);
    auto* Wave=NewObject<USoundWaveProcedural>(Voice);
    Wave->SetSampleRate(44100);
    Wave->NumChannels=1;
    Wave->Duration=PCM.Num()/88200.f;
    Wave->bLooping=false;
    Wave->QueueAudio(PCM.GetData(),PCM.Num());
    Voice->SetSound(Wave);
    Voice->SetVolumeMultiplier(Index>=4?.38f:Index==2?.94f:(Index?.83f:.76f));
    Voice->RegisterComponent();
    Voice->Play();
    Life[Index]=Wave->Duration+.25f;
    Voices[Index]=Voice;
}
