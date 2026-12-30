#include "EchoGameMode.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ViewportStream.h"
#include "SaltEchoHarbor.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "Engine/Level.h"
#include "Components/ModelComponent.h"
#include "GameFramework/PlayerStart.h"

AEchoGameMode::AEchoGameMode()
{
    DefaultPawnClass=ASurveyor::StaticClass();
    HUDClass=AEchoHUD::StaticClass();
}

void AEchoGameMode::InitGame(const FString& MapName,const FString& Options,FString& ErrorMessage)
{
    Super::InitGame(MapName,Options,ErrorMessage);
    UWorld* World=GetWorld();
    // The bootstrap map ships with a BSP platform under its own start.
    // Salt Echo builds its own ground. Leave BSP in authored maps alone.
    const FString LevelName=World->PersistentLevel->GetOutermost()->GetName();
    if(LevelName.StartsWith(TEXT("/Engine/Maps/")) && LevelName.EndsWith(TEXT("Entry"))){
        for(UModelComponent* Part:World->PersistentLevel->ModelComponents){
            if(!Part)continue;
            UE_LOG(LogTemp,Display,TEXT("SALT_ENTRY platform %s"),*Part->Bounds.Origin.ToString());
            Part->SetHiddenInGame(true);
            Part->SetCastShadow(false);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        }
    }
    World->SpawnActor<APlayerStart>(FVector(SaltHarbor::Start.X*100.,SaltHarbor::Start.Y*100.,110),FRotator(0,SaltHarbor::StartYaw,0));
    Harbor=World->SpawnActor<ASaltEchoHarbor>(FVector::ZeroVector,FRotator::ZeroRotator);
    if (!Harbor) { ErrorMessage=TEXT("Cannot spawn Salt Echo harbor"); return; }
    // Dawn comes across the salt flats, raking the facade from the side.
    // Both studies share the same geometry, time scale and weather.
    const bool Amber=FParse::Param(FCommandLine::Get(),TEXT("SaltAmber"));
    UE_LOG(LogTemp,Display,TEXT("SALT_CITY light=%s"),Amber?TEXT("amber"):TEXT("alpine"));
    auto* Sun=NewObject<UDirectionalLightComponent>(Harbor);
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetWorldRotation(Amber?FRotator(-15.,26.,0.):FRotator(-20.,-24.,0.));
    Sun->SetIntensity(Amber?9.4f:7.86f);
    Sun->SetLightColor(Amber?FLinearColor(1.f,.647f,.392f):FLinearColor(1.f,.785f,.598f));
    Sun->SetAtmosphereSunLight(true);
    Sun->RegisterComponent();
    // A cool bounce from the salt flat keeps the pack readable in deep shade.
    auto* Bounce=NewObject<UDirectionalLightComponent>(Harbor);
    Bounce->SetMobility(EComponentMobility::Movable);
    Bounce->SetWorldRotation(FRotator(-46.,17.,0.));
    Bounce->SetIntensity(Amber?2.74f:1.95f);
    Bounce->SetLightColor(FLinearColor(.57f,.74f,1.f));
    Bounce->SetCastShadows(false);
    Bounce->RegisterComponent();
    // The pale lake floor returns cool light into west-facing shadows.
    auto* Ground=NewObject<UDirectionalLightComponent>(Harbor);
    Ground->SetMobility(EComponentMobility::Movable);
    Ground->SetWorldRotation(FRotator(13.,141.,0.));
    Ground->SetIntensity(1.63f);
    Ground->SetLightColor(FLinearColor(.59f,.74f,.91f));
    Ground->SetCastShadows(false);
    Ground->RegisterComponent();
    auto* Well=NewObject<UPointLightComponent>(Harbor);
    Well->SetMobility(EComponentMobility::Movable);
    Well->SetWorldLocation(FVector(9280,3060,825));
    Well->SetLightColor(FLinearColor(.51f,.78f,1.f));
    Well->SetIntensity(32100.f);
    Well->SetAttenuationRadius(1930);
    Well->SetCastShadows(false);
    Well->RegisterComponent();
    for(int I=0;I<2;++I){
        auto* Spill=NewObject<UPointLightComponent>(Harbor);
        Spill->SetMobility(EComponentMobility::Movable);
        Spill->SetWorldLocation(I?FVector(9210,3100,490):FVector(7430,2665,278));
        Spill->SetLightColor(FLinearColor(.18f,.74f,.86f));
        Spill->SetIntensity(I?3900.f:1710.f);
        Spill->SetAttenuationRadius(I?680.f:485.f);
        Spill->SetCastShadows(false);
        Spill->RegisterComponent();
    }
    // Reflected morning light reaches the two recessed counting tables.
    for(double X:{1875.,2425.}){
        auto* Daylight=NewObject<UPointLightComponent>(Harbor);
        Daylight->SetMobility(EComponentMobility::Movable);
        Daylight->SetWorldLocation(FVector(X-55.,-3270.,1200.));
        Daylight->SetLightColor(FLinearColor(1.f,.806f,.597f));
        Daylight->SetIntensity(3460.f);
        Daylight->SetAttenuationRadius(425.f);
        Daylight->SetCastShadows(false);
        Daylight->RegisterComponent();
    }
    auto* Sky=NewObject<USkyAtmosphereComponent>(Harbor);
    Sky->RegisterComponent();
    auto* Dust=NewObject<UExponentialHeightFogComponent>(Harbor);
    Dust->SetFogDensity(.069f);
    Dust->SetVolumetricFog(true);
    Dust->SetVolumetricFogDistance(14500.f);
    Dust->SetVolumetricFogScatteringDistribution(.52f);
    Dust->SetVolumetricFogExtinctionScale(Amber?1.75f:1.46f);
    Dust->SetVolumetricFogAlbedo(FColor(226,217,203));
    Dust->SetFogHeightFalloff(.235f);
    Dust->SetFogInscatteringColor(FLinearColor(.657f,.583f,.526f));
    Dust->SetStartDistance(730.f);
    Dust->RegisterComponent();
    auto* Fill=NewObject<USkyLightComponent>(Harbor);
    Fill->SetMobility(EComponentMobility::Movable);
    Fill->SetIntensity(.91f);
    Fill->RegisterComponent();
    Fill->RecaptureSky();
}

