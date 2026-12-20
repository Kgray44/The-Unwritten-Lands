#pragma once

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && !UE_SERVER
#include "WildStag.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"

namespace Wilds::CoastalReview
{
// One previously checked Coastal146 leader. Keep the terminal hoof's
// component rotation, so the foot and toe move vertically together.
// Never touch an asset, path, authority contact, or another herd member.
struct FootEdit
{
    int32 Upper,Lower,Foot;
    FQuat A,B,D;
    double Gap,Lift,Turn;
    int32 Patch;
};

template<class Floor>
bool FitHooves(UPoseableMeshComponent& Body,const UWildStagSet& Set,const FTransform& World,
               double Travel,bool Edges,Floor&& Ground,FootEdit (&Edits)[4])
{
    const auto& Ref=Set.Body->GetRefSkeleton();
    const auto& Bind=Ref.GetRefBonePose();
    auto& Local=Body.BoneSpaceTransforms;
    if (Bind.Num()<48 || Bind.Num()>64 || Bind.Num()!=Local.Num() || Set.Toes.Num()!=4 ||
        !Set.GroundPivot.Equals(FVector(15.71584,-30.99121,.01977),.001) ||
        !FMath::IsNearlyEqual(Set.ForwardCorrectionDegrees,-90.f,.001f) ||
        !World.GetScale3D().Equals(FVector(.752579),.00001) || !World.IsValid() ||
        !FMath::IsFinite(Travel) || Travel<0. || Travel>=1.) return false;
    FTransform Posed[64],Rest[64];
    for (int32 I=0;I<Bind.Num();++I)
    {
        const int32 Parent=Ref.GetParentIndex(I);
        if (Parent>=I || (Parent<0 && I!=0)) return false;
        Posed[I]=I ? Local[I]*Posed[Parent] : Local[I];
        Rest[I]=I ? Bind[I]*Rest[Parent] : Bind[I];
        if (!Posed[I].IsValid() || !Rest[I].IsValid() ||
            !Posed[I].GetScale3D().Equals(FVector::OneVector,.00001) ||
            !Rest[I].GetScale3D().Equals(FVector::OneVector,.00001)) return false;
    }
    // The reference witnesses checked by Genesis.CheckCoastalLods and
    // their imported toe origins, before the leader scale and yaw.
    const FVector Soles[4]={{22.78343,27.43462,.42678},{-5.46902,39.57490,.27240},
                            {35.92020,-73.82790,.55310},{-4.73920,-48.07367,.39871}};
    const FVector Origins[4]={{22.90132,22.00170,4.06164},{-9.43335,35.47445,4.06163},
                              {31.88317,-79.49319,3.16347},{.44665,-52.54769,3.16331}};
    uint64 Seen=0;
    for (int32 I=0;I<4;++I)
    {
        int32 Chain[6];
        Chain[0]=Ref.FindBoneIndex(Set.Toes[I]);
        for (int32 J=0;J<6;++J)
        {
            if (J) Chain[J]=Ref.GetParentIndex(Chain[J-1]);
            const int32 Joint=Chain[J];
            if (!Bind.IsValidIndex(Joint)) return false;
            if (J<5)
            {
                if (Seen&(uint64(1)<<Joint)) return false;
                Seen|=uint64(1)<<Joint;
            }
        }
        const int32 Toe=Chain[0],Foot=Chain[1],Hock=Chain[2],Lower=Chain[3],Upper=Chain[4],Base=Chain[5];
        if (!Rest[Toe].GetLocation().Equals(Origins[I],.035)) return false;
        const auto Point=[&](int32 Bone)
        {
            return Posed[Bone].TransformPosition(Rest[Bone].InverseTransformPosition(Soles[I]));
        };
        const auto Tip=Point(Toe);
        if (!Tip.Equals(Point(Foot),.01)) return false;
        const auto Sole=World.TransformPosition(Tip);
        auto& Edit=Edits[I];
        if (Edges)
        {
            // A shared contact surface avoids a pose jump when the camera
            // switches detail. Average the extremal points on each support
            // plane across the author mesh and both native reductions.
            // StagPatch.envelope reproduces the 25 probes and hock shares.
            struct Contact { FVector Position; double Share; };
            static const Contact Samples[]={
                {{24.76333372,27.43906450,0.14139057},0.000000000},
                {{18.45715022,20.74385071,0.59525954},0.018741072},
                {{26.21984625,19.81438748,0.34955878},0.030465291},
                {{19.74668352,27.64118544,0.25734167},0.000000000},
                {{27.81838075,26.47921769,0.27823995},0.000000000},
                {{21.57747523,29.22744894,0.26075257},0.000000000},
                {{-8.73842069,41.52525982,0.03267827},0.000000000},
                {{-13.04178166,32.74641323,0.35306430},0.002417844},
                {{-4.98271259,35.89721155,0.43810647},0.017285484},
                {{-14.46012282,40.28838889,0.31628418},0.000000000},
                {{-5.38048506,38.90636349,0.21063437},0.000000000},
                {{-6.72069411,32.58716742,0.57288630},0.029617052},
                {{31.42561794,-77.75930619,0.36961015},0.014567508},
                {{35.88982010,-82.25401568,0.43701010},0.023815146},
                {{36.37293975,-74.31253513,0.42594699},0.000000000},
                {{28.72550106,-82.16741736,0.62251892},0.056158639},
                {{30.89386082,-73.80011288,0.47098421},0.000000000},
                {{27.97069144,-78.29564945,0.54453838},0.014867374},
                {{32.89689072,-83.30663967,0.42430269},0.040501434},
                {{1.40049807,-46.32215468,0.24187389},0.000000000},
                {{-2.82786790,-56.34050989,0.37622584},0.071508969},
                {{-3.83738080,-47.21245464,0.27727790},0.000000000},
                {{4.30310583,-53.18121409,0.50481639},0.016444791},
                {{-4.76145562,-53.33411686,0.41441983},0.000000000},
                {{2.93713983,-55.52778729,0.52276111},0.009129310}
            };
            constexpr int32 Begin[]={0,6,12,19,25};
            for (int32 J=Begin[I];J<Begin[I+1];++J)
            {
                const auto& Sample=Samples[J];
                const auto Anchor=[&](int32 Bone)
                {
                    return Posed[Bone].TransformPosition(Rest[Bone].InverseTransformPosition(Sample.Position));
                };
                const auto Fore=Anchor(Toe);
                if (!Fore.Equals(Anchor(Foot),.01)) return false;
                const auto WorldEdge=World.TransformPosition(Fore+Sample.Share*(Anchor(Hock)-Fore));
                auto FloorEdge=WorldEdge;
                if (!Ground(FloorEdge)) return false;
                const double Distance=WorldEdge.Z-FloorEdge.Z;
                if (!FMath::IsFinite(Distance)) return false;
                if (J==Begin[I] || Distance<Edit.Gap)
                {
                    Edit.Gap=Distance;
                    Edit.Patch=J;
                }
            }
            // Preserve full stride. Never press a lifted hoof down
            // during travel. Taper descent faster than upward relief.
            const double Delta=FMath::Clamp(.165-Edit.Gap,-1.,7.5);
            Edit.Lift=Delta*(1.-Travel)*(Delta<0. ? FMath::Max(0.,1.-Travel*10.) : 1.);
        }
        else
        {
            auto FloorPoint=Sole;
            if (!Ground(FloorPoint)) return false;
            Edit.Gap=Sole.Z-FloorPoint.Z;
            Edit.Lift=FMath::Clamp(.05-Edit.Gap,0.,6.)*(1.-Travel);
            Edit.Patch=-1;
        }
        Edit.Turn=0.;
        if (FMath::Abs(Edit.Lift)<=.0001) continue;
        const auto A=Posed[Upper].GetLocation(),B=Posed[Lower].GetLocation(),D=Posed[Foot].GetLocation();
        const auto Target=D+World.InverseTransformVector(FVector(0.,0.,Edit.Lift));
        // Treat lower limb and hock as one rigid link. Keep the existing
        // bend direction. A singular or excessive turn rejects all edits.
        const double AB=FVector::Dist(A,B),BD=FVector::Dist(B,D),L=FVector::Dist(A,Target);
        if (L>=AB+BD-.01 || L<=FMath::Abs(AB-BD)+.01) return false;
        const auto Axis=(Target-A)/L;
        const auto Pole=(B-A)-Axis*((B-A)|Axis);
        if (Pole.SizeSquared()<.0625) return false;
        const double Along=(AB*AB+L*L-BD*BD)/(2.*L);
        const FVector Raised=A+Axis*Along+Pole.GetSafeNormal()*FMath::Sqrt(FMath::Max(0.,AB*AB-Along*Along));
        const auto Swing=FQuat::FindBetweenVectors(B-A,Raised-A);
        const auto Bend=FQuat::FindBetweenVectors(D-B,Target-Raised);
        Edit.Turn=FMath::RadiansToDegrees(FMath::Max(Swing.GetAngle(),Bend.GetAngle()));
        if (!FMath::IsFinite(Edit.Turn) || Edit.Turn>32. ||
            !(A+Swing.RotateVector(B-A)+Bend.RotateVector(D-B)).Equals(Target,.001)) return false;
        Edit.Upper=Upper;
        Edit.Lower=Lower;
        Edit.Foot=Foot;
        const auto UpperWorld=Swing*Posed[Upper].GetRotation();
        Edit.A=(Posed[Base].GetRotation().Inverse()*UpperWorld).GetNormalized();
        Edit.B=(UpperWorld.Inverse()*Bend*Posed[Lower].GetRotation()).GetNormalized();
        Edit.D=((Bend*Posed[Hock].GetRotation()).Inverse()*Posed[Foot].GetRotation()).GetNormalized();
        if (!Edit.A.IsNormalized() || !Edit.B.IsNormalized() || !Edit.D.IsNormalized()) return false;
        // Independently replay the proposed locals before writing even
        // one limb. The correction must neither slide nor tilt the foot.
        FTransform Replayed=Posed[Base];
        for (int32 J=4;J>=0;--J)
        {
            auto Link=Local[Chain[J]];
            if (J==4) Link.SetRotation(Edit.A);
            if (J==3) Link.SetRotation(Edit.B);
            if (J==1) Link.SetRotation(Edit.D);
            Replayed=Link*Replayed;
        }
        const auto Result=World.TransformPosition(Replayed.TransformPosition(Rest[Toe].InverseTransformPosition(Soles[I])));
        if (!Replayed.GetRotation().Equals(Posed[Toe].GetRotation(),.00001) ||
            !Result.Equals(Sole+FVector(0.,0.,Edit.Lift),.001)) return false;
    }
    for (const auto& Edit:Edits)
    {
        if (FMath::Abs(Edit.Lift)<=.0001) continue;
        Local[Edit.Upper].SetRotation(Edit.A);
        Local[Edit.Lower].SetRotation(Edit.B);
        Local[Edit.Foot].SetRotation(Edit.D);
    }
    return true;
}
}
#endif
