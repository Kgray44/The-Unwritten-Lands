#pragma once

#if UE_BUILD_DEVELOPMENT
#include "ExplorerInteraction.h"
#include "ProceduralMeshComponent.h"

class APlayerController;
class UExplorerExpression;

// One local attachment per possessed explorer. No local tool inventory,
// hit detection or permission state. Component ownership stays with Wren.
struct FExplorerCutterRig
{
    static TSharedPtr<FExplorerCutterRig>* Slot(APlayerController& PC);
    static bool Supported(APlayerController& PC,bool CheckBones=true);
    static void Release(UExplorerExpression& Host);
    bool Attach(APlayerController& PC);
    bool Bound(const APlayerController& PC) const;
    bool Presented() const;
    void Hide();
    void Remove();
    void Start(const FVector& Point);

    struct FMotion
    {
        ExplorerInteraction::FHandle Handle;
        double Press=0.,Reach=0.;
        bool First=false;
    };

    bool Aim(FMotion& Out,const FVector& Shoulder,double ArmLength,double PalmLength) const;
    bool Place(const FMotion& Motion,const FTransform& Hand,const FVector& Middle,const FVector& Span,
               const FTransform& Mesh);

    template<class Pose>
    bool Fit(Pose& Arm,const FTransform& Mesh)
    {
        const int32 Shoulder=Arm.Find(TEXT("upperarm_r"));
        const int32 Elbow=Arm.Find(TEXT("lowerarm_r"));
        const int32 Wrist=Arm.Find(TEXT("hand_r"));
        const int32 Middle=Arm.Find(TEXT("middle_01_r"));
        const int32 Index=Arm.Find(TEXT("index_01_r"));
        const int32 Pinky=Arm.Find(TEXT("pinky_01_r"));
        if (Shoulder<0 || Elbow<0 || Wrist<0 || Middle<0 || Index<0 || Pinky<0) return false;
        auto P=[&](int32 I){return Arm.Bones[I].GetLocation();};
        const double Length=(P(Shoulder)-P(Elbow)).Size()+(P(Elbow)-P(Wrist)).Size();
        FMotion M;
        if (!Aim(M,Mesh.TransformPosition(P(Shoulder)),Length,(P(Middle)-P(Wrist)).Size())) return false;
        if (!ExplorerInteraction::Grip(Arm,Mesh,M.Handle,true)) return false;
        return Place(M,Arm.Bones[Wrist],P(Middle),P(Pinky)-P(Index),Mesh);
    }

private:
    TWeakObjectPtr<APlayerController> Driver;
    TWeakObjectPtr<USkeletalMeshComponent> Body;
    TWeakObjectPtr<UProceduralMeshComponent> Hook,Blade,UpperJaw,LowerJaw;
    uint64 LastFit=0;
    double DrawTime=0.,UseTime=-10.;
    FVector Hit=FVector::ZeroVector;
    uint32 Serial=0;
    bool bShown=false;
};
#endif