void AEchoHUD::DrawHUD()
{
    Super::DrawHUD();
    AEchoGameMode* Mode=GetWorld()->GetAuthGameMode<AEchoGameMode>();
    if (!Canvas || !GEngine || !Mode || !Mode->Harbor) return;
    ASurveyor* Pawn=Cast<ASurveyor>(GetOwningPawn());
    const auto& Signal=Mode->Harbor->Basin.Signal;
    const bool Detail=Mode->Harbor->Basin.Finds.Detail(Signal.End);
    if(Detail){
        const float K=Canvas->SizeY/720.f;
        const float X=Canvas->SizeX*.5f-188*K;
        DrawRect(FLinearColor(.006,.031,.051,.94),X,562*K,376*K,46*K);
        DrawRect(FLinearColor(.99,.62,.22),X,562*K,3*K,46*K);
        DrawText(TEXT("09     /     INCOMPLETE     +     MILL MATCH"),FLinearColor(1.,.82,.57),
            X+22*K,575*K,GEngine->GetMediumFont(),K);
    }
    if(!Detail && Pawn && (Pawn->Survey().Glass || Signal.Glass)){
        auto Glass=Pawn->Survey();
        if(Signal.Glass){
            Glass.Logged=Signal.End>=0.;Glass.Fix=Signal.Fix;
            Glass.Bore=Signal.Bore;Glass.Tilt=Signal.Tilt;
        }
        const float U=Canvas->SizeX*.5f,V=Canvas->SizeY*.5f,K=V/360.f;
        const FLinearColor Brass(.96f,.72f,.38f,.95f),Paper(.97f,.92f,.76f,.89f);
        const FLinearColor Sea(.28f,.95f,.81f,.94f);
        const FLinearColor Tint(.003f,.011f,.013f,.83f);
        const auto Accent=Glass.Logged?Sea:Brass;
        // Leave a clear central opening so the etched sail stays legible.
        for(int I=0;I<140;++I){
            float A=I*2.f*UE_PI/140.f,B=(I+1)*2.f*UE_PI/140.f;
            for(float R:{265.f,269.f}){
                const auto Color=R>266?Tint:(I<Glass.Fix*140.?Sea:Paper);
                DrawLine(U+K*R*FMath::Sin(A),V-K*R*FMath::Cos(A),U+K*R*FMath::Sin(B),V-K*R*FMath::Cos(B),Color,K*(R>266?4.f:1.2f));
            }
            if(I%2==0){
                float R=I%10?258.f:251.f;
                DrawLine(U+K*R*FMath::Sin(A),V-K*R*FMath::Cos(A),U+K*264*FMath::Sin(A),V-K*264*FMath::Cos(A),Paper,K);
            }
        }
        for(int Sign:{-1,1}){
            for(int J=0;J<48;++J){
                const float Offset=(J+.5f)*7.5f;
                const float Half=std::sqrt(FMath::Max(0.f,268.f*268.f-Offset*Offset))*K;
                DrawRect(Tint,0,V+(Sign*Offset-3.75f)*K,U-Half,7.5f*K);
                DrawRect(Tint,U+Half,V+(Sign*Offset-3.75f)*K,U-Half,7.5f*K);
            }
            DrawLine(U+Sign*12*K,V,U+Sign*109*K,V,Accent,K*1.32f);
            DrawLine(U,V+Sign*12*K,U,V+Sign*109*K,Accent,K*1.32f);
            for(int I=1;I<=4;++I){
                float L=I%2?3:6;
                DrawLine(U+Sign*I*23*K,V-L*K,U+Sign*I*23*K,V+L*K,Paper,K);
            }
        }
        DrawRect(Accent,U-K,V-K,2*K,2*K);
        auto Label=[&](const FString& Text,float X,float Y,FLinearColor Color){
            DrawText(Text,Color,U+X*K,V+Y*K,GEngine->GetMediumFont(),K*1.1f);
        };
        Label(Signal.Glass?TEXT("BERTH    /    05"):TEXT("KUNLUN    /    01"),-505,-66,Brass);
        Label(Signal.Glass?TEXT("FOV   60.0 deg"):TEXT("FOV   12.0 deg"),-505,-26,Paper);
        Label(FString::Printf(TEXT("AZ     %+.2f"),Glass.Bore),-505,6,Paper);
        Label(FString::Printf(TEXT("EL     %+.2f"),Glass.Tilt),-505,38,Paper);
        Label(Glass.Logged && Signal.Glass?TEXT("INBOUND"):Glass.Logged?TEXT("FIX    /    01"):TEXT("SURVEY"),355,-38,Accent);
        Label(Glass.Logged && Signal.Glass?TEXT("T - 23 h 59 m"):Glass.Logged?FString::Printf(TEXT("%.1f m"),SaltSurvey::Distance()):
            FString::Printf(TEXT("%.0f %%"),100.*Glass.Fix),355,1,Paper);
    }
    if(Signal.Glass && Mode->Harbor->Basin.Finds.Restored && Signal.End>=1.55 && Signal.End<6.4){
        const float Scale=Canvas->SizeY/720.f;
        const float X=Canvas->SizeX*.5f-205*Scale,Y=Canvas->SizeY*.699f;
        DrawRect(FLinearColor(.005,.035,.059,.92),X,Y,410*Scale,64*Scale);
        DrawRect(FLinearColor(.085,.84,.95),X,Y,3*Scale,64*Scale);
        DrawText(TEXT("05     /     EAST BANK     +     TEXTILE MATCH"),FLinearColor(.46,.88,.97),
            X+18*Scale,Y+8*Scale,GEngine->GetMediumFont(),Scale);
        DrawText(Signal.End<3.7?TEXT("RESIDENTIAL DISTRICT"):TEXT("01    ADULT           01    CHILD"),
            FLinearColor(.95,.82,.57),X+18*Scale,Y+33*Scale,GEngine->GetMediumFont(),1.12f*Scale);
    }
    const double Ending=Mode->Harbor->Basin.Finds.Epilogue(Signal.End);
    if(Ending>2.8){
        const float Fade=float(SaltHarbor::Ease((Ending-2.8)/3.4));
        DrawRect(FLinearColor(.001,.005,.009,Fade),0,0,Canvas->SizeX,Canvas->SizeY);
        if(Fade>.5f){
            const float K=Canvas->SizeY/720.f;
            const float U=Canvas->SizeX*.5f,V=Canvas->SizeY*.5f;
            const FLinearColor Pearl(.72,.91,.89,2*Fade-1);
            DrawLine(U-118*K,V-20*K,U+118*K,V-20*K,Pearl,K);
            auto Center=[&](const FString& Text,float Y,UFont* Face,float Size){
                float Width=0.f,Height=0.f;
                GetTextSize(Text,Width,Height,Face,Size*K);
                DrawText(Text,Pearl,U-Width*.5f,V+Y*K,Face,Size*K);
            };
            Center(TEXT("05     /     INBOUND"),-56.f,GEngine->GetMediumFont(),1.2f);
            Center(TEXT("23 H   59 MIN"),0.f,GEngine->GetLargeFont(),2.1f);
        }
    }
    if(!SaltViewport::Enabled() && Pawn && Pawn->ReadingNotes() && (Signal.End<0. || Ending>=7.)){
        const auto& Basin=Mode->Harbor->Basin;
        const auto& Log=Basin.Inside?Basin.Finds:Mode->Harbor->StoryBasin.Finds;
        const float K=Canvas->SizeY/720.f;
        const float X=Canvas->SizeX-483*K,Y=99*K;
        DrawRect(FLinearColor(.009,.026,.029,.96),X,Y,437*K,546*K);
        DrawRect(FLinearColor(.81,.48,.18),X,Y,3*K,546*K);
        auto Note=[&](const TCHAR* Text,float Row,bool Bright){
            DrawText(Text,Bright?FLinearColor(.94,.81,.56):FLinearColor(.34,.55,.54),
                X+29*K,Y+Row*K,GEngine->GetMediumFont(),K*1.11f);
        };
        Note(TEXT("KUNLUN   /   FIELD JOURNAL"),28,true);
        Note(Basin.Preview?TEXT("TRIAL    /    -145 m"):TEXT("SURVEY   /   NORTH SHORE"),59,false);
        Note(Pawn->Survey().Logged?TEXT("01     FERRY MARK   /   FIXED"):TEXT("01     FERRY MARK   /   ..."),116,Pawn->Survey().Logged);
        Note(Log.Found(1)?TEXT("02     NINE HEIGHT MARKS"):TEXT("02     DOOR JAMB   /   ..."),184,Log.Found(1));
        Note(Log.Found(2)?TEXT("03     SPINDLE WHORL  +  BLUE THREAD"):TEXT("03     CERAMICS   /   ..."),252,Log.Found(2));
        Note(Log.Found(3)?TEXT("04     SALT TABLET   /   TRANSCRIBED"):TEXT("04     SALT TABLET   /   ..."),320,Log.Found(3));
        Note(Log.Restored?TEXT("HOUSEHOLD   /   LOOM RESTORED"):Log.Notes==7?TEXT("Q     RECONSTRUCT THE LOOM"):TEXT("HOUSEHOLD   /   INCOMPLETE"),368,Log.Notes==7);
        Note(Log.Woven?TEXT("MILL   /   DRIVE RESTORED"):Log.Mill==7?TEXT("Q     RECONSTRUCT THE MILL"):TEXT("MILL   /   DYE   GEAR   CLOTH"),412,Log.Mill==7);
        if(Log.Matched)Note(TEXT("05    /    ONE ADULT    ONE CHILD"),450,true);
        if(Log.Ninth)Note(TEXT("09    /    HALF DIAMOND    +    MILL MATCH"),492,true);
    }
    if (SaltViewport::Enabled()) return;
    const FString Caption=Pawn?Pawn->FieldCaption():Mode->Harbor->Caption();
    if (Caption.IsEmpty()) return;
    UFont* Font=GEngine->GetLargeFont();
    float W=0,H=0;
    const float Scale=FMath::Clamp(Canvas->SizeY/850.f,.78f,2.f);
    GetTextSize(Caption,W,H,Font,Scale);
    const float X=(Canvas->SizeX-W)*.5f,Y=Canvas->SizeY*.846f;
    DrawRect(FLinearColor(.008f,.014f,.021f,.64f),X-22*Scale,Y-10*Scale,W+44*Scale,H+20*Scale);
    DrawRect(FLinearColor(.95f,.64f,.34f,.84f),X-22*Scale,Y-10*Scale,2*Scale,H+20*Scale);
    DrawText(Caption,FLinearColor(.99f,.916f,.77f),X,Y,Font,Scale);
}
