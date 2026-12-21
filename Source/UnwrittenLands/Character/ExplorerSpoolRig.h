#pragma once

#if UE_BUILD_DEVELOPMENT
#include "ExplorerInteraction.h"
#include "ExplorerSpoolArt.h"

class APlayerController;
class UExplorerExpression;

struct FExplorerSpoolRig
{
    static UExplorerExpression* Host(APlayerController& PC);
    static TSharedPtr<FExplorerSpoolRig>* Slot(APlayerController& PC);
    static bool Supported(APlayerController& PC,bool CheckBones=true);
    static void Release(UExplorerExpression& Owner);

    bool Attach(APlayerController& PC,uint64 RunId,double Radius,FLinearColor Finish,double Stock);
    bool Bound(const APlayerController& PC) const;
    bool Same(uint64 RunId) const {return Id==RunId;}
    bool Matches(double R,FLinearColor C,double Length) const
    {return W.Radius==R && W.Stock==Length && Jacket==C;}
    bool Presented() const;
    bool Feed(double PaidCm,const FVector* End);
    void Remove();
    void Hide();

    template<class Pose>
    bool Fit(Pose& Arm,const FTransform& Mesh)
    {
        const int32 Shoulder=Arm.Find(TEXT("upperarm_r")), Elbow=Arm.Find(TEXT("lowerarm_r"));
        const int32 Wrist=Arm.Find(TEXT("hand_r")), Middle=Arm.Find(TEXT("middle_01_r"));
        const int32 Index=Arm.Find(TEXT("index_01_r")), Pinky=Arm.Find(TEXT("pinky_01_r"));
        if (Shoulder<0 || Elbow<0 || Wrist<0 || Middle<0 || Index<0 || Pinky<0) return false;
        auto P=[&](int32 I){return Arm.Bones[I].GetLocation();};
        const double Length=(P(Shoulder)-P(Elbow)).Size()+(P(Elbow)-P(Wrist)).Size();
        ExplorerInteraction::FHandle Grip;
        FQuat Frame;
        if (!Aim(Grip,Frame,Mesh.TransformPosition(P(Shoulder)),Length,(P(Middle)-P(Wrist)).Size()) ||
            !ExplorerInteraction::Grip(Arm,Mesh,Grip,true)) return false;
        const FVector Along=P(Middle)-P(Wrist),Span=P(Pinky)-P(Index);
        const FVector Inward=(Span^Along).GetSafeNormal();
        if (Inward.IsNearlyZero()) return false;
        const FVector Centre=P(Wrist)+Along*.78+Inward*2.35;
        return Place(Arm.Bones[Wrist],Mesh,Centre,Frame,Grip);
    }

private:
    bool Aim(ExplorerInteraction::FHandle& Grip,FQuat& Frame,const FVector& Shoulder,
             double ArmLength,double PalmLength) const;
    bool Place(const FTransform& Wrist,const FTransform& Mesh,const FVector& Centre,
               const FQuat& Frame,const ExplorerInteraction::FHandle& Grip);
    void Wind(double Left);
    void Connect(const FTransform& Axle);

    TWeakObjectPtr<APlayerController> Driver;
    TWeakObjectPtr<USkeletalMeshComponent> Body;
    TWeakObjectPtr<UProceduralMeshComponent> Handle,Drum,Lead;
    ExplorerSpool::FWinding W;
    ExplorerSpool::FSurface Shape;
    FLinearColor Jacket=FLinearColor::White;
    FVector Tail=FVector::ZeroVector;
    FVector LastLocal=FVector::ZeroVector;
    double LastLead=-1.;
    uint64 Id=0,LastFit=0;
    double DrawTime=0.,Remaining=-1.;
    bool bShown=false,bEnd=false;
};
#endif
