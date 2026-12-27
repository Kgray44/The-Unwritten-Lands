#include "Homestead.h"
#include "HomeRules.h"
#include "HomeFrame.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "../Character/ExplorerExpression.h"
#include "../Equipment/FieldCamera.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "../Hydrology/WaterQuery.h"
#include "Components/PrimitiveComponent.h"
#include "ProceduralMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace HomeRules
{
bool Reaches(const AHorizonController& PC,const UHomestead& Home,const FHomePiece& P)
{
    const FVector Eye=PC.GetPawn()->GetPawnViewLocation();
    const auto B=Bounds(P);
    const FVector Origin=Home.Island().GetActorLocation();
    const FVector V=P.Local(Eye-Origin);
    const FVector End=Origin+P.Point(FMath::Clamp(V.X,-B.X,B.X),FMath::Clamp(V.Y,-B.Y,B.Y),
        FMath::Clamp(V.Z,B.Low,B.High));
    if (FVector::DistSquared(Eye,End)>580.*580.) return false;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(HomesteadReach),false,PC.GetPawn());
    FHitResult Hit;
    if (!Home.GetWorld()->LineTraceSingleByChannel(Hit,Eye,End,ECC_Visibility,Query)) return true;
    const auto* Part=Cast<AHomeAssembly>(Hit.GetActor());
    return Hit.Distance+3.>=FVector::Distance(Eye,End) || (Part && (Part->Piece.Id==P.Id || Part->Piece.Id==P.Base));
}
}

const AHomeAssembly* HomeFrame::Trace(const AHorizonController& Viewer,FVector& AimPoint)
{
    AimPoint=FVector::ZeroVector;
    const APawn* Walker=Viewer.GetPawn();
    if (!Walker || !Viewer.GetWorld()) return nullptr;
    FVector Eye;
    FRotator Aim;
    Viewer.GetPlayerViewPoint(Eye,Aim);
    const FVector Here=Walker->GetActorLocation();
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(HomesteadAim),false,Walker);
    FHitResult Hit;
    const bool Found=Viewer.GetWorld()->LineTraceSingleByChannel(Hit,Eye,Eye+Aim.Vector()*1200.,ECC_Visibility,Query)
        && FVector::DistSquared2D(Here,Hit.ImpactPoint)<520.*520.;
    AimPoint=Found ? Hit.ImpactPoint : Here+FRotator(0,Aim.Yaw,0).Vector()*325.;
    return Found ? Cast<AHomeAssembly>(Hit.GetActor()) : nullptr;
}

namespace HomeFrame
{
static const AHomeAssembly* Resolve(const AHorizonController& Viewer,int32& Serial)
{
    Serial=INDEX_NONE;
    if (!IsInGameThread() || !UHomeBuilder::Offers(EHomeKind::Frame) || !Viewer.IsLocalController() || !Viewer.GetLocalPlayer() ||
        !Viewer.GetCharacter() || Viewer.GetViewTarget()!=Viewer.GetPawn() ||
        !Viewer.GetGameInstance() || Viewer.GetGameInstance()->GetNumLocalPlayers()!=1) return nullptr;
    const auto* Builder=Viewer.FindComponentByClass<UHomeBuilder>();
    const auto* Kit=Viewer.GetPawn()->FindComponentByClass<UFieldCamera>();
    if (!Builder || Builder->View().Open || (Kit && (Kit->CameraPhase()!=0 || Kit->HasFieldPreview())))
        return nullptr;
    FVector Aim;
    const auto* Part=Trace(Viewer,Aim);
    if (!IsValid(Part) || Part->Piece.Kind!=EHomeKind::Frame || !Part->Piece.Id.IsValid()) return nullptr;
    TActorIterator<AIsland> IslandIt(Viewer.GetWorld());
    if (!IslandIt || IslandIt->IsShowcase()) return nullptr;
    const auto* H=IslandIt->FindComponentByClass<UHomestead>();
    if (!H || !H->CollisionReady() || (!Viewer.HasAuthority() && !H->State().Shared)) return nullptr;
    const auto* P=H->State().Find(Part->Piece.Id);
    if (!P || *P!=Part->Piece || HomeRules::Packed(*P) || !HomeRules::Reaches(Viewer,*H,*P)) return nullptr;
    Serial=H->State().Serial;
    return Part;
}

bool InReach(const AHorizonController& Viewer,FGuid& Frame,int32& Serial)
{
    const auto* Part=Resolve(Viewer,Serial);
    Frame=Part ? Part->Piece.Id : FGuid();
    return Part!=nullptr;
}

bool HasLocalPrint(const AHorizonController& Viewer,FGuid Frame)
{
    int32 Serial;
    const auto* Part=Resolve(Viewer,Serial);
    return Part && Frame==Part->Piece.Id && IsValid(Part->Print.Get()) && Part->Print->IsRegistered();
}
}

