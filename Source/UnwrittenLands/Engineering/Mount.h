#pragma once

#include "IngenuityBench.h"
#include "../Horizon.h"

namespace Ingenuity
{
// Template keeps Homestead optional until Core integrates H01. Host supplies
// two distinct, already cleared 360 cm deck bays, ordered along local +Y.
// No implicit permission from looking at an available socket.
inline TOptional<FTransform> MountFrame(const FTransform& Left,const FTransform& Right)
{
    if (!Left.IsValid() || !Right.IsValid() ||
        !Left.GetScale3D().Equals(FVector::OneVector,.0001) ||
        !Right.GetScale3D().Equals(FVector::OneVector,.0001) ||
        !Left.GetRotation().Equals(Right.GetRotation(),.0001) ||
        !Left.GetUnitAxis(EAxis::Z).Equals(FVector::UpVector,.0001) ||
        !Left.InverseTransformPosition(Right.GetLocation()).Equals(FVector(0,360,0),.5)) return {};
    // Plinth centre in device cm is (13,-30,0), bottom is -6.
    return FTransform(Left.GetRotation(),Left.TransformPosition(FVector(-13,210,6)));
}

template<class HomeComponent>
bool BindClearedBays(HomeComponent& Homes,AIngenuityBench& Rig,AHorizonController& Builder,
                     FGuid Left,FGuid Right,int32 ExpectedSerial)
{
    const auto& State=Homes.State();
    if (Homes.InUse.IsBound() || !State.World.IsValid() || State.World!=Homes.Island().WorldId ||
        ExpectedSerial!=State.Serial || Left==Right || !Left.IsValid() || !Right.IsValid() ||
        !Homes.ClearMount(Builder,State.World,ExpectedSerial,Left,Right)) return false;
    auto GetMount=[&](FGuid Id)->TOptional<FTransform>
    {
        const auto* Piece=State.Find(Id);
        if (!Piece || Piece->Kind==decltype(Piece->Kind)::Bench) return {};
        for (const auto& C : Homes.Connections(Id))
            if (C.Entity==Id && C.Socket==0 && C.Type==decltype(C.Type)::Mount) return C.WorldTransform;
        return {};
    };
    const auto A=GetMount(Left),B=GetMount(Right);
    if (!A || !B) return false;
    const auto Pose=MountFrame(*A,*B);
    if (!Pose || !Rig.GetActorTransform().Equals(*Pose,.01)) return false;
    const TWeakObjectPtr<HomeComponent> Owner(&Homes);
    const TWeakObjectPtr<AIngenuityBench> Device(&Rig);
    auto StillThere=[Owner,Device,Left,Right,World=State.World,L=*State.Find(Left),R=*State.Find(Right)]
    {
        if (!Owner.IsValid() || !Device.IsValid() || !Owner->CollisionReady() || Owner->State().World!=World ||
            !Owner->InUse.IsBoundToObject(Device.Get())) return false;
        const auto* First=Owner->State().Find(Left);
        const auto* Second=Owner->State().Find(Right);
        return First && Second && *First==L && *Second==R;
    };
    // Reserve even the empty bed while the host keeps the device alive.
    // Otherwise a later build can overlap a packed rig before reassembly.
    Homes.InUse.BindUObject(&Rig,&AIngenuityBench::NeedsSupport);
    if (Rig.AttachToSupport(&Builder,&Homes.Island(),Left,Right,StillThere)) return true;
    Homes.InUse.Unbind();
    return false;
}
}
