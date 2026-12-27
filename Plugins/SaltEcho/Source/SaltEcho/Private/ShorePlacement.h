#pragma once
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"

namespace SaltShore
{
// Match the authored footprint in metres even on scans with off-centre FBX pivots.
inline void Place(UInstancedStaticMeshComponent* Group,FVector Centre,FVector Span,double Yaw,double Tilt=0.)
{
    if(!Group) return;
    const auto Bounds=Group->GetStaticMesh()->GetBounds();
    const FVector Scale=Span*50./Bounds.BoxExtent;
    const FQuat Spin=FRotator(Tilt,Yaw,0.).Quaternion();
    Group->AddInstance(FTransform(Spin,Centre*100.-Spin.RotateVector(Bounds.Origin*Scale),Scale));
}
}