FString UHomestead::Fit(FHomePiece& P,bool Loading,TOptional<FVector>* Obstruction) const
{
    using namespace HomeRules;
    const auto V=P.Kind;
    const auto B=Bounds(P);
    const auto* Support=Ledger.Find(P.Base);
    if (P.Base.IsValid() && (!Support || P.Base==P.Id)) return TEXT("Support missing");
    if (Packed(P))
    {
        if (!Support || Support->Kind!=K::Chest || P.Active || !Support->Active ||
            Ledger.Pieces.ContainsByPredicate([&](const auto& Item){return Item.Base==P.Base && Item.Id!=P.Id;}))
            return TEXT("Invalid storage");
        P.At=Support->At;
        return {};
    }
    if ((!Snap(V) || (V==K::Deck && !Support)) && P.Socket!=0) return TEXT("Invalid socket");
    if (V==K::Chest && P.Active && !Ledger.Pieces.ContainsByPredicate([&](const auto& Item)
        {return Item.Base==P.Id && Packed(Item);})) return TEXT("Missing stored item");
    if (Snap(V) && (V!=K::Deck || Support))
    {
        if (!Support || !Deck(Support->Kind)) return TEXT("Point at a footing or deck");
        if (Extension(V) && Support->Kind!=K::Dock && !Post(Support->Kind))
            return TEXT("Only one unsupported span between piers");
        if (V==K::Deck && Support->Kind!=K::Foundation && Support->Kind!=K::Platform)
            return TEXT("Extend a footing or platform first");
        if (V==K::Dock && Support->Kind==K::Dock)
        {
            const auto* Parent=Ledger.Find(Support->Base);
            if (!Parent || Parent->Kind==K::Dock || !Post(Parent->Kind)) return TEXT("Pier needs a shore footing");
        }
        Attach(P,*Support);
        if (V==K::Roof)
        {
            P.CurbMm=Curb(Ledger,P.Base);
            if (P.CurbMm && Ledger.Pieces.ContainsByPredicate([&](const FHomePiece& Beam)
                {return Beam.Fitted() && Beam.Base==P.Base && Beam.Socket!=P.Socket;}))
                return TEXT("Turn the patch to follow the fitted timber");
        }
        if (P.CurbMm && !Braced(Ledger,P)) return TEXT("Support the roof above the beam with four corner posts");
        if (!Braced(Ledger,P)) return V==K::Roof ? TEXT("Add opposite walls or four posts") : TEXT("Add both corner posts first");
    }
    else if (Support)
    {
        if (Deck(V) || V==K::Fire || (!Deck(Support->Kind) && !(Top(V) && Table(Support->Kind))) ||
            !Holds(*Support,P)) return TEXT("Keep every foot on the surface");
        P.At.Z=Support->At.Z+(Table(Support->Kind) ? Height(Support->Kind) : 0.);
    }
    if (!Support || Extension(V) || V==K::Stairs)
    {
        const FVector Origin=Island().GetActorLocation();
        auto* Surface=Island().FindComponentByClass<UGenesisTerrain>();
        if (!Surface || !Surface->IsRegistered()) return TEXT("Waiting for ground");
        double Min=DBL_MAX,Max=-DBL_MAX;
        const bool Wet=V==K::Dock || V==K::Bridge;
        for (int I=-1;I<=1;++I) for (int J=-1;J<=1;++J)
        {
            FVector Q=Origin+P.Point(B.X*I,B.Y*J,0);
            Q.Z=Origin.Z;
            FHitResult Hit;
            if (!Surface->LineTraceComponent(Hit,Q+FVector(0,0,25000),Q-FVector(0,0,25000),FCollisionQueryParams::DefaultQueryParam) ||
                Hit.ImpactNormal.Z<(Wet ? .65 : .90)) return TEXT("Find flatter ground");
            const double Z=Hit.ImpactPoint.Z-Origin.Z;
            if (!Loading)
            {
                const auto Water=Confluence::At(Island(),Hit.ImpactPoint);
                if (Water.World!=Island().WorldId || Water.Body==Confluence::EBody::Outside ||
                    (!Wet && (Water.Body!=Confluence::EBody::Dry || Z<18.)) ||
                    (Wet && Water.SurfaceM.IsSet() && Water.SurfaceM.GetValue()*100.+12.>P.At.Z+Origin.Z))
                    return TEXT("Too close to water");
            }
            Min=FMath::Min(Min,Z);
            Max=FMath::Max(Max,Z);
        }
        if (Support)
        {
            if (!HomePhysics::Pier(P.At.Z-Max,P.At.Z-Min,V==K::Stairs)) return TEXT("Check clearance and pier depth");
        }
        else
        {
            if (!HomePhysics::Site(Max-Min,Deck(V),V==K::Tent,V==K::Mat))
                return TEXT("Uneven ground");
            P.At.Z=Max+(V==K::Platform ? 120. : Deck(V) ? 18. : 0.);
        }
    }
    if (P.At.Size2D()+FMath::Sqrt(B.X*B.X+B.Y*B.Y)>Island().Recipe.Radius*98.) return TEXT("Outside the island");
    for (const auto& Other : Ledger.Pieces)
        if (Conflict(P,Other))
        {
            if (Obstruction)
            {
                const auto Box=Bounds(Other);
                const auto Near=Other.Local(P.Point(0.,0.,(B.Low+B.High)*.5));
                *Obstruction=Other.Point(FMath::Clamp(Near.X,-Box.X,Box.X),
                    FMath::Clamp(Near.Y,-Box.Y,Box.Y),FMath::Clamp(Near.Z,Box.Low,Box.High));
            }
            return TEXT("Space already in use");
        }
    return {};
}

