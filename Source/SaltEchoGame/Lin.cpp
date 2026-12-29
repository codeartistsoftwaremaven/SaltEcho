#include "EchoGameMode.h"
#include "FieldKit.h"
#include "SaltEchoHarbor.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkinnedAssetCommon.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
int DriverFor(const FString& Bone)
{
    const bool Right=Bone.EndsWith(TEXT("R"));
    const FString Stem=Bone.LeftChop(1);
    if(Stem==TEXT("Thigh")) return Right?5:1;
    if(Stem==TEXT("Shin")) return Right?6:2;
    if(Stem==TEXT("Arm")) return Right?7:3;
    if(Stem==TEXT("Forearm")) return Right?8:4;
    if(Stem==TEXT("Foot")) return Right?10:9;
    if(Stem==TEXT("Palm") || Stem==TEXT("Tip0")) return Right?13:12;
    if(Stem==TEXT("Digits") || Stem.StartsWith(TEXT("Tip"))) return Right?16:15;
    if(Stem==TEXT("Look") || Stem==TEXT("Lid"))return 11;
    if(Bone==TEXT("Head") || Bone==TEXT("Tie")) return 11;
    if(Bone==TEXT("Harness")) return 14;
    return 0;
}
FVector Anchor(int Id)
{
    const auto V=SaltKit::Pivot[Id];
    return FVector(V.X,V.Y,V.Z)*100.;
}
}

bool ASurveyor::LoadLin()
{
    int32 Mode=1;
    FParse::Value(FCommandLine::Get(),TEXT("SurveyorPass="),Mode);
    if(Mode!=1){
        UE_LOG(LogTemp,Display,TEXT("SALT_SURVEYOR off legacy=17"));
        return false;
    }
    auto* Asset=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Harbor/Surveyor/SK_Lin.SK_Lin"),nullptr,LOAD_NoWarn);
    TArray<UMaterialInterface*> Cloth;
    if(Asset)for(const auto& Section:Asset->GetMaterials()){
        const FString Name=Section.MaterialSlotName.ToString();
        auto* Mat=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Harbor/Surveyor/M_%s.M_%s"),*Name,*Name),nullptr,LOAD_NoWarn);
        if(Mat)Cloth.Add(Mat);
    }
    if(!Asset || Cloth.Num()!=Asset->GetMaterials().Num() || (Cloth.Num()!=9 && Cloth.Num()!=6) || Asset->GetRefSkeleton().GetNum()!=40){
        UE_LOG(LogTemp,Warning,TEXT("SALT_SURVEYOR fallback mesh=%d bones=%d materials=%d"),Asset!=nullptr,Asset?Asset->GetRefSkeleton().GetNum():0,Cloth.Num());
        return false;
    }
    const auto& Ref=Asset->GetRefSkeleton();
    BindLin=Ref.GetRefBonePose();
    PoseLin.SetNum(BindLin.Num());
    for(int I=0;I<BindLin.Num();++I){
        if(I)BindLin[I]*=BindLin[Ref.GetParentIndex(I)];
        Drivers.Add(DriverFor(Ref.GetBoneName(I).ToString()));
    }
    // Derive the interchange axis and unit conversion from the shoulder seam.
    const int L=Drivers.Find(3),R=Drivers.Find(7);
    if(L<0 || R<0)return false;
    const FVector Right=BindLin[R].GetLocation()-BindLin[L].GetLocation();
    const FQuat Axis=FQuat::FindBetweenNormals(Right.GetSafeNormal(),FVector::RightVector);
    const double Scale=43./Right.Size();
    for(auto& B:BindLin)B*=FTransform(Axis,FVector::ZeroVector,FVector(Scale));
    Lin=NewObject<UPoseableMeshComponent>(this);
    Lin->SetupAttachment(Joints[0]);
    Lin->SetSkinnedAssetAndUpdate(Asset);
    Lin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Lin->SetCanEverAffectNavigation(false);
    Lin->BoundsScale=1.42f;
    for(int I=0;I<Cloth.Num();++I){
        auto* Dye=UMaterialInstanceDynamic::Create(Cloth[I],this);
        Veils.Add(Dye);
        Lin->SetMaterial(I,Dye);
    }
    Lin->RegisterComponent();
    Lin->AddTickPrerequisiteActor(this);
    AnimateLin(0,0,0,false);
    UE_LOG(LogTemp,Display,TEXT("SALT_SURVEYOR on Lin bones=%d materials=%d shoulder=%s scale=%.4f"),BindLin.Num(),Cloth.Num(),*BindLin[L].GetLocation().ToString(),Scale);
    return true;
}

