#pragma once

// Host includes this adapter only in the private H01 editor trial. No island
// installer, input binding, save slot or network surface lives here.
#if WITH_EDITOR && __has_include("../Homestead/Homestead.h")
#include "JointRecord.h"
#include "Mount.h"
#include "../Homestead/HomeRules.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "Misc/Crc.h"
#include "Serialization/MemoryWriter.h"

namespace Ingenuity
{
struct FJoint
{
    FJoint()=default;
    FJoint(const FJoint&)=delete;
    FJoint& operator=(const FJoint&)=delete;
    AIngenuityBench* Get() const { return Live.Get(); }
    FGuid Device() const { return Guid(Key.Device); }
    FGuid Left() const { return Guid(Key.Left); }
    FGuid Right() const { return Guid(Key.Right); }

    // Before mutating the previous island. An absent device is not a
    // zero-part machine. The latter still owns water, energy and both bays.
    static bool Preflight(FGuid World,uint32 Digest,const TArray<uint8>& Data)
    {
        if (Data.IsEmpty()) return true;
        JointKey Saved{};
        Machine State;
        return DecodeJoint(View(Data),Id(World),Digest,Saved,State);
    }

    // After H01 has restored and realized its records. Final player and
    // occupancy checks are performed again by ClearMount during Install.
    static bool Validate(const UHomestead& H,const TArray<uint8>& Data)
    {
        if (Data.IsEmpty()) return true;
        JointKey Saved{};
        Machine State;
        return ReadRecord(H,Data,Saved,State);
    }

    bool Install(UHomestead& H,AHorizonController& PC,FGuid DeviceId,FGuid A,FGuid B,int32 Serial)
    {
        JointKey Proposed{};
        if (Device().IsValid() || Get() || H.InUse.IsBound() || H.State().Serial!=Serial ||
            !MakeKey(H,DeviceId,A,B,Proposed) || PC.GetWorld()!=H.GetWorld() ||
            !PC.IsLocalController() || !H.ClearMount(PC,H.State().World,Serial,A,B)) return false;
        const auto Pose=Frame(H,A,B);
        if (!Pose) return false;
        auto* Rig=H.GetWorld()->SpawnActor<AIngenuityBench>(Pose->GetLocation(),Pose->Rotator());
        if (!Rig) return false;
        Rig->StructureId=DeviceId;
        if (!BindClearedBays(H,*Rig,PC,A,B,Serial))
        {
            Rig->Destroy();
            return false;
        }
        // Match ClearMount's reserved volume, including a packed bed. The
        // first bay is at (13,-210,-6) in rig space. Rig destruction on
        // unload or rollback removes the box with the rest of the machine.
        const double HalfHeight=HomePhysics::RigHeight*.5;
        auto* Blocker=NewObject<UBoxComponent>(Rig);
        Blocker->SetupAttachment(Rig->GetRootComponent());
        Blocker->InitBoxExtent(FVector(HomePhysics::RigHalfX,HomePhysics::RigHalfY,HalfHeight));
        Blocker->SetRelativeLocation(FVector(13.,-30.,HalfHeight-5.));
        Blocker->SetCanEverAffectNavigation(false);
        Blocker->SetGenerateOverlapEvents(false);
        Blocker->CanCharacterStepUpOn=ECB_No;
        Blocker->SetCollisionObjectType(ECC_WorldDynamic);
        Blocker->SetCollisionResponseToAllChannels(ECR_Ignore);
        Blocker->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
        Blocker->SetCollisionResponseToChannel(ECC_Camera,ECR_Block);
        Blocker->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Blocker->RegisterComponent();
        if (!Blocker->IsRegistered())
        {
            if (H.InUse.IsBoundToObject(Rig)) H.InUse.Unbind();
            Rig->Destroy();
            return false;
        }
        Key=Proposed;
        Live=Rig;
        return true;
    }

    bool Store(const UHomestead& H,TArray<uint8>& Out) const
    {
        const auto* Rig=Get();
        if (!Device().IsValid())
        {
            if (Rig || H.InUse.IsBound()) return false;
            Out.Reset();
            return true;
        }
        JointKey Current{};
        if (!Rig || !H.InUse.IsBoundToObject(Rig) || Rig->StructureId!=Device() ||
            !MakeKey(H,Device(),Left(),Right(),Current) || !(Current==Key)) return false;
        const auto Pose=Frame(H,Left(),Right());
        TArray<uint8> Inner;
        if (!Pose || !Rig->GetActorTransform().Equals(*Pose,.01) ||
            !Rig->SavePayload(H.State().World,Inner)) return false;
        JointPayload Bytes{};
        if (!EncodeJoint(Key,Rig->Read(),Bytes)) return false;
        Out.Reset();
        Out.Append(Bytes.data(),int32(Bytes.size()));
        return true;
    }