bool UHomestead::Clear(const FHomePiece& P,bool Loading,TOptional<FVector>* Obstruction) const
{
    using namespace HomeRules;
    const auto B=Bounds(P);
    if (Packed(P)) return true;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(HomesteadClear),false);
    TArray<FOverlapResult> Hits;
    const FVector Origin=Island().GetActorLocation();
    const double TopZ=Deck(P.Kind) ? 195. : B.High;
    const double LowZ=Post(P.Kind) ? ((P.Kind==K::Dock || P.Kind==K::Deck) ? -235. : P.Kind==K::Platform ? -180. : -80.) : B.Low;
    const FQuat Facing=P.Facing().Quaternion();
    auto Room=[&](FVector Centre,FVector Half,FQuat Rotation)
    {
        Hits.Reset();
        GetWorld()->OverlapMultiByChannel(Hits,Origin+Centre,Rotation,
            ECC_Pawn,FCollisionShape::MakeBox(Half),Query);
        for (const auto& H : Hits)
        {
            if (!H.bBlockingHit || Cast<UGenesisTerrain>(H.GetComponent()) || Cast<AHomeAssembly>(H.GetActor())) continue;
            if (Loading && Cast<APawn>(H.GetActor())) continue; // landing capsule is validated after realization
            if (Obstruction && H.GetComponent())
            {
                FVector Point=Origin+Centre;
                const auto Gap=H.GetComponent()->GetClosestPointOnCollision(Origin+Centre,Point);
                if (Gap>=0.f && !Point.ContainsNaN()) *Obstruction=Point-Origin;
            }
            return false;
        }
        return true;
    };
    if (P.Kind==K::Roof && P.CurbMm)
    {
        // Conservatively bound each piece in socket coordinates. Preserve
        // the lower roof between the ties, including its original collision.
        for (const auto& Part : HomeSpan::Patch(P.CurbMm))
        {
            const double Margin=Part.Slope>0. ? 2. : 0.;
            const double Height=Part.Slope>0. ? Part.Depth*.5 : Part.HalfZ();
            const FQuat Rotation=Part.Slope>0. ?
                Facing*FRotator(0.,0.,-FMath::RadiansToDegrees(FMath::Atan(Part.Slope))).Quaternion() : Facing;
            if (!Room(P.Point(Part.X,Part.Y,Part.Z),
                {Part.Width*.5-.2,Part.Length*.5+Margin-.2,FMath::Max(.02,Height+Margin-.2)},Rotation)) return false;
        }
        return true;
    }
    return Room(P.Point(0,0,(LowZ+TopZ)*.5),{B.X-.2,B.Y-.2,(TopZ-LowZ)*.5-.2},Facing);
}

