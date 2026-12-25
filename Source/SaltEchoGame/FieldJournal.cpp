#include "EchoGameMode.h"
#include "SaltEchoHarbor.h"
#include "HAL/FileManager.h"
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
    const int Stage=C.Gate>=1.?3:C.Finds.Notes || C.Page?2:1;
    const int Snapshot=Stage*1000+C.Page*100+C.Finds.Notes*10+int(C.Inscribed);
    if(Snapshot==SavedField)return;
    SavedField=Snapshot;
    const FString Path=FieldPath(),Temp=Path+TEXT(".tmp");
    IFileManager& Files=IFileManager::Get();
    Files.MakeDirectory(*FPaths::GetPath(Path),true);
    const auto Data=FString::Printf(TEXT("Salt08 %d %d %d %d %d"),Stage,C.Page,C.Finds.Notes,int(C.Inscribed),int(Bow.Logged));
    if(!FFileHelper::SaveStringToFile(Data,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) ||
       !Files.Move(*Path,*Temp,true)){
        UE_LOG(LogTemp,Warning,TEXT("Salt Echo: could not write field checkpoint"));
        return;
    }
    HasField=true;
}

bool ASurveyor::ResumeField()
{
    FString Data;
    if(!FFileHelper::LoadFileToString(Data,*FieldPath()))return false;
    TArray<FString> Parts;
    if(Data.ParseIntoArrayWS(Parts)!=6 || Parts[0]!=TEXT("Salt08"))return false;
    for(int I=1;I<6;++I)if(Parts[I].Len()!=1 || !Parts[I].IsNumeric())return false;
    int Stage=FCString::Atoi(*Parts[1]),Page=FCString::Atoi(*Parts[2]),Notes=FCString::Atoi(*Parts[3]);
    if(Stage<1 || Stage>3 || Page>2 || Notes>7 || (Stage==3 && Page!=2))return false;
    auto& Saved=Site->StoryBasin;
    Saved=SaltBasin::Control{};
    Saved.Age=15.;Saved.Level=Saved.Detent=SaltBasin::Target;
    Saved.Page=Page;Saved.Finds.Notes=Notes;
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
