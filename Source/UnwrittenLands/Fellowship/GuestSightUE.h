#pragma once

#include "ControllerVisit.h"
#include "GuestSight.h"
#include "Echoes/MillFixtureUE.h"

namespace Fellowship
{
// Optional leaf for a mounted Echoes site. Client checks the constrained
// viewport. The listen host independently checks its remote pawn's eyes.
// Neither the camera transform nor a hit, axis, observer ID or pin is sent.
class FGuestSight
{
    static std::optional<Echoes::Trace> Look(const AHorizonController& PC,const Echoes::FMillFixture& Kit,
                                              const Echoes::Site& Pin,bool Local)
    {
        auto* World=PC.GetWorld();
        APawn* Walker=PC.GetPawn();
        auto* Root=Kit.Datum.Get();
        if (!World || !IsValid(Walker) || Walker->GetController()!=&PC || PC.GetViewTarget()!=Walker ||
            !Root || !Root->IsRegistered() || Root->GetWorld()!=World || !IsValid(Root->GetOwner()) ||
            Root->GetOwner()->IsHidden() || !Root->GetComponentScale().Equals(FVector::OneVector) ||
            Pin!=Kit.Mounted || !Kit.Building.IsValid() || !Kit.Runner.IsValid()) return {};
        for (const auto& Part : Kit.Parts)
            if (!Part.IsValid() || !Part->IsRegistered() || Part->GetAttachParent()!=Root) return {};
        for (auto* Mesh : {Kit.Building.Get(),Kit.Runner.Get()})
            if (!Mesh->IsVisible() || Mesh->bHiddenInGame || Mesh->bOwnerNoSee || Mesh->bOnlyOwnerSee) return {};

        FVector Eye=Walker->GetPawnViewLocation();
        FRotator Direction=PC.GetControlRotation();
        FSceneViewProjectionData Data;
        if (Local)
        {
            auto* User=PC.GetLocalPlayer();
            if (!User || !User->ViewportClient || !User->ViewportClient->Viewport ||
                !User->GetProjectionData(User->ViewportClient->Viewport,Data) || !Data.IsValidViewRectangle()) return {};
            PC.GetPlayerViewPoint(Eye,Direction);
            if (!Data.ViewOrigin.Equals(Eye,.1)) return {};
        }
        const auto Frame=Root->GetComponentTransform();
        const auto Metres=[](FVector V){ return Echoes::Point{V.X*.01,V.Y*.01,V.Z*.01}; };
        const auto Aim=Frame.InverseTransformVectorNoScale(Direction.Vector());
        const Echoes::Perspective View{Metres(Frame.InverseTransformPosition(Eye)),{Aim.X,Aim.Y,Aim.Z},
                                       Metres(Frame.InverseTransformPosition(Walker->GetActorLocation()))};
        FCollisionQueryParams Params(SCENE_QUERY_STAT(FellowshipSight),false,Walker);
        return Echoes::Recognize(Metres(Kit.Runner->GetRelativeLocation()),View,[&](Echoes::Trace Part,Echoes::Point P)
        {
            const auto End=Frame.TransformPosition(Kit.Cm(P));
            if (Local)
            {
                FVector2D Pixel;
                const auto& Rect=Data.GetConstrainedViewRect();
                if (!PC.ProjectWorldLocationToScreen(End,Pixel,false) || Pixel.X<Rect.Min.X || Pixel.Y<Rect.Min.Y ||
                    Pixel.X>=Rect.Max.X || Pixel.Y>=Rect.Max.Y) return false;
            }
            FHitResult Hit;
            if (!World->LineTraceSingleByChannel(Hit,Eye,End+(End-Eye).GetSafeNormal(),ECC_Visibility,Params) ||
                Hit.bStartPenetrating) return false;
            for (const auto& Target : Kit.Evidence)
            {
                const auto* Box=Target.Box.Get();
                if (!Box || Target.Part!=Part || Hit.GetComponent()!=Box) continue;
                const auto Offset=Box->GetComponentTransform().InverseTransformPosition(End).GetAbs();
                const auto Extent=Box->GetUnscaledBoxExtent()+FVector(.01);
                return Offset.X<=Extent.X && Offset.Y<=Extent.Y && Offset.Z<=Extent.Z;
            }
            return false;
        });
    }

public:
    // Use before a local Observe request on the guest. A local result
    // cannot grant rights, commit a sighting or substitute for host checks.
    static bool InView(const AHorizonController& PC,const Echoes::FMillFixture& Kit,const Echoes::Site& Pin)
    {
        return IsInGameThread() && PC.GetNetMode()==NM_Client && PC.IsLocalController() &&
            Look(PC,Kit,Pin,true).has_value();
    }

    // Core supplies the current principal, private audience and sealed pin
    // inside IVisitHost::Read. Return only a draft, never a discovery event.
    static std::optional<Echoes::Sighting> Inspect(const IVisitHost& Host,const AHorizonController& PC,
        Link Owner,const Visit& Principal,const Echoes::Audience& Who,const Request& R,
        const Echoes::Site& Pin,const Echoes::FMillFixture& Kit)
    {
        if (!IsInGameThread() || PC.GetNetMode()!=NM_ListenServer || !PC.HasAuthority() ||
            PC.IsLocalController() || !IsValid(PC.GetNetConnection())) return {};
        const auto* Net=PC.GetNetConnection();
        APawn* Walker=PC.GetPawn();
        FLiveVisit Live;
        if (!Host.Resolve(PC,Owner,Live) || !IsValid(Live.Land) ||
            !CompanionReady(PC,*Live.Land,Live.World.Land)) return {};
        const Echoes::Observer Peer{Principal,Owner,Live.World,Live.Rights,Who};
        auto Seen=InspectGuest(Owner,R,Pin,Peer,[&](const Echoes::Site& Site){return Look(PC,Kit,Site,false);});
        if (!Seen || !Host.Resolve(PC,Owner,Live) || PC.GetNetConnection()!=Net || !IsValid(Net) ||
            PC.GetPawn()!=Walker || !IsValid(Walker) || !IsValid(Live.Land) ||
            !CompanionReady(PC,*Live.Land,Live.World.Land) || Live.World.Generation!=R.Generation ||
            !Peer.Allows(Pin) || Kit.Mounted!=Pin) return {};
        return Seen;
    }
};
}
