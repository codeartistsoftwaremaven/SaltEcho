#include "SaltEchoHarbor.h"
#include "BasinMesh.h"
#include "Components/StaticMeshComponent.h"
#include "BerthMesh.h"
#include "Dwelling.h"
#include "WeavingHall.h"
#include "Components/BoxComponent.h"
#include "ShorePlacement.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

void ASaltEchoHarbor::BuildBasin()
{
    SaltBasin::Vault City;
    City.Build(BasketReady);
    auto Add=[&](SaltScene::Mesh& Data){
        auto* Part=MakeMesh(Data);
        DepthParts.Add(Part);
        Part->SetVisibility(false);
        return Part;
    };
    auto* Echo=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Harbor/M_Echo.M_Echo"));
    auto Lamp=[&](UProceduralMeshComponent* Part,int Tone,FLinearColor C,float Power){
        auto* MI=UMaterialInstanceDynamic::Create(Echo?Echo:Base.Get(),this);
        MI->SetVectorParameterValue(TEXT("Color"),C);
        MI->SetScalarParameterValue(TEXT("Reveal"),1.f);
        MI->SetScalarParameterValue(TEXT("Power"),Power);
        Part->SetMaterial(Tone,MI);
        return MI;
    };
    auto* Stone=Add(City.Stone);
    Lamp(Stone,SaltScene::Light,FLinearColor(.19,.77,.92),1.2f);
    auto* Lane=Add(City.Street);
    if(auto* Wall=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Harbor/Quarter/M_Quay.M_Quay")))
        Lane->SetMaterial(SaltScene::Shale,Wall);
    if(auto* Wood=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Harbor/Quarter/M_Boards.M_Boards")))
        Lane->SetMaterial(SaltScene::Rope,Wood);
    Lamp(Lane,SaltScene::Light,FLinearColor(.138,.815,.963),2.1f);
    StairGrille=Add(City.Entry);
    WaterGate=Add(City.Door);
    auto Stop=[&](double X,double Z,FVector Extent){
        auto* Box=NewObject<UBoxComponent>(this);
        Box->SetupAttachment(RootComponent);
        Box->InitBoxExtent(Extent);
        Box->SetRelativeLocation(FVector(X,3.65,SaltBasin::Floor+Z)*100.);
        Box->SetCollisionProfileName(TEXT("BlockAll"));
        Box->SetGenerateOverlapEvents(false);
        Box->SetCanEverAffectNavigation(false);
        Box->RegisterComponent();
        return Box;
    };
    StairStop=Stop(33.59,.54,FVector(39.,157.,54.));
    SealStop=Stop(86.58,-7.89,FVector(28.,140.,147.));
    TidePane=Add(City.Tide);
    TidePane->SetCastShadow(false);
    Lamp(TidePane,SaltScene::Foam,FLinearColor(.068,.37,.45),.39f)->SetScalarParameterValue(TEXT("Reveal"),.48f);
    if(auto* Wet=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Harbor/M_Weathered.M_Weathered"))){
        auto* Skin=UMaterialInstanceDynamic::Create(Wet,this);
        Skin->SetVectorParameterValue(TEXT("Color"),FLinearColor(.039f,.136f,.157f));
        Skin->SetScalarParameterValue(TEXT("Surface"),3.f);
        Skin->SetScalarParameterValue(TEXT("Metal"),.27f);
        TidePane->SetMaterial(SaltScene::Ink,Skin);
    }
    Lamp(TidePane,SaltScene::Silk,FLinearColor(.047,.44,.55),1.15f);
    Lamp(TidePane,SaltScene::Lake,FLinearColor(.009,.071,.086),.29f)->SetScalarParameterValue(TEXT("Reveal"),.39f);
    Meter=Add(City.Float);
    Lamp(Meter,SaltScene::Light,FLinearColor(.14,.85,1.),2.1f);
    SaltBasin::Dwelling Home;
    auto* Ruin=Add(Home.Ruin);
    Ruin->SetMaterial(SaltScene::Shale,Lane->GetMaterial(SaltScene::Shale));
    Lamp(Ruin,SaltScene::Light,FLinearColor(.17,.83,.94),1.75f);
    Spindle=Add(Home.Wheel);
    Lamp(Spindle,SaltScene::Light,FLinearColor(.06,.66,.95),2.7f);
    Hoarfrost=Add(Home.Crust);
    Hoarfrost->SetRelativeLocation(FVector(71.9,5.39,SaltBasin::Floor-9.26)*100.);
    Warp=Add(Home.Loom);
    Warp->SetCastShadow(false);
    Lamp(Warp,SaltScene::Light,FLinearColor(.06,.91,.89),1.48f);
    Lamp(Warp,SaltScene::Silk,FLinearColor(.99,.46,.084),1.5f);
    SaltBasin::WeavingHall Hall(MillStones!=nullptr);
    double Heading=19.;
    for(const auto& Chip:Hall.Rubble){
        const auto& P=Chip.Centre;
        const auto& S=Chip.Span;
        SaltShore::Place(MillStones.Get(),{P.X,P.Y,P.Z},{S.X,S.Y,S.Z},Heading);
        Heading+=137.51;
    }
    auto* Masonry=Add(Hall.Stone);
    Masonry->SetMaterial(SaltScene::Shale,Lane->GetMaterial(SaltScene::Shale));
    Masonry->SetMaterial(SaltScene::Rope,Lane->GetMaterial(SaltScene::Rope));
    Lamp(Masonry,SaltScene::Light,FLinearColor(.11,.67,1.),1.74f);
    // Pigment receives the actual shaft lights. Only the reconstruction and
    // the optical afterimage use the brighter emissive blue.
    auto Indigo=[&](UProceduralMeshComponent* Part,float Gloss){
        auto* Dye=UMaterialInstanceDynamic::Create(Base.Get(),this);
        Dye->SetVectorParameterValue(TEXT("Color"),FLinearColor(.018,.084,.19));
        Dye->SetScalarParameterValue(TEXT("Surface"),3.f);
        Dye->SetScalarParameterValue(TEXT("Rough"),Gloss);
        Part->SetMaterial(SaltScene::Hull,Dye);
    };
    Indigo(Masonry,.29f);
    MillWheel=Add(Hall.Drive);
    MillTeeth=Add(Hall.Repair);
    MillReed=Add(Hall.Reed);
    MillDust=Add(Hall.Motes);
    MillDust->SetCastShadow(false);
    Lamp(MillDust,SaltScene::Foam,FLinearColor(.82,.66,.44),.44f)->SetScalarParameterValue(TEXT("Reveal"),.021f);
    Lamp(MillDust,SaltScene::Silk,FLinearColor(.95,.68,.36),.85f);
    auto* WetStone=UMaterialInstanceDynamic::Create(Base.Get(),this);
    WetStone->SetVectorParameterValue(TEXT("Color"),FLinearColor(.014,.047,.063));
    WetStone->SetScalarParameterValue(TEXT("Rough"),.12f);
    Masonry->SetMaterial(SaltScene::Lake,WetStone);
    GhostDrive=Add(Hall.Transmission);
    MovingShuttle=Add(Hall.Shuttle);
    BluePennant=Add(Hall.Pennant);
    auto* Cloth=Add(Hall.Textile);
    for(auto* Part:{GhostDrive.Get(),MillTeeth.Get(),MillReed.Get(),MovingShuttle.Get(),BluePennant.Get(),Cloth}){
        Part->SetCastShadow(false);
        Lamp(Part,SaltScene::Hull,FLinearColor(.012,.061,.49),.85f);
        Lamp(Part,SaltScene::Light,FLinearColor(.12,.57,1.),1.42f);
        Lamp(Part,SaltScene::Silk,FLinearColor(1.,.57,.167),Part==MovingShuttle.Get()?4.3f:1.48f);
    }
    Indigo(Cloth,.91f);
    if(ShorePass>=2){
        if(auto* Linen=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Harbor/Shore/M_rough_linen.M_rough_linen"),nullptr,LOAD_NoWarn)){
            auto* Weft=UMaterialInstanceDynamic::Create(Linen,this);
            Weft->SetVectorParameterValue(TEXT("Color"),FLinearColor(.018,.084,.19));
            Cloth->SetMaterial(SaltScene::Hull,Weft);
        }
    }
    Lamp(Cloth,SaltScene::Light,FLinearColor(.038,.28,.44),.65f);
    Lamp(Cloth,SaltScene::Silk,FLinearColor(.73,.44,.16),.51f);
    SaltBasin::Berth Quay;
    Add(Quay.Posts);
    Mooring=Add(Quay.Hawser);
    Phantom=Add(Quay.Trace);
    Breakers=Add(Quay.Wake);
    for(auto* Part:{Phantom.Get(),Breakers.Get()}){
        Part->SetCastShadow(false);
        Lamp(Part,SaltScene::Light,FLinearColor(.066,.72,.91),Part==Phantom.Get()?2.3f:1.4f);
        Lamp(Part,SaltScene::Silk,Part==Phantom.Get()?FLinearColor(1.,.57,.12):FLinearColor(.03,.47,.55),
            Part==Phantom.Get()?3.6f:.85f);
    }
    Wheel=Add(City.Dial);
    Wheel->SetCastShadow(false);
    Lamp(Wheel,SaltScene::Light,FLinearColor(.42,.88,.93),.36f);
    for(int I=0;I<SaltBasin::Districts;++I){
        auto* District=Add(City.Lamps[I]);
        District->SetCastShadow(false);
        if(I==8)Crest=District;
        Lines.Add(Lamp(District,SaltScene::Light,FLinearColor(.043,.72,1.),0.f));
        Lines.Add(Lamp(District,SaltScene::Silk,FLinearColor(.84,.38,.095),0.f));
    }
    auto Pool=[&](double X,double Y,double Z,FLinearColor Color,float Reach){
        auto* Bulb=NewObject<UPointLightComponent>(this);
        Bulb->SetupAttachment(RootComponent);
        Bulb->SetRelativeLocation(FVector(X,Y,Z+SaltBasin::Floor)*100.);
        Bulb->SetLightColor(Color);
        Bulb->SetCastShadows(false);
        Bulb->SetAttenuationRadius(Reach*100.f);
        Bulb->SetIntensity(0);
        Bulb->RegisterComponent();
        Pools.Add(Bulb);
    };
    Pool(81.,3.,26.,FLinearColor(.19,.69,.97),67.);
    Pool(42.,-15.,8.,FLinearColor(.2,.63,.93),41.);
    Pool(26.,3.,6.,FLinearColor(.95,.59,.32),16.);
    Pool(12.,0.,2.7,FLinearColor(.21,.84,1.),9.);
    Pool(5.,-1.,2.8,FLinearColor(.53,.64,1.),8.);
    Pool(31.2,1.6,2.84,FLinearColor(1.f,.69f,.39f),5.8);
    Pool(30.,-3.,3.65,FLinearColor(.23f,.76f,1.f),9.2);
    Pool(40.,5.,.5,FLinearColor(.27,.84,1.),16.);
    Pool(51.,2.,-4.,FLinearColor(.95,.51,.23),13.);
    Pool(59.,5.,-3.5,FLinearColor(.22,.64,1.),16.);
    Pool(68.,1.,-6.2,FLinearColor(1.,.48,.21),8.8);
    Pool(73.,5.,-7.,FLinearColor(.23,.79,.91),8.);
    Pool(80.,2.,-5.9,FLinearColor(1.,.58,.29),10.);
    Pool(83.,6.,-6.,FLinearColor(.21,.68,1.),8.);
    Pool(92.,1.,-1.5,FLinearColor(.28,.83,1.),15.);
    Pool(51.,7.,3.,FLinearColor(.39,.69,.83),15.);
    Pool(69.,2.17,-7.09,FLinearColor(1.,.684,.31),5.8);
    Pool(71.71,4.91,-7.22,FLinearColor(.215,.72,.92),5.4);
    Pool(64.,2.63,-7.89,FLinearColor(.98,.59,.31),4.1);
    Pool(68.76,8.32,-7.14,FLinearColor(.17,.57,1.),5.);
    Pool(68.75,14.11,-4.77,FLinearColor(.99,.51,.21),9.);
    Pool(72.1,11.62,-7.28,FLinearColor(.14,.55,1.),6.);
    Pool(65.8,11.,-6.5,FLinearColor(.98,.58,.32),5.7);
    Pool(68.75,15.02,-7.21,FLinearColor(.21,.7,1.),6.);
    Pool(65.01,13.56,-9.06,FLinearColor(.96,.54,.23),2.68);
    Pool(70.59,13.56,-9.06,FLinearColor(.86,.69,.52),2.44);
    Torch=NewObject<USpotLightComponent>(this);
    Torch->SetupAttachment(RootComponent);
    Torch->SetLightColor(FLinearColor(1.f,.873f,.65f));
    Torch->SetCastShadows(false);
    Torch->SetInnerConeAngle(26.f);
    Torch->SetOuterConeAngle(51.f);
    Torch->SetAttenuationRadius(1400.f);
    Torch->SetIntensity(0);
    Torch->RegisterComponent();
}
void ASaltEchoHarbor::Lighting(const FVector& Eye,const FRotator& Direction,float Narrow)
{
    if(!Torch) return;
    Torch->SetWorldLocationAndRotation(Eye+FVector(0,0,1.8),Direction);
    const bool On=Basin.Inside;
    const float Close=FMath::Clamp(Narrow,0.f,1.f);
    Torch->SetIntensity(On?FMath::Lerp(2300.f,675.f,Close)*(1.f-float(Basin.Reveal)):Close*527.f);
    if(On && (Basin.Finds.Reconstruct || Basin.Finds.Active))Torch->SetIntensity(66.f);
    if(On!=Below){
        Below=On;
        TInlineComponentArray<UDirectionalLightComponent*> Sunlight;
        GetComponents(Sunlight);
        for(auto* Source:Sunlight){
            if(On){
                Daylight.Add(Source,Source->Intensity);
                Source->SetIntensity(Source->Intensity*(Source->CastShadows?.012f:.136f));
            }else if(const float* Saved=Daylight.Find(Source)) Source->SetIntensity(*Saved);
        }
        if(!On)Daylight.Reset();
        // The two floors are 145 m apart. Referencing the upper lake bed
        // underground would put the entire lower chamber inside dense fog.
        if(auto* Fog=FindComponentByClass<UExponentialHeightFogComponent>()){
            Fog->SetVolumetricFog(!On);
            Fog->SetFogHeightFalloff(On?.065f:.235f);
            Fog->SetFogDensity(On?.021f:.069f);
            Fog->SetFogInscatteringColor(On?FLinearColor(.018f,.077f,.112f):FLinearColor(.657f,.583f,.526f));
            Fog->SetStartDistance(On?1320.f:730.f);
        }
        for(auto& Part:DepthParts) Part->SetVisibility(On);
        if(TideLock) TideLock->SetVisibility(!On);
        if(HighCloud) HighCloud->SetVisibility(!On);
        for(auto& Part:ShoreGroups) Part->SetVisibility(!On);
        for(auto& Part:CellarGroups) Part->SetVisibility(On);
        if(!On) for(auto& Bulb:Pools) Bulb->SetIntensity(0);
    }
    if(!On) return;
    for(int I=0;I<SaltBasin::Districts;++I){
        float Bright=float(Basin.Lights(I));
        Lines[2*I]->SetScalarParameterValue(TEXT("Power"),.015f+Bright*(I==8?5.6f:2.5f));
        Lines[2*I+1]->SetScalarParameterValue(TEXT("Power"),.012f+Bright*1.41f);
    }
    Pools[0]->SetIntensity(153000.f+float(Basin.Lights(7))*710000.f);
    Pools[1]->SetIntensity(76000.f+float(Basin.Lights(0))*151000.f);
    Pools[2]->SetIntensity(2200.f);
    Pools[3]->SetIntensity(740.f);
    Pools[4]->SetIntensity(1320.f);
    Pools[5]->SetIntensity(1620.f);
    Pools[6]->SetIntensity(1350.f+float(Basin.Lights(0))*3020.f);
    const float Rise=float(SaltHarbor::Ease((Basin.Age-6.9)/1.2));
    StairGrille->SetRelativeLocation(FVector(0.,0.,-124.*Rise));
    StairStop->SetCollisionEnabled(Basin.StairOpen()?ECollisionEnabled::NoCollision:ECollisionEnabled::QueryOnly);
    const float Lift=float(SaltHarbor::Ease(Basin.Gate));
    WaterGate->SetRelativeLocation(FVector(0.,0.,Lift*312.));
    SealStop->SetCollisionEnabled(Basin.Gate>=.98?ECollisionEnabled::NoCollision:ECollisionEnabled::QueryOnly);
    static const float Lux[]={10400,8400,11400,3080,2730,4600,2800,13800,16100};
    for(int I=0;I<9;++I) Pools[I+7]->SetIntensity(Lux[I]*(I==7?Lift:Rise));
    Pools[16]->SetIntensity(Rise*2450.f);
    Pools[17]->SetIntensity(Rise*1540.f);
    Pools[18]->SetIntensity(Rise*830.f);
    Pools[19]->SetIntensity(Rise*2100.f);
    Pools[20]->SetIntensity(Rise*10500.f);
    Pools[21]->SetIntensity(Rise*2550.f);
    const double Cycle=Basin.Finds.Cycle;
    const float Beat=Basin.Finds.Running?float(SaltBasin::WeavingHall::Beat(Cycle)):0.f;
    Pools[22]->SetIntensity(Rise*(5270.f+Beat*1780.f));
    Pools[24]->SetIntensity(Rise*(326.f+Beat*85.f));
    Pools[25]->SetIntensity(Rise*(275.f+Beat*55.f));
    Pools[23]->SetIntensity(Rise*(Basin.Finds.Running?5400.f:680.f));
    Pools[23]->SetRelativeLocation(FVector(68.75+SaltBasin::WeavingHall::Stroke(Cycle)*.52*int(Basin.Finds.Running),
        15.02,SaltBasin::Floor-7.21)*100.);
    const auto Hub=SaltBasin::WeavingHall::Centre();
    const FVector Centre(Hub.X*100.,Hub.Y*100.,Hub.Z*100.);
    const FRotator Rotation(0.,0.,FMath::RadiansToDegrees(SaltBasin::WeavingHall::Turn(Cycle)));
    for(auto* Part:{MillWheel.Get(),MillTeeth.Get()})
        Part->SetRelativeLocationAndRotation(Centre-Rotation.RotateVector(Centre),Rotation);
    MillTeeth->SetVisibility(Basin.Finds.Running);
    MillReed->SetVisibility(Basin.Finds.Running);
    MillReed->SetRelativeLocation(FVector(0.,-24.*Beat,-9.*Beat));
    MillDust->SetRelativeLocation(FVector(4.*std::sin(Basin.Age*.45),2.*std::cos(Basin.Age*.61),0.));
    GhostDrive->SetVisibility(Basin.Finds.Running);
    MovingShuttle->SetVisibility(Basin.Finds.Running);
    MovingShuttle->SetRelativeLocation(FVector(100.*SaltBasin::WeavingHall::Stroke(Basin.Finds.Cycle),0.,0.));
    const double Clock=FMath::Max(0.,Basin.Age);
    TidePane->SetRelativeLocation(FVector(5.1*std::sin(Clock*.91),3.6*std::cos(Clock*.72),
        600.*Basin.Level+.9*std::sin(Clock*1.73)));
    Meter->SetRelativeLocation(FVector(0,64.*Basin.Level,0));
    Spindle->SetVisibility(!Basin.Finds.Found(2));
    Hoarfrost->SetVisibility(Basin.Finds.Clear()<.998);
    Hoarfrost->SetRelativeScale3D(FVector(1.,1.,1.-.99*Basin.Finds.Clear()));
    Warp->SetVisibility(Basin.Finds.Reconstruct);
    const auto& Signal=Basin.Signal;
    const double Wind=SaltHarbor::Ease((Signal.Time-1.1)/3.);
    Mooring->SetRelativeLocation(FVector(94.,6.51,SaltBasin::Floor-5.12)*100.);
    const double Drop=5.63-2.31*Wind;
    Mooring->SetRelativeRotation(FRotator(0.,0.,FMath::RadiansToDegrees(std::atan2(Drop,8.53))));
    Mooring->SetRelativeScale3D(FVector(1.,std::hypot(8.53,Drop)/8.53,1.-Wind*.977));
    Breakers->SetVisibility(Signal.Time>.25);
    Breakers->SetRelativeLocation(FVector(-995.*(1.-SaltHarbor::Ease((Signal.Time-.25)/4.)),
        3.5*std::sin(Clock*1.94),1.5*std::sin(Clock*2.81)));
    BluePennant->SetVisibility(Signal.Glass && Basin.Finds.Restored);
    BluePennant->SetRelativeLocation(FVector(0.,1.7*std::sin(Clock*1.25),2.8*std::sin(Clock*1.67)));
    Phantom->SetVisibility(Signal.Glass);
    Phantom->SetRelativeLocation(FVector(0.,0.,2.8*std::sin(Clock*1.67)));
    const FRotator Rot(0.,0.,Basin.Level*15.+SaltHarbor::Ease(Basin.Age/8.)*120.);
    const FVector Axis(10300.,0.,(SaltBasin::Floor+8.)*100.);
    const FRotator Spin(0.,0.,360.*SaltHarbor::Ease((Signal.Time-2.25)/7.));
    Crest->SetRelativeLocationAndRotation(Axis-Spin.RotateVector(Axis),Spin);
    Wheel->SetRelativeLocationAndRotation(Axis-Rot.RotateVector(Axis),Rot);
}