void ASurveyor::AnimateLin(float Dt,float Weight,float Study,bool Scope)
{
    // Resolve the measured gait and the rail solver first, then retarget in
    // component space. Empty driver nodes never draw geometry on this path.
    FTransform Drives[SaltKit::JointCount];
    for(int I=0;I<SaltKit::JointCount;I++)
        Drives[I]=Joints[I]->GetComponentTransform().GetRelativeTransform(Joints[0]->GetComponentTransform());
    const bool FreeHands=Haul<0 && !Bow.InMotion() && Study==0;
    LensTime=FreeHands?FMath::Clamp(LensTime+(Scope?1.65f:-2.1f)*Dt,0.f,1.f):0.f;
    const double Raise=SaltHarbor::Ease(LensTime);
    if(FreeHands && Raise==0. && Site.IsValid()){
        const auto& Story=Site->State();
        const double Age=Story.Answer>=0.?Story.Answer:Story.Voyage;
        if(Age>=0. && Age<.96){
            const double Reach=SaltHarbor::Ease(Age/.21)*SaltHarbor::Ease((.96-Age)/.41);
            const double Pull=SaltHarbor::Ease((Age-.21)/.39);
            FVector P=Anchor(7);
            const FRotator Gesture[]={{92.-55.*Pull,0.,-13.},{31.+Pull*24.,0.,0.},{-14.,0.,0.},{42.,0.,0.}};
            FQuat Chain=FQuat::Identity;
            int K=0;
            for(int I:{7,8,13,16}){
                Chain=Chain*Gesture[K++].Quaternion();
                auto Old=Drives[I];
                Drives[I].Blend(Old,FTransform(Chain,P),Reach);
                const int Next=I==7?8:I==8?13:16;
                P+=Chain.RotateVector(Anchor(Next)-Anchor(I));
            }
        }
    }
    if(Raise>0.)for(int Side:{-1,1}){
        // Two bone reach, with the elbows hanging outboard of the brass tube.
        const int Upper=Side<0?3:7;
        const int Palm=Side<0?12:13;
        FVector Base=Anchor(Upper);
        FVector Wrist(Side<0?25.:16.,Side<0?-4.:8.,Side<0?150.:153.);
        const FVector Line=(Wrist-Base).GetSafeNormal();
        const double D=(Wrist-Base).Size();
        const double X=(D*D+29.4*29.4-27.3*27.3)/(2.*D);
        FVector Bend(0.,Side*.67,-1.);
        const FVector Elbow=Base+Line*X+(Bend-Line*(Bend|Line)).GetSafeNormal()*FMath::Sqrt(29.4*29.4-X*X);
        auto Swing=[&](int Id,FVector P,FVector To){
            FTransform Goal(FQuat::FindBetweenNormals(-FVector::UpVector,(To-P).GetSafeNormal()),P);
            FTransform From=Drives[Id];
            Drives[Id].Blend(From,Goal,Raise);
        };
        Swing(Upper,Base,Elbow);
        Swing(Upper+1,Elbow,Wrist);
        const FVector Tip=Wrist+FVector(1.,-Side*3.,7.);
        Swing(Palm,Wrist,Tip);
        Swing(Palm+3,Tip,Tip+FVector(0.,-Side*5.,1.));
    }
    const FVector RearAxis=Drives[5].GetRotation().RotateVector(-FVector::UpVector);
    if(Haul>=0.f){
        const FVector Up=Lin->GetComponentTransform().InverseTransformVectorNoScale(FVector::UpVector);
        for(int Leg:{1,5}){
            const SaltKit::CanalTurn Turn(Haul,Leg==5);
            const int Foot=Leg==1?9:10;
            const FVector Hip=Drives[Leg].GetLocation();
            const FVector Axis=(Drives[Foot].GetLocation()-Hip).GetSafeNormal();
            const FQuat KneeSwing(Axis,Turn.Pole);
            const FQuat Outward(Up,Turn.Yaw);
            for(int I:{Leg,Leg+1,Foot}){
                auto& Limb=Drives[I];
                const FQuat Swing=I==Foot?Outward:Outward*KneeSwing;
                Limb.SetLocation(Hip+Swing.RotateVector(Limb.GetLocation()-Hip));
                Limb.SetRotation((Swing*Limb.GetRotation()).GetNormalized());
                Limb.AddToTranslation(FVector(0.,100.*Turn.Sway,0.));
            }
        }
        // Set the palm plane down on the stone. Both digit drivers share the
        // same rigid transform while the fingers bear weight, including the thumb.
        const FTransform Root=Lin->GetComponentTransform();
        for(int Side:{-1,1}){
            const int Arm=Side<0?3:7;
            const int Palm=Side<0?12:13;
            const double Support=SaltHarbor::Ease((Haul-.16)/.116)*
                SaltHarbor::Ease(((Side<0?.644:.672)-Haul)/.117);
            if(Support<=0.)continue;
            const FVector Base=Anchor(Arm);
            const FVector Target(5436.8,GetActorLocation().Y+Side*21.5,-15426.+1.74);
            // On release move the wrist along a rising arc *before* solving
            // the elbow. A linear mix of two solved forearms dips below the
            // deck while the fingers rotate from horizontal to vertical.
            const bool Releasing=Haul>.515f;
            FVector Goal=Root.InverseTransformPosition(Target);
            if(Releasing){
                const FVector Free=Drives[Palm].GetLocation();
                Goal=FMath::Lerp(Free,Goal,Support);
                FVector World=Root.TransformPosition(Goal);
                World.Z=FMath::Max(World.Z,Target.Z+20.*(1.-Support));
                Goal=Root.InverseTransformPosition(World);
            }
            const FVector Delta=Goal-Base;
            const FVector Line=Delta.GetSafeNormal();
            const double D=FMath::Clamp(Delta.Size(),3.,56.66);
            const FVector Wrist=Base+Line*D;
            const double Along=(D*D+29.4*29.4-27.3*27.3)/(2.*D);
            const FVector FreeElbow=(Drives[Arm+1].GetLocation()-Base).GetSafeNormal();
            const FVector Pole(-.6,Side*.51,-1.);
            const FVector Out=Releasing?FMath::Lerp(FreeElbow,Pole,Support):Pole;
            const FVector Elbow=Base+Line*Along+(Out-Line*(Out|Line)).GetSafeNormal()*
                FMath::Sqrt(FMath::Max(0.,29.4*29.4-Along*Along));
            auto BlendJoint=[&](int I,FQuat Q,FVector P){
                const FTransform Old=Drives[I];
                Drives[I].Blend(Old,FTransform(Q,P),Releasing?1.:Support);
            };
            BlendJoint(Arm,FQuat::FindBetweenNormals(-FVector::UpVector,(Elbow-Base).GetSafeNormal()),Base);
            BlendJoint(Arm+1,FQuat::FindBetweenNormals(-FVector::UpVector,(Wrist-Elbow).GetSafeNormal()),Elbow);
            const FQuat Flat=Root.GetRotation().Inverse()*FRotationMatrix::MakeFromXY(
                FVector(0,-Side,0),FVector(0,0,Side)).ToQuat();
            const FQuat Hand=Releasing?FQuat::Slerp(Drives[Palm].GetRotation(),Flat,Support):Flat;
            const FQuat Digits=Releasing?FQuat::Slerp(Drives[Palm+3].GetRotation(),Flat,Support):Flat;
            BlendJoint(Palm,Hand,Wrist);
            BlendJoint(Palm+3,Digits,Wrist+Hand.RotateVector(Anchor(Palm+3)-Anchor(Palm)));
        }
    }
    GloveError=-1.;
    const auto& Ref=Lin->GetSkinnedAsset()->GetRefSkeleton();
    for(int I=0;I<BindLin.Num();++I){
        const int Id=Drivers[I];
        const FName Name=Ref.GetBoneName(I);
        const auto& B=BindLin[I];
        FQuat Rot=Drives[Id].GetRotation();
        FVector Pos=Drives[Id].TransformPosition(B.GetLocation()-Anchor(Id));
        if(Name==TEXT("GoreL") || Name==TEXT("GoreR")){
            // Lift one front panel per bent thigh; the centre zip shares both.
            const int Leg=Name==TEXT("GoreL")?1:5;
            const FVector Axis=Leg==5?RearAxis:Drives[Leg].GetRotation().RotateVector(-FVector::UpVector);
            const double Angle=FMath::RadiansToDegrees(FMath::Atan2(Axis.X,-Axis.Z));
            const double Fold=SaltKit::PanelLift(Angle);
            Pos+=FVector(4.6,0.,16.5)*Fold;
            if(Leg==1 && Haul>=0.f){
                const auto Gather=SaltKit::FrontTuck(Haul);
                Pos+=FVector(0.,100.*Gather.Y,100.*Gather.Z);
            }else if(Leg==5 && Haul>=0.f)Pos.Z+=100.*SaltKit::RearGather(Haul);
        }
        if(Name==TEXT("LookL") || Name==TEXT("LookR") || Name==TEXT("LidL") || Name==TEXT("LidR")){
            const double Time=GetWorld()->GetTimeSeconds();
            const double Blink=SaltHarbor::Ease(1.-FMath::Abs(FMath::Fmod(Time+1.36,4.27)-.12)/.103);
            const bool Lid=Name==TEXT("LidL") || Name==TEXT("LidR");
            const double Glance=FMath::Sin(Time*1.37)*.093;
            const FVector Adjust=Lid?FVector(.19*Blink,0.,-.74*Blink):
                FVector(-.39*Blink,Glance,(Study>0.?-.123:.019)*Study);
            Pos+=Rot.RotateVector(Adjust);
        }
        if(Name==TEXT("Transit")){
            Pos=FMath::Lerp(Pos,FVector(19.,3.,160.),Raise);
            Pos.X+=12.*FMath::Sin(Raise*PI);
        }
        if(Name==TEXT("Tie"))
            Rot=Rot*FRotator(-PackTilt*.9,0.,Weight*6.*FMath::Sin(Stride-.51)).Quaternion();
        if(Name==TEXT("Chest"))
            Rot=Rot*FRotator(0.,-2.9*Weight*FMath::Sin(Stride),0.).Quaternion();
        if(Name==TEXT("Neck"))
            Rot=FQuat::Slerp(Rot,Drives[11].GetRotation(),.37);
        PoseLin[I]=FTransform(Rot*B.GetRotation(),Pos,B.GetScale3D());
        Lin->SetBoneTransformByName(Name,PoseLin[I],EBoneSpaces::ComponentSpace);
        if(Haul>=.32f && Haul<.355f && (Name==TEXT("DigitsL") || Name==TEXT("DigitsR"))){
            // Palms and digits have identical deformation during the locked
            // interval. Use the lowest glove vertex over the edge, in cm.
            const int Sign=Id==15?-1:1;
            const FVector Pad(3.941,Sign*19.786,75.149);
            const FVector At=Lin->GetComponentTransform().TransformPosition(
                PoseLin[I].TransformPosition(B.InverseTransformPosition(Pad)));
            const FVector OnStone(5445.451,GetActorLocation().Y+Sign*17.559,-15426.);
            GloveError=FMath::Max(GloveError,FVector::Distance(At,OnStone));
        }
        if(Haul>=0 && FParse::Param(FCommandLine::Get(),TEXT("SaltContacts"))){
            // Centimetres. Also capture complete skin transforms for offline glove verification.
            auto Probe=[&](FVector P){return Lin->GetComponentTransform().TransformPosition(
                PoseLin[I].TransformPosition(B.InverseTransformPosition(P)));};
            if(Name==TEXT("Pelvis") || Id==1 || Id==2 || Id==5 || Id==6 || Id==9 || Id==10 ||
               Name==TEXT("PalmL") || Name==TEXT("PalmR") || Name==TEXT("DigitsL") || Name==TEXT("DigitsR")){
                const auto O=Probe(FVector::ZeroVector);
                UE_LOG(LogTemp,Display,TEXT("SALT_TRANSFER %llu %.5f %.6f %d %s %s %s %s %s"),
                    static_cast<unsigned long long>(GFrameCounter),GetWorld()->GetTimeSeconds(),Haul,ClimbingUp?1:-1,
                    *Name.ToString(),*O.ToString(),*(Probe(FVector(100,0,0))-O).ToString(),
                    *(Probe(FVector(0,100,0))-O).ToString(),*(Probe(FVector(0,0,100))-O).ToString());
            }
            if(Id==12 || Id==13 || Id==15 || Id==16){
                const auto O=Probe(FVector::ZeroVector);
                UE_LOG(LogTemp,Display,TEXT("SALT_GLOVE %llu %.6f %d %s %s %s %s"),
                    static_cast<unsigned long long>(GFrameCounter),Haul,Id,*O.ToString(),
                    *(Probe(FVector(100,0,0))-O).ToString(),*(Probe(FVector(0,100,0))-O).ToString(),
                    *(Probe(FVector(0,0,100))-O).ToString());
            }
            FVector P;
            if(Name==TEXT("PalmL") || Name==TEXT("PalmR"))P=Probe(Anchor(Id)+FVector(0,0,-10));
            else if(Name==TEXT("ShinL") || Name==TEXT("ShinR"))P=Probe(Anchor(Id)+FVector(9,0,1.4));
            else if(Name==TEXT("FootL") || Name==TEXT("FootR"))P=Probe(Anchor(Id)+FVector(19.4,0,-9.6));
            else if(Id==14)P=Probe(FVector(-33,0,121));
            else continue;
            UE_LOG(LogTemp,Display,TEXT("SALT_TOUCH %llu %.6f %s %.4f %.4f %.4f"),
                static_cast<unsigned long long>(GFrameCounter),Haul,*Name.ToString(),P.X,P.Y,P.Z);
        }
    }
}