bool UHomestead::CanChange(const FHomePiece& P) const
{
    if (P.Fitted()) return false; // dismantling requires current custody and dependency checks
    if (Uses.ContainsByPredicate([&](const auto& Use){return Use.Id==P.Id;})) return false;
    if (InUse.IsBound() && InUse.Execute(P.Id)) return false;
    for (const auto& Child : Ledger.Pieces)
        if (Child.Base==P.Id || !HomeRules::Braced(Ledger,Child,P.Id)) return false;
    if (HomeRules::Packed(P)) return true;
    const auto B=HomeRules::Bounds(P);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(HomesteadOccupied),false);
    TArray<FOverlapResult> Hits;
    GetWorld()->OverlapMultiByObjectType(Hits,Island().GetActorLocation()+P.Point(0,0,B.High*.5+45.),
        P.Facing().Quaternion(),FCollisionObjectQueryParams(ECC_Pawn),
        FCollisionShape::MakeBox(FVector{B.X,B.Y,B.High*.5+52.}),Query);
    return !Hits.ContainsByPredicate([](const auto& H){return Cast<APawn>(H.GetActor())!=nullptr;});
}

FString UHomestead::Propose(const AHorizonController& PC,const FHomeRequest& R,FHomePiece& Out,EHomeAlignment Mode) const
{
    using namespace HomeRules;
    if (R.Kind==K::Beam && UHomeBuilder::DeliveredOnly()) return TEXT("Select delivered timber in Build");
    if (!UHomeBuilder::Allows(R.Kind,Mode)) return TEXT("This piece is unavailable here");
    if (!PC.GetPawn() || R.Turn>=24 || R.Aim.ContainsNaN() ||
        FVector::DistSquared2D(R.Aim+Island().GetActorLocation(),PC.GetPawn()->GetActorLocation())>550.*550.)
        return TEXT("Move closer");
    if (R.Action==EHomeAction::Move)
    {
        const auto* From=Ledger.Find(R.Target);
        if (!From || From->Kind!=R.Kind || !Reaches(PC,*this,*From) || !CanChange(*From))
            return TEXT("In use or out of reach");
        Out=*From;
    }
    else
    {
        if (Ledger.Pieces.Num()>=FMath::Min(Capacity,96)) return TEXT("This island is full");
        Out={};
        Out.Kind=R.Kind;
        Out.Active=Light(Out.Kind);
        if (Out.Active && Lamps.Num()>=LightLimit) return TEXT("Put out another light first");
    }
    Out.Base.Invalidate();
    Out.At=FVector(R.Aim.X,R.Aim.Y,0.);
    Out.Turn=R.Turn;
    Out.Socket=0;
    double Score=DBL_MAX;
    for (const auto& S : Ledger.Pieces)
    {
        if (R.Kind==K::Deck && Mode==EHomeAlignment::Free) break;
        if (S.Id==Out.Id) continue;
        const bool OnTable=Table(S.Kind) && Top(R.Kind);
        if (!Deck(S.Kind) && !OnTable) continue;
        if (!Snap(R.Kind) && (Deck(R.Kind) || R.Kind==K::Fire)) continue;
        const auto V=S.Local(Out.At);
        const auto B=Bounds(S.Kind);
        const double Margin=Snap(R.Kind) ? 32. : 0.;
        if (FMath::Abs(V.X)>B.X+Margin || FMath::Abs(V.Y)>B.Y+Margin) continue;
        const double Cost=V.SizeSquared2D()-(OnTable ? 100000. : 0.);
        if (Cost<Score) { Out.Base=S.Id; Score=Cost; }
    }
    if (Mode==EHomeAlignment::Socket && !Out.Base.IsValid()) return TEXT("Point at a footing or deck");
    if (Snap(R.Kind) && Out.Base.IsValid()) Out.Socket=R.Turn%4;
    return CheckPlacement(PC,Out);
}

