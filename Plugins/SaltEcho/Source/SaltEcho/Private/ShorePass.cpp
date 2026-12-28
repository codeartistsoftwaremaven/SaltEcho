#include "SaltEchoHarbor.h"
#include "ShorePlacement.h"
#include "LostBasin.h"
#include "Materials/MaterialInterface.h"

void ASaltEchoHarbor::DressShore(bool Footing)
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
