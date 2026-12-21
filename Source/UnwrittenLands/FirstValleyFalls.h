#pragma once
#include "Odyssey/WalkUE.h"
#include "UI/WayfinderII/SurveyRoar.h"

// One owner per ordinary Province installation. Do not share a survey's
// film, transfer its camera, or activate on a saved survey viewpoint.
class FFirstValleyFalls final
{
    using FPlunge=WayfinderII::SurveyHost::FSurveyPlunge;
    WayfinderII::SurveyHost::FSurveyFoam Foam;
    WayfinderII::SurveyHost::FSurveyRoar Roar;
    TWeakObjectPtr<AIsland> Site;
    TWeakObjectPtr<APlayerController> Player;
    Odyssey::Snapshot Loaded{};
    Odyssey::Land::Upper::Key Registered{};
    FVector Origin=FVector::ZeroVector;
    bool Attempted=false;
public:
    FFirstValleyFalls()=default;
    ~FFirstValleyFalls() { Close(); }
    FFirstValleyFalls(const FFirstValleyFalls&)=delete;
    FFirstValleyFalls& operator=(const FFirstValleyFalls&)=delete;

    // Called once after registering the actual receiving triangles.
    // A failed installation is discarded, never assigned to another site.
    template<class Relief>
    bool Install(AIsland& Island,APlayerController& PC,FVector WorldOrigin,
                 const Odyssey::Admission& Entry,const Odyssey::Route& Route,
                 const Odyssey::Ground& Ground,const Relief& Shape,
                 const TArray<TWeakObjectPtr<UProceduralMeshComponent>>& Floor,
                 UMaterialInterface* Water)
    {
        check(IsInGameThread());
        if (Attempted) return false;
        Attempted=true;
        if (!Entry.Matches(Route) || !Entry.Live.Matches(Ground) || !Entry.Draft.Source.Matches(Ground) ||
            !IsValid(&Island) || !IsValid(&PC) || !PC.GetWorld() || PC.GetWorld()!=Island.GetWorld() ||
            !PC.GetWorld()->IsGameWorld() || PC.GetNetMode()!=NM_Standalone || !PC.IsLocalController() ||
            !Island.SprayMaterial || !Island.Riffle || !IsValid(Water) || WorldOrigin.ContainsNaN() ||
            !Shape.Grid.Fall || Shape.Grid.Fall->Layout!=Entry.Live.Layout ||
            !Shape.Jet.Active || !Foam.Prepare(Shape,Ground) ||
            !Foam.Jet.IndexPool(Floor,WorldOrigin,Water,unsigned(Ground.Seed()))) return false;
        Origin=WorldOrigin;
        Site=&Island;
        Player=&PC;
        Loaded=Route.Id;
        Registered=Entry.Live;
        return true;
    }

    void Close()
    {
        check(IsInGameThread());
        Roar.Stop();
        if (auto* Film=Foam.Film.Get(); Film && Film->GetOwner()==Site.Get()) Film->DestroyComponent();
        Foam.Film.Reset();
        Site.Reset();
        Player.Reset();
    }

    // Current must include the registered pool and its occupancy generation.
    // Call after camera resolution. No visibility or facing test on the ear.
    template<class Current>
    bool Present(const Odyssey::Snapshot& Now,const Current& CurrentWorld,double Dt,const FVector2D& Wind)
    {
        check(IsInGameThread());
        auto* PC=Player.Get();
        auto* Island=Site.Get();
        if (!PC || !Island || !PC->GetWorld() || PC->GetWorld()!=Island->GetWorld() ||
            !PC->IsLocalController() || PC->GetNetMode()!=NM_Standalone ||
            !IsValid(PC->PlayerCameraManager) || !IsValid(PC->GetPawn()) ||
            !Island->SprayMaterial || !FMath::IsFinite(Dt) || Dt<0. || Wind.ContainsNaN() ||
            Now!=Loaded || CurrentWorld(Now,Registered)!=true ||
            (Foam.SheetPoints.Num() && !Foam.Film.IsValid()))
        {
            Close();
            return false;
        }
        if (PC->IsPaused() || Dt==0.) return true;
        // Evaluate the centre pair at the upcoming sample time. Impact()
        // indexes submitted vertices, which do not exist before the first draw.
        const FVector Lip=Origin+Foam.Jet.Lip;
        const FVector Strike=Origin+Foam.ReleasedAt(FPlunge::Streams/2,Foam.Time+Dt);
        const auto Effect=Odyssey::Listener(*PC,Loaded,Now,true,Foam.Jet.Active,Lip,Strike);
        Foam.Draw(*Island,*Island,Origin,Dt,Effect.Draw,&Wind,false);
        if (Effect.Draw)
        {
            auto* Film=Foam.Film.Get();
            if (!Film || Film->GetOwner()!=Island || !Film->IsRegistered() || !Film->IsVisible() ||
                !Film->GetProcMeshSection(1) || Foam.SheetPoints.Num()!=(FPlunge::Streams+1)*(FPlunge::Steps+1) ||
                !Strike.Equals(Origin+Foam.Impact(FPlunge::Streams/2),.01))
            {
                Close();
                return false;
            }
        }
        if (CurrentWorld(Now,Registered)!=true)
        {
            Close();
            return false;
        }
        if (Effect.Listen) Roar.Mix(*PC,*Island,*Island,Foam,Origin,true,true,false,float(Dt));
        else Roar.Stop();
        return true;
    }
};
