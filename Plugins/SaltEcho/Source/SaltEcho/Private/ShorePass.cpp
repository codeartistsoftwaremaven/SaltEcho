#include "SaltEchoHarbor.h"
#include "ShorePlacement.h"
#include "LostBasin.h"
#include "Materials/MaterialInterface.h"

void ASaltEchoHarbor::DressShore(bool Footing,bool Rebuilt,bool Sea,bool Patina)
{
    using namespace SaltShore;
    using FGroup=UInstancedStaticMeshComponent;
    auto Group=[&](const TCHAR* Key,bool Deep,int32 Limit)->FGroup* {
        const FString Path=FString::Printf(TEXT("/Game/Harbor/Shore/SM_%s.SM_%s"),Key,Key);
        const FString Skin=FString::Printf(TEXT("/Game/Harbor/Shore/M_%s.M_%s"),Key,Key);
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn);
        auto* Surface=LoadObject<UMaterialInterface>(nullptr,*Skin,nullptr,LOAD_NoWarn);
        if(!Mesh || !Surface) return nullptr;
        auto* Part=NewObject<FGroup>(this);
        Part->SetupAttachment(GetRootComponent());
        Part->SetStaticMesh(Mesh);
        for(int32 I=0;I<Part->GetNumMaterials();++I) Part->SetMaterial(I,Surface);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(Limit>2000);
        Part->SetCullDistances(Limit*4/5,Limit);
        Part->SetVisibility(!Deep);
        Part->RegisterComponent();
        (Deep?CellarGroups:ShoreGroups).Add(Part);
        return Part;
    };
    auto* Wall=Group(TEXT("rock_face_02"),false,10700);
    auto* Scarp=UpperQuay?Group(TEXT("rock_face_02"),false,23500):nullptr;
    auto* Ridge=UpperQuay?Group(TEXT("boulder_01"),false,21200):nullptr;
    auto* Toe=Group(TEXT("boulder_01"),false,5200);
    auto* Gravel=Group(TEXT("stone_01"),false,1740);
    // Back the piers with split rock. Keep the silhouettes of the bell,
    // gate and boat clear, including the sight line from the broken bow.
    Place(Wall,{-11.7,-13.6,6.6},{12.2,10.4,19.6},-51,14);
    Place(Wall,{-8.8,-8.4,4.8},{10.1,8.9,15.1},23,-8);
    // Bury the cut edges of the open scan behind closed basal blocks.
    Place(Toe,{-14.5,-6.3,.72},{8.8,8.1,7.9},56,21);
    Place(Toe,{-15.8,-3.6,.48},{4.2,6.1,3.3},-64,-9);
    Place(Toe,{-10.9,-13.9,6.3},{8.1,9.8,17.3},39,16);
    Place(Wall,{-5.7,-4.6,2.1},{5.7,4.8,6.6},-61,16);
    Place(Wall,{-14.3,-.6,1.2},{6.8,5.9,4.5},142,-13);
    Place(Wall,{-6.8,34.8,6.1},{15.,10.7,17.8},169,-7);
    Place(Wall,{.8,27.1,4.8},{7.4,6.3,13.6},-137,11);
    Place(Toe,{-1.8,27.4,1.27},{7.2,8.1,7.8},73,-12);
    Place(Toe,{-3.8,25.6,.45},{5.6,4.5,3.9},-41,9);
    Place(Toe,{2.4,32.3,4.5},{9.7,6.2,15.7},-19,22);
    Place(Wall,{5.3,32.7,6.1},{11.7,10.,17.3},-37,12);
    Place(Wall,{3.8,25.1,2.4},{6.,5.1,7.9},79,8);
    Place(Wall,{31.,37.,6.2},{16.,9.5,18.1},194,13);
    // Bury the scan into the lower bench. The arcade above it is built
    // into the screen wall, so neither a cut back nor a hanging toe shows.
    Place(Wall,{56.37,18.95,2.53},{5.15,6.37,8.22},-84,-7);
    Place(Toe,{55.54,19.14,.43},{4.16,5.27,3.59},32,-6);
    Place(Wall,{66.7,18.72,3.08},{6.,6.2,8.52},41,8);
    Place(Wall,{71.3,38.4,5.9},{9.,6.3,15.},-19,-11);
    Place(Wall,{82.1,22.,7.9},{8.1,6.,12.},123,14);
    if(Footing){
        // Support the rotated overhang. Stop short of the passage and sight slit.
        Place(Toe,{82.1,21.97,.78},{7.65,5.64,5.9},117,8);
        Place(Toe,{79.6,21.4,.35},{4.23,4.56,3.72},-52,-9);
    }
    if(Sea){
        // Key the scan into the blind backs of the basalt ribs. Leave the ledge and Q sightline clear.
        for(int32 I=0;I<5;I++){
            Place(Ridge,{74.1,-44.+I*3.2,16.+I*2.7},{9.5,10.,22.+I*1.48},27.+I*21.,-6.);
            Place(Scarp,{73.3,18.5+I*1.41,21.7+I*.73},{10.4,7.6,26.+I*1.6},58.+I*14.,7.);
        }
        Place(Toe,{-47.1,-24.1,1.1},{6.8,6.6,5.4},-11.,-9.);
        Place(Toe,{-48.3,19.6,.43},{6.,5.6,3.2},24.,1.);
    }
    if(Rebuilt){
        // Keep scans substantially embedded. Between the quarries, never
        // screen the dock cut, the survey target, or the twin account rooms.
        // E's measured crest occupies the last four stations. Do not
        // duplicate their truncated apex above the west shoulder.
        for(int32 J=0;J<(Patina?2:6);++J){
            double Y=-39.+J*4.4;
            Place(Scarp,{Sea?73.8:69.,Y,21.+3.*FMath::Cos(2.*J)},{8.2,7.8,29.+3.*J},74.+12.*J,-7.);
        }
        for(int32 J=0;J<7;++J){
            double X=-42.1+18.1*J;
            Place(Ridge,{X,-51.2,25.+1.1*J},{15.,11.,17.5+J},67.+9.*J,8.);
        }
        Place(Scarp,{58.7,26.2,10.2},{5.2,10.6,20.8},126.,-6.);
    }
    if(UpperQuay){
        // Bed the exposed stair into the western ledge. Large scan bounds
        // end before the stair and both room entrances, even after yaw.
        // Separate long-range culling for the cliffs shouldering the
        // aqueduct. Below z=15 the previous walk-through walls are intact.
        FRandomStream Bluff(6125);
        for(int Side:{-1,1})for(int J=0;J<9;J++){
            double X=10.+8.56*J;
            double Top=34.+13.*Bluff.FRand()-11.*FMath::Sin(.42*J);
            // Back each open scan with a closed shoulder. End-on views
            // from the deck otherwise reveal a hanging strip of geometry.
            double Offset=48.+5.7*Bluff.FRand();
            double Turn=Side*(81.+24.*Bluff.FRand());
            if(!Rebuilt || Side>0)Place(Scarp,{X,Side*Offset,Top*.44},
                  {18.4,17.7,Top*.89},Turn,-6.);
            if(!Rebuilt || Side>0)Place(Ridge,{X+.91,Side*(Offset+.54),Top*.37},
                  {17.8,17.3,Top*.96},Turn+28.,3.);
        }
        for(int J=0;J<9;J++){
            double Y=J*18.-72.;
            double Top=26.+7.*Bluff.FRand()+.19*FMath::Abs(Y);
            Place(Scarp,{93.,Y,Top*.57+4.},{21.,20.,Top},Bluff.FRand()*22.-11.,5.);
        }
        // Three interlocking beds below the quay. The scan ends are
        // recessed in the cliff, and each toe is buried below the scree.
        struct FLedge{double X,Y,Width,Height,Yaw,Pitch;};
        constexpr FLedge Strata[]={
            {-8.7,-35.8,8.5,13.,-6.,-11.},{-4.3,-36.2,7.3,15.,14.,8.},
            {.6,-35.7,9.8,12.6,-10.,-3.},{4.9,-36.3,7.8,18.,8.,12.},
            {8.4,-36.1,6.9,16.,-8.,-13.},{13.1,-36.,8.,22.4,5.,4.}};
        for(auto L:Strata){
            if(!Rebuilt)Place(Scarp,{L.X,L.Y,.458*L.Height},{L.Width,7.2,L.Height},L.Yaw,L.Pitch);
            if(!Rebuilt)Place(Toe,{L.X-.6,-33.85,.23*L.Height},{L.Width*.84,4.16,.68*L.Height},L.Yaw-13.,L.Pitch*.5);
        }
        // Spill from the shattered low marker at the far edge of the channel.
        Place(Toe,{10.86,-8.34,.71},{2.31,2.64,1.82},38.,11.);
        FRandomStream Rock(781);
        for(int I=0;I<6;I++){
            const double X=-6.+I*4.4,Z=1.25+1.83*I+1.01*std::sin(I*1.85);
            Place(Wall,{X,-35.19,Z*.47},{6.37,6.18,Z+4.27},-5.+Rock.FRand()*9.,5.);
            Place(Toe,{X+.51,-32.75,Z*.39},{4.28,3.28,Z+1.11},-8.+14.*Rock.FRand(),-5.);
            for(int J=0;J<6;J++){
                const double Size=.19+Rock.FRand()*.64;
                Place(Gravel,{X+(Rock.FRand()-.5)*3.74,-31.39,.18*Size},
                      {Size*1.28,Size,Size*.89},Rock.FRand()*360.,-17.);
            }
        }
        // Scree lodges on the broken arch bed and at the outside of the
        // stanchions. Neither loose rock nor the scans change the capsule.
        for(int J=0;J<7;J++){
            const double X=34.66+J*1.19;
            Place(Toe,{X,-32.85,9.7},{1.48,1.87,.82+.93*Rock.FRand()},J*47.,J*5.-18.);
        }
        for(int J=0;J<12;J++){
            const double X=14.+J*1.68;
            for(int K=0;K<6;K++){
                const double R=.07+.16*Rock.FRand();
                Place(Gravel,{X+.67*Rock.FRand(),-27.74-.19*Rock.FRand(),9.55+.13*R},
                      {R*1.38,R,R*.67},J*19.+K*86.,Rock.FRand()*21.);
            }
        }
        UE_LOG(LogTemp,Display,TEXT("SALT_QUAY strata=%d talus=%d spalls=%d"),Wall?6:0,Toe?13:0,Gravel?108:0);
    }
    FRandomStream Seed(10717);
    auto Fan=[&](double X,double Y,double Size,int N){
        if(Size>.5) Place(Toe,{X,Y,Size*.17},{Size*1.19,Size*1.57,Size},Seed.FRand()*360.,-13.);
        for(int I=0;I<N;++I){
            const double A=Seed.FRand()*6.283185;
            const double R=.46+Seed.FRand()*1.7;
            const double D=(.1+Seed.FRand()*.34)*(.3+Size*.52)/R;
            Place(Gravel,{X+cos(A)*R*1.5,Y+sin(A)*R,.057*D},
                  {1.27*D,D,D*.59},Seed.FRand()*360.,Seed.FRand()*27.-11.);
        }
    };
    Fan(-14.1,2.15,2.45,11);
    Fan(-6.76,-1.9,1.84,7);
    Fan(3.4,23.87,2.19,8);
    Fan(-17.8,19.7,.41,9);
    Fan(-20.46,7.51,.34,11);
    Fan(53.1,17.3,1.84,6);
    Fan(66.1,20.8,1.34,7);
    if(ShorePass>=2){
        MillStones=Group(TEXT("stone_01"),true,1890);
        auto* Basket=Group(TEXT("wicker_basket_01"),true,2400);
        auto* Bucket=Group(TEXT("wooden_bucket_01"),true,2470);
        BasketReady=Basket!=nullptr;
        Place(Basket,{67.98,.77,SaltBasin::Floor-9.018},{.88,.62,.324},-21.);
        Place(Bucket,{72.72,14.18,SaltBasin::Floor-8.944},{.54,.50,.68},47.);
    }
    UE_LOG(LogTemp,Display,TEXT("SALT_SHORE pass=%d surface=%d below=%d"),ShorePass,ShoreGroups.Num(),CellarGroups.Num());
}
