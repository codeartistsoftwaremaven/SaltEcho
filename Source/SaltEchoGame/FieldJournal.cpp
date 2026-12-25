#include "EchoGameMode.h"
#include "SaltEchoHarbor.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
FString FieldPath(){
    return FPaths::ProjectSavedDir()/TEXT("SaveGames/Field08.txt");
}
}
void ASurveyor::RecordField()
{
    const auto& C=Site->Basin;
    if(!C.Inside || C.Preview || !C.StairOpen() || C.Finds.Active || Haul>=0.f)return;
    const int Stage=C.Gate>=1.?3:C.Finds.Notes || C.Finds.Mill || C.Page?2:1;
    const auto& Dig=C.Finds;
    const int Flags=int(Dig.Restored)+2*int(Dig.Woven)+4*int(Dig.Matched);
    const int Snapshot=((((Stage*3+C.Page)*8+Dig.Notes)*8+Dig.Mill)*8+Flags)*4
        +int(C.Inscribed)*2+int(Bow.Logged);
    const int Key=Snapshot*2+int(Dig.Ninth);
    if(!FieldQueue.Needs(Key))return;
    FieldQueue.Stage(Key,FString::Printf(TEXT("Salt091 %d %d %d %d %d %d %d %d"),
        Stage,C.Page,Dig.Notes,int(C.Inscribed),int(Bow.Logged),Dig.Mill,Flags,int(Dig.Ninth)));
}

void ASurveyor::FlushField()
{
    FieldQueue.Flush(FPlatformTime::Seconds(),[this](const FString& Data){
        const FString Path=FieldPath(),Temp=Path+TEXT(".tmp");
        IFileManager& Files=IFileManager::Get();
        Files.MakeDirectory(*FPaths::GetPath(Path),true);
        if(!FFileHelper::SaveStringToFile(Data,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) ||
           !Files.Move(*Path,*Temp,true)){
            UE_LOG(LogTemp,Warning,TEXT("Salt Echo: could not write field checkpoint"));
            return false;
        }
        HasField=true;
        return true;
    });
}

bool ASurveyor::ResumeField()
{
    FString Data;
    if(FieldQueue.Dirty())Data=FieldQueue.Data;
    else if(!FFileHelper::LoadFileToString(Data,*FieldPath()))return false;
    TArray<FString> Parts;
    const int Count=Data.ParseIntoArrayWS(Parts);
    const bool Legacy=Count==6 && Parts[0]==TEXT("Salt08");
    const bool Current=Count==9 && Parts[0]==TEXT("Salt091");
    if(!Current && !Legacy && (Count!=8 || Parts[0]!=TEXT("Salt09")))return false;
    for(int I=1;I<Count;++I)if(Parts[I].Len()!=1 || !Parts[I].IsNumeric())return false;
    int Stage=FCString::Atoi(*Parts[1]),Page=FCString::Atoi(*Parts[2]),Notes=FCString::Atoi(*Parts[3]);
    if(Stage<1 || Stage>3 || Page>2 || Notes>7 || (Stage==3 && Page!=2))return false;
    const int Mill=Legacy?0:FCString::Atoi(*Parts[6]);
    const int Flags=Legacy?0:FCString::Atoi(*Parts[7]);
    const int Ninth=Current?FCString::Atoi(*Parts[8]):0;
    if(Ninth>1 || (Ninth && Flags!=7))return false;
    if(Mill>7 || Flags>7 || FCString::Atoi(*Parts[4])>1 || FCString::Atoi(*Parts[5])>1 ||
       ((Flags&1) && Notes!=7) || ((Flags&2) && Mill!=7) ||
       ((Flags&4) && (Stage!=3 || !(Flags&1))))return false;
    auto& Saved=Site->StoryBasin;
    Saved=SaltBasin::Control{};
    Saved.Age=15.;Saved.Level=Saved.Detent=SaltBasin::Target;
    Saved.Page=Page;Saved.Finds.Notes=Notes;
    Saved.Finds.Mill=Mill;
    Saved.Finds.Restored=(Flags&1)!=0;
    Saved.Finds.Woven=(Flags&2)!=0;
    Saved.Finds.Matched=(Flags&4)!=0;
    Saved.Finds.Ninth=Ninth!=0;
    Saved.Gate=Stage==3?1.:0.;Saved.Unsealed=Stage==3;
    Saved.Inscribed=Parts[4]==TEXT("1");
    Bow.Logged=Parts[5]==TEXT("1");
    SwitchDepth(true,false);
    const double X=Stage==1?31.:Stage==2?61.:88.5;
    const double Z=Stage==1?0.:Stage==2?-9.26:-8.30;
    SetActorLocation(FVector(X,3.65,SaltBasin::Floor+Z+1.05)*100.,false,nullptr,ETeleportType::TeleportPhysics);
    GetCharacterMovement()->SetMovementMode(MOVE_Falling);
    LastFoot=FVector::ZeroVector;
    return true;
}