    // The host keeps the previous record for recovery before calling this.
    // Never clear a different device's veto, even on a failed restore.
    bool Unload(UHomestead& H)
    {
        auto* Rig=Get();
        if (!Device().IsValid()) return !Rig && !H.InUse.IsBound();
        if (!Rig || !H.InUse.IsBoundToObject(Rig) || Rig->StructureId!=Device() ||
            Rig->GetWorld()!=H.GetWorld() || Rig->GetNetMode()!=NM_Standalone ||
            !Rig->HasAuthority() || !Rig->Destroy()) return false;
        if (!H.InUse.IsBound() || H.InUse.IsBoundToObject(Rig)) H.InUse.Unbind();
        Live.Reset();
        Key={};
        return true;
    }

    bool Restore(UHomestead& H,AHorizonController& PC,const TArray<uint8>& Data)
    {
        if (Device().IsValid() || Get() || H.InUse.IsBound()) return false;
        if (Data.IsEmpty()) return true;
        JointKey Saved{};
        Machine State;
        Payload Inner{};
        if (!ReadRecord(H,Data,Saved,State) || !Encode(State,Saved.World,Saved.Device,Inner)) return false;
        TArray<uint8> Body;
        Body.Append(Inner.data(),int32(Inner.size()));
        if (!Install(H,PC,Guid(Saved.Device),Guid(Saved.Left),Guid(Saved.Right),H.State().Serial))
            return false;
        if (Get()->RestorePayload(H.State().World,Body)) return true;
        Unload(H);
        return false;
    }

    static bool RejectsForeign(const UHomestead& H,const TArray<uint8>& Data)
    {
        JointKey Saved{};
        Machine State;
        if (!ReadRecord(H,Data,Saved,State)) return false;
        // A sound CRC on a well-formed record cannot grant a missing bay.
        const FGuid Foreign=FGuid::NewGuid();
        if (H.State().Find(Foreign)) return false;
        Saved.Right=Id(Foreign);
        JointPayload Bytes{};
        if (!EncodeJoint(Saved,State,Bytes)) return false;
        TArray<uint8> Changed;
        Changed.Append(Bytes.data(),int32(Bytes.size()));
        return Preflight(H.State().World,H.Island().Digest,Changed) && !Validate(H,Changed);
    }

    // Exercise real command admission at the gate. No direct solver writes.
    bool BeginLift(AHorizonController& PC)
    {
        auto* Rig=Get();
        if (!Rig || Rig->Read().Parts!=0) return false;
        FInspection Seen;
        for (int N=0;N<4;++N)
        {
            if (!Rig->InspectFor(&PC,Seen) || !Rig->Request(&PC,Seen,Action::Snap)) return false;
            if (N==0 && Rig->Request(&PC,Seen,Action::Snap)) return false;
            if (N==1) Prior=Seen; // same counter as a newly restored rig
        }
        if (!Rig->InspectFor(&PC,Seen)) return false;
        auto Wrong=Seen;
        Wrong.FarSupport=Wrong.Support;
        if (Rig->Request(&PC,Wrong,Action::Open)) return false;
        for (int N=0;N<4;++N)
            if (!Rig->InspectFor(&PC,Seen) || !Rig->Request(&PC,Seen,Action::Open)) return false;
        UE_LOG(LogTemp,Display,TEXT("INGENUITY_JOINT assembled=4 stale_rejected=1 foreign_rejected=1"));
        return Rig->Read().Parts==4 && Rig->Read().Gate==4;
    }

    bool CheckLift(AHorizonController& PC) const
    {
        const auto* Rig=Get();
        FInspection Seen;
        if (!Rig || !Rig->InspectFor(&PC,Seen) || Seen.Rows.Num()!=19 ||
            Seen.Structure!=Device() || Seen.Support!=Left() || Seen.FarSupport!=Right()) return false;
        const auto& M=Rig->Read();
        return M.Valid() && !M.Wind && M.Gate==4 && M.Mode==Lift && M.Speed>0. &&
            M.Height>0. && M.Height<M.Top && M.Tanks.UpperM3<.9 && M.Tanks.LowerM3>.1 &&
            FMath::Abs(M.ResidualJ())<1.e-7;
    }

