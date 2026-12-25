#include "SaltEchoHarbor.h"
#include "BasinMesh.h"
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
    City.Build();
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
    TidePane=Add(City.Tide);
    TidePane->SetCastShadow(false);
    Lamp(TidePane,SaltScene::Foam,FLinearColor(.068,.37,.45),.89f);
    Lamp(TidePane,SaltScene::Silk,FLinearColor(.047,.44,.55),1.15f);
    Lamp(TidePane,SaltScene::Lake,FLinearColor(.012,.089,.103),.34f);
    Meter=Add(City.Float);
    Lamp(Meter,SaltScene::Light,FLinearColor(.14,.85,1.),2.1f);
    Wheel=Add(City.Dial);
    Wheel->SetCastShadow(false);
    Lamp(Wheel,SaltScene::Light,FLinearColor(.42,.88,.93),.36f);
    for(int I=0;I<SaltBasin::Districts;++I){
        auto* District=Add(City.Lamps[I]);
        District->SetCastShadow(false);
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
            Fog->SetFogHeightFalloff(On?.065f:.42f);
            Fog->SetFogDensity(On?.021f:.032f);
            Fog->SetFogInscatteringColor(On?FLinearColor(.018f,.077f,.112f):FLinearColor(.50f,.565f,.635f));
            Fog->SetStartDistance(On?1320.f:730.f);
        }
        for(auto& Part:DepthParts) Part->SetVisibility(On);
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
    TidePane->SetRelativeLocation(FVector(0,0,600.*Basin.Level));
    Meter->SetRelativeLocation(FVector(0,64.*Basin.Level,0));
    const FRotator Rot(0.,0.,Basin.Level*15.+SaltHarbor::Ease(Basin.Age/8.)*120.);
    const FVector Axis(10300.,0.,(SaltBasin::Floor+8.)*100.);
    Wheel->SetRelativeLocationAndRotation(Axis-Rot.RotateVector(Axis),Rot);
}