FString UHomestead::CheckPlacement(const AHorizonController& PC,FHomePiece& Out,TOptional<FVector>* Obstruction) const
{
    using namespace HomeRules;
    if (auto Reason=Fit(Out,false,Obstruction); !Reason.IsEmpty()) return Reason;
    if (!Supported(Ledger,&Out)) return TEXT("Add an independently supported bay");
    if (InUse.IsBound())
    {
        const FHomePiece* Bay=nullptr;
        for (const auto& Anchor : Ledger.Pieces)
        {
            if (!Post(Anchor.Kind) || Anchor.Kind==K::Dock || !InUse.Execute(Anchor.Id)) continue;
            if (Bay && IntersectsRig(Out,*Bay,Anchor)) return TEXT("Leave room for the attached equipment");
            Bay=&Anchor;
        }
    }
    if (!Clear(Out,false,Obstruction)) return TEXT("Clear the footprint first");
    if (!Reaches(PC,*this,Out)) return TEXT("Move closer or walk around");
    return {};
}

FString UHomestead::Apply(AHorizonController& PC,const FHomeRequest& R,FGuid Author,EHomeAlignment Mode)
{
    using namespace HomeRules;
    if (GetWorld()->GetNetMode()!=NM_Standalone || !UHomeBuilder::ControlsEnabled()) return TEXT("Building is unavailable here");
    if (!GetOwner()->HasAuthority() || PC.GetWorld()!=GetWorld() || !PC.GetCharacter() ||
        !PC.GetCharacter()->GetCharacterMovement()->IsMovingOnGround() ||
        (!PC.IsLocalController() && !PC.ClientReady) || !Author.IsValid() || !Island().Ready ||
        Island().IsShowcase() || !R.World.IsValid() || R.World!=Island().WorldId || R.World!=Ledger.World ||
        R.Serial!=Ledger.Serial) return TEXT("Wait for steady ground or a fresh preview");
    if (const auto* Kit=PC.GetPawn()->FindComponentByClass<UFieldCamera>(); Kit && Kit->CameraPhase()!=0)
        return TEXT("Stow the camera first");
    const bool Owner=PC.IsLocalController() && Author==Host();
    if (Mode!=EHomeAlignment::Auto && (!Owner || R.Container.IsValid() ||
        (R.Action!=EHomeAction::Place && R.Action!=EHomeAction::Move))) return TEXT("Invalid placement mode");
    if (!Owner && !Ledger.Shared) return TEXT("The host has kept this home private");
    FHomeLedger Next=Ledger;
    auto* Target=Next.Pieces.FindByPredicate([&](const auto& P){return P.Id==R.Target;});
    // Consult the authoritative target even if the client's selected tool is allowed.
    if (Target && R.Action!=EHomeAction::Share && !UHomeBuilder::Offers(Target->Kind))
        return TEXT("This piece is unavailable here");
    if (Target && Target->Fitted()) return TEXT("Inspect the repair before dismantling it");
    if (R.Container.IsValid())
    {
        auto* Chest=Next.Pieces.FindByPredicate([&](const auto& P){return P.Id==R.Container;});
        if (R.Action!=EHomeAction::Move || !Chest || Chest->Kind!=K::Chest || Chest->Active ||
            !Target || Target->Kind!=R.Kind || !Packable(Target->Kind) || Packed(*Target) ||
            (!Owner && (Target->Builder!=Author || Chest->Builder!=Author)) ||
            !Reaches(PC,*this,*Target) || !Reaches(PC,*this,*Chest) || !CanChange(*Target))
            return TEXT("Choose a free chest and a small personal item");
        Chest->Active=true;
        Target->At=Chest->At;
        Target->Base=Chest->Id;
        Target->Socket=3;
        Target->Active=false;
        if (!Supported(Next)) return TEXT("The floor cannot carry another item");
    }
    else if (R.Action==EHomeAction::Share)
    {
        if (!Owner) return TEXT("Only the host can invite builders");
        Next.Shared=!Next.Shared;
    }
    else if (R.Action==EHomeAction::Use || R.Action==EHomeAction::Remove)
    {
        if (Target && InUse.IsBound() && InUse.Execute(Target->Id)) return TEXT("Disconnect the attached equipment first");
        if (!Target || Packed(*Target) || !Reaches(PC,*this,*Target)) return TEXT("Move closer or walk around");
        if (R.Action==EHomeAction::Remove)
        {
            if (!Owner && Author!=Target->Builder) return TEXT("Ask the builder to remove it");
            if (!CanChange(*Target)) return TEXT("Occupied or supporting another piece");
            Next.Pieces.RemoveAll([&](const auto& P){return P.Id==R.Target;});
        }
        else if (Target->Kind==K::Chair || Target->Kind==K::Door)
        {
            const bool Chair=Target->Kind==K::Chair;
            const auto* Clock=GetWorld()->GetGameState();
            auto* Walker=PC.GetCharacter();
            if (!Clock || !Walker->GetPlayerState() || Walker->GetVelocity().SizeSquared()>4. ||
                Uses.ContainsByPredicate([&](const auto& Use){return Use.Id==Target->Id || Use.Player==Walker->GetPlayerState();}))
                return TEXT("Wait until still and free");
            const auto Local=Target->Local(Walker->GetActorLocation()-Island().GetActorLocation());
            const double Along=Walker->GetActorForwardVector()|Target->Facing().Vector();
            if (Chair && !HomePhysics::AtSeat(Local.X,Local.Y,Local.Z,Along)) return TEXT("Stand just ahead of the seat, facing out");
            if (!Chair && Target->Active && !Clear(*Target,false)) return TEXT("Doorway occupied");
            if (Chair || (Local.X<-48. && Local.X>-96. && FMath::Abs(Local.Y)<42. && Along>.85))
            {
                auto& Use=Uses.AddDefaulted_GetRef();
                Use.Id=Target->Id;
                Use.Player=Walker->GetPlayerState();
                Use.StartPosition=Walker->GetActorLocation();
                Use.StartForward=Walker->GetActorForwardVector();
                Use.Action=Chair ? 1 : 2;
                Use.Anchor=Connections(Target->Id)[0].WorldTransform;
                Use.Start=Clock->GetServerWorldTimeSeconds();
                Use.Duration=Chair ? 12. : .65;
            }
            if (!Chair) Target->Active=!Target->Active;
        }
        else if (Target->Kind==K::Mat)
        {
            const FVector Body=Target->Local(PC.GetPawn()->GetActorLocation()-Island().GetActorLocation());
            auto* Gesture=PC.GetCharacter()->FindComponentByClass<UExplorerExpression>();
            if (!Gesture || !HomePhysics::AtMat(Body.X,Body.Y,Body.Z) ||
                !Gesture->PerformGesture(&PC,EExplorerGesture::Sit)) return TEXT("Stand still at the centre of the mat");
        }
        else if (Target->Kind==K::Window) Target->Active=!Target->Active;
        else if (Target->Kind==K::Chest) return TEXT("Move a small item here to store it");
        else if (Light(Target->Kind))
        {
            if (Light(Target->Kind) && !Target->Active && Lamps.Num()>=LightLimit) return TEXT("Put out another light first");
            Target->Active=!Target->Active;
        }
        else
        {
            if (!Owner && Author!=Target->Builder) return TEXT("Ask the builder to change the finish");
            Target->Finish=(Target->Finish+1)%3;
        }
    }
    else if (R.Action==EHomeAction::Place || R.Action==EHomeAction::Move)
    {
        if (R.Action==EHomeAction::Move && (!Target || (!Owner && Author!=Target->Builder))) return TEXT("Only its builder can move it");
        FHomePiece P;
        if (auto Reason=Propose(PC,R,P,Mode); !Reason.IsEmpty()) return Reason;
        if (R.Action==EHomeAction::Move)
        {
            if (Packed(*Target))
            {
                auto* Chest=Next.Pieces.FindByPredicate([&](const auto& Item){return Item.Id==Target->Base;});
                if (!Chest || (!Owner && Chest->Builder!=Author)) return TEXT("Ask the chest owner");
                Chest->Active=false;
            }
            *Target=P;
        }
        else
        {
            P.Id=FGuid::NewGuid();
            P.Builder=Author;
            Next.Pieces.Add(P);
        }
    }
    else return TEXT("Unknown action");
    if (R.Action!=EHomeAction::Share && Next.Pieces!=Ledger.Pieces) Dirty=true;
    Replace(MoveTemp(Next));
    return {};
}