    bool CheckResume(AHorizonController& PC,const TArray<uint8>& Data)
    {
        if (!CheckLift(PC)) return false;
        auto* Rig=Get();
        FInspection Current;
        if (!Rig->InspectFor(&PC,Current) || !Current.Installation.IsValid()) return false;
        // Exercise a real pre-unload ticket, with all other command guards
        // satisfied. A fresh host has no such ticket and cannot prove replay
        // rejection just by presenting an invalid installation ID.
        auto Control=Rig->Read();
        if (!Prior.Installation.IsValid() || Prior.Installation==Current.Installation ||
            Prior.World!=Current.World || Prior.Structure!=Current.Structure ||
            Prior.Support!=Current.Support || Prior.FarSupport!=Current.FarSupport ||
            Prior.Revision!=Current.Revision || !Control.Command(Action::Brake) ||
            Rig->Request(&PC,Prior,Action::Brake)) return false;
        const auto& M=Rig->Read();
        JointPayload Bytes{};
        if (!EncodeJoint(Key,M,Bytes) || Data.Num()!=int32(Bytes.size()) ||
            FMemory::Memcmp(Data.GetData(),Bytes.data(),Bytes.size())!=0) return false;
        UE_LOG(LogTemp,Display,TEXT("INGENUITY_JOINT resumed=1 bytes=%d stale_rejected=1 high_L=%.6f lift_m=%.8f rad_s=%.8f residual_J=%.12f"),
            Data.Num(),1000.*M.Tanks.UpperM3,M.Height,M.Speed,M.ResidualJ());
        return true;
    }

private:
    JointKey Key{};
    TWeakObjectPtr<AIngenuityBench> Live;
    FInspection Prior;
    static Identity Id(FGuid G) { return {G.A,G.B,G.C,G.D}; }
    static FGuid Guid(const Identity& I) { return FGuid(I[0],I[1],I[2],I[3]); }
    static std::span<const std::uint8_t> View(const TArray<uint8>& Data)
    {
        return {Data.GetData(),size_t(Data.Num())};
    }
    static TOptional<FTransform> Frame(const UHomestead& H,FGuid A,FGuid B)
    {
        const auto* First=H.State().Find(A);
        const auto* Second=H.State().Find(B);
        if (!First || !Second) return {};
        const auto Origin=H.Island().GetActorLocation();
        return MountFrame(FTransform(First->Facing(),Origin+First->At),
                          FTransform(Second->Facing(),Origin+Second->At));
    }
    static bool MakeKey(const UHomestead& H,FGuid DeviceId,FGuid A,FGuid B,JointKey& Out)
    {
        const auto& Ledger=H.State();
        if (!H.GetWorld() || H.GetWorld()->GetNetMode()!=NM_Standalone ||
            !H.GetOwner() || !H.GetOwner()->HasAuthority() || !H.CollisionReady() ||
            !DeviceId.IsValid() || Ledger.Find(DeviceId) || DeviceId==Ledger.World ||
            !A.IsValid() || !B.IsValid() || A==B || A==Ledger.World || B==Ledger.World ||
            !HomeRules::Supported(Ledger) || !Frame(H,A,B)) return false;
        const auto& Island=H.Island();
        if (Island.IsShowcase() || Island.WorldId!=Ledger.World || !Ledger.World.IsValid() ||
            Island.Recipe.Version<1 || Island.AuthoredRevision<1) return false;
        // Hash canonical local geometry, not rebased world positions, padding,
        // live serial or an unrelated furnishing elsewhere on the island.
        TArray<uint8> Layout;
        FMemoryWriter Ar(Layout);
        for (FGuid Bay : {A,B})
        {
            auto P=*Ledger.Find(Bay);
            if (P.Builder!=UHomestead::Host() || !HomeRules::Post(P.Kind) ||
                P.Kind==EHomeKind::Dock || P.At.ContainsNaN() || P.Turn>=24) return false;
            uint8 Kind=uint8(P.Kind);
            Ar << P.Builder << P.Base << P.At.X << P.At.Y << P.At.Z << P.Turn << Kind << P.Socket;
        }
        if (Ar.IsError()) return false;
        const auto* First=Ledger.Find(A);
        const auto* Second=Ledger.Find(B);
        for (const auto& P : Ledger.Pieces)
            if (HomeRules::IntersectsRig(P,*First,*Second)) return false;
        // The live island already computed its terrain digest. Do not
        // resample the entire terrain to validate two mount sockets.
        Out={Id(Ledger.World),Id(DeviceId),Id(A),Id(B),Island.Digest,
             uint32(Island.Recipe.Version),uint32(Island.AuthoredRevision),
             FCrc::MemCrc32(Layout.GetData(),Layout.Num())};
        return true;
    }
    static bool ReadRecord(const UHomestead& H,const TArray<uint8>& Data,JointKey& Saved,Machine& State)
    {
        JointKey Expected{};
        return DecodeJoint(View(Data),Id(H.State().World),H.Island().Digest,Saved,State) &&
            MakeKey(H,Guid(Saved.Device),Guid(Saved.Left),Guid(Saved.Right),Expected) && Saved==Expected;
    }
};
}
#endif
