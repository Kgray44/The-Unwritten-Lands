#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "InstalledWindfallUE.h"
#include "Survivor.h"

namespace Verdant::Relics::NurseLog::Installed
{
// One inspection of the undressed nine-event installation. Run after
// component registration, before handing any shelter to the census.
// This is independent of InspectAll, which also needs the replacement
// surface, registered local growth and the bonded epiphyte meshes.
struct FFooting
{
    FReport Detail{};
    uint64 EventId=0;
    int32 Logs=0,Arches=0,PadTargets=0,KeelDatums=0,Air=0,Stops=0;

    bool Check(const Bodies::FHost& Host,const FirstGrowth::Candidates& Sites,
               uint64 Generation,UPrimitiveComponent& Surface)
    {
        *this=FFooting{};
        auto* Owner=Host.HostIsland.Get();
        if (!IsInGameThread() || !Owner || !Owner->GetWorld() || !Host.Current(Generation) ||
            Generation<=Sites.Token || Host.Receipt!=Wood || !Survivor::Detail::Exact(Sites) ||
            !Surface.IsRegistered() || !Surface.IsQueryCollisionEnabled() ||
            Surface.GetOwner()!=Owner) return false;
        const auto Map=Owner->GetActorTransform();
        const auto& UP=FVector::UpVector;
        if (!Map.GetScale3D().Equals(FVector::OneVector,.00001) ||
            !Map.GetUnitAxis(EAxis::Z).Equals(UP,.00001)) return false;

        const auto CheckOne=[&](uint64 Id,unsigned Code,const Frame& PoseExpected,const Event* Log){
            EventId=Id;
            const auto Piece=Locate(Host,Id,Code);
            const auto* Spec=Art::Find(Code);
            FTransform T;
            if (!Spec || !Piece || Piece->Pose!=PoseExpected ||
                !Piece->Component->GetInstanceTransform(Piece->Instance,T,true) ||
                !T.Equals(Bodies::Local(PoseExpected)*Map,.0001)) return false;
            if (Log)
            {
                if (!Spec->Keel || Log->Token!=Sites.Token || !Rails(*Piece,Surface,*Owner,Detail)) return false;
                for (const auto& K:Log->Keel)
                {
                    const FVector P=Map.TransformPosition(100.*Bodies::Vector(K.Floor));
                    FHitResult H;
                    if (!GroundContact(Surface,P+UP*18.,P-UP*18.,H) ||
                        !(FVector::Distance(H.ImpactPoint,P)<=.1)) return false;
                    ++KeelDatums;
                }
                ++Logs;
            }
            else if (Code==Undercut) ++Arches;
            else return false;

            if (!Spec->Feet.empty())
            {
                if (Spec->Feet.size()>7) return false;
                const int32 Count=int32(Spec->Feet.size());
                PadTargets+=4*Count;
                for (int32 L=0;L<4;++L)
                {
                    bool Crossed[7]{};
                    Detail.WoodTier=L;
                    if (!Faces(Piece->Component->GetStaticMesh(),L,[&](const FTri& F){
                        for (int32 I=0;I<Count;++I)
                            if (!Crossed[I] && Buried(Surface,T,F,&Spec->Feet[I],Detail)) Crossed[I]=true;
                    })) return false;
                    for (int32 I=0;I<Count;++I)
                    {
                        Detail.Part=I;
                        if (!Crossed[I]) return false;
                        ++Detail.Pads;
                    }
                }
                Detail.Part=Detail.WoodTier=INDEX_NONE;
            }
            // No object filters. Require the correct item on both channels.
            const auto PathTest=[&](FVector A,FVector B,float R,bool Stop){
                for (const auto Channel:{ECC_Visibility,ECC_Pawn})
                {
                    FHitResult H;
                    const bool Block=Owner->GetWorld()->SweepSingleByChannel(H,T.TransformPosition(A),
                        T.TransformPosition(B),FQuat::Identity,Channel,FCollisionShape::MakeSphere(R));
                    if (H.bStartPenetrating || Block!=Stop || (Stop && !Piece->Hit(H)))
                    {
                        UE_LOG(LogTemp,Warning,TEXT("WOODLAND_REJECT stage=path event=%llu channel=%d stop=%d block=%d item=%d component=%s"),
                            uint64(Id),int(Channel),int(Stop),int(Block),H.Item,*GetNameSafe(H.GetComponent()));
                        return false;
                    }
                    if (Stop) ++Stops;
                    else ++Air;
                }
                return true;
            };
            if (Spec->Chamber)
            {
                const FVector Centre(100.*Spec->Mouth.X,100.*Spec->Mouth.Y,19.);
                const FVector X=FVector::ForwardVector;
                // A straight continuation of the wood's axis can enter a
                // hillside outside the lip. Follow the measured bed on the
                // exterior, retaining the direct control and the full inside
                // sweep. Occupied arches also require the independent Wilds
                // dry lane, resting contacts, body, rear wall and turn checks.
                if ((Code==Uprooted || Code==Undercut) && FParse::Param(FCommandLine::Get(),TEXT("WoodlandGroundPath")))
                {
                    FVector Previous=FVector::ZeroVector;
                    double MaxLift=0.;
                    int Straight=0;
                    for (const auto Channel:{ECC_Visibility,ECC_Pawn})
                    {
                        FHitResult Direct;
                        if (Owner->GetWorld()->SweepSingleByChannel(Direct,T.TransformPosition(Centre-X*160.),
                            T.TransformPosition(Centre+X*52.),FQuat::Identity,Channel,FCollisionShape::MakeSphere(15.f)))
                        {
                            if (Direct.GetComponent()!=&Surface) return false;
                            ++Straight;
                        }
                    }
                    if (Straight==1) return false;
                    // Stay in the original vertical corridor, with no horizontal
                    // detours. Each 10 cm segment must clear both channels.
                    for (int32 K=0;K<=16;++K)
                    {
                        const FVector Nominal=T.TransformPosition(Centre-X*(160.-10.*K));
                        FHitResult Bed;
                        if (!GroundContact(Surface,Nominal+UP*40.,Nominal-UP*60.,Bed)) return false;
                        FVector Next=Nominal;
                        if (K<16) Next.Z=Bed.ImpactPoint.Z+19.;
                        const double Lift=FMath::Abs(Next.Z-Nominal.Z);
                        if (Lift>16.) return false;
                        MaxLift=FMath::Max(MaxLift,Lift);
                        if (K)
                        {
                            if (FMath::Abs(Next.Z-Previous.Z)>7.) return false;
                            for (const auto Channel:{ECC_Visibility,ECC_Pawn})
                            {
                                FHitResult Hit;
                                if (Owner->GetWorld()->SweepSingleByChannel(Hit,Previous,Next,FQuat::Identity,
                                    Channel,FCollisionShape::MakeSphere(15.f)) || Hit.bStartPenetrating) return false;
                            }
                        }
                        Previous=Next;
                    }
                    if (!PathTest(Centre,Centre+X*52.,15.f,false)) return false;
                    UE_LOG(LogTemp,Display,TEXT("WOODLAND_EXTERIOR event=%llu generation=%llu straight_blocked=%d segments=16 max_delta_cm=%.5f"),
                        uint64(Id),Generation,Straight,MaxLift);
                }
                else if (!PathTest(Centre-X*160.,Centre+X*52.,15.f,false)) return false;
                if (!PathTest(Centre+X*52.,Centre+X*128.,15.f,true)) return false;
            }
            else if (Code!=Hollow || !PathTest({-36.,0.,23.},{46.,0.,23.},10.f,false) ||
                     !PathTest({46.,0.,23.},{96.,0.,23.},8.f,true)) return false;
            if (Log)
            {
                for (double X:{110.,300.,550.,580.})
                    if (!PathTest({X,0.,160.},{X,0.,15.},2.f,true)) return false;
            }
            return true;
        };
        for (const auto& E:Sites.Logs) if (!CheckOne(E.Id,E.Code,E.Bed.Pose,&E)) return false;
        for (const auto& A:Sites.Arches) if (!CheckOne(A.Id,A.Code,A.Bed.Pose,nullptr)) return false;
        EventId=Treefall;
        const auto Storm=Locate(Host,Treefall,Uprooted);
        if (!Storm || !Cavities(Host,*Storm,Detail)) return false;
        EventId=0;
        return Logs==6 && Arches==3 && PadTargets==144 && Detail.Pads==PadTargets && Detail.Sheets==24 &&
            Detail.RailHits==378 && KeelDatums==66 && Air==18 && Stops==66 &&
            Host.Current(Generation) && Survivor::Detail::Exact(Sites);
    }
};
}
#endif
