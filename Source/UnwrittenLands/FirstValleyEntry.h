#pragma once
#include "UI/WayfinderII/SurveyWalk.h"
#include "FirstValleyFalls.h"

// A borrowed view for one game-thread check. The ordinary owner must supply
// current wet bounds (including floods), rights and both view clearances.
// The survey's static water envelope alone cannot certify an ordinary start.
namespace FirstValley
{
using FSurface=WayfinderII::SurveyHost::FSurveyWalk::FContact;
using FKey=Odyssey::Land::Upper::Key;

template<class Policy>
class TEntry
{
    ACharacter& Walker;
    const FSurface& Surface;
    const Policy& Rules;
public:
    TEntry(ACharacter& InWalker,const FSurface& InSurface,const Policy& InRules)
        :Walker(InWalker),Surface(InSurface),Rules(InRules) {}

    bool Current(FKey Key) const
    {
        if (!IsInGameThread() || !IsValid(&Walker) || !Walker.GetWorld() ||
            !Walker.GetWorld()->IsGameWorld() || Walker.GetNetMode()!=NM_Standalone ||
            !Surface.Current(Key) || !Key.Matches(Surface.Ground)) return false;
        const auto* Host=Surface.Support.OwnerActor.Get();
        return Host && Host->GetWorld()==Walker.GetWorld() &&
            Rules.Installed(*Host,Surface.Support.WorldOrigin,Key)==true;
    }
    auto Read(FKey Key,const Odyssey::Land::Passage::Address& Face) const
    {
        return Surface.Read(Key,Face);
    }
    std::optional<Odyssey::Land::Upper::Envelope> Bound(FKey Key,const Odyssey::Land::Triangle& Face) const
    {
        const auto Stage=Surface.Bound(Key,Face);
        if (!Stage) return {};
        auto High=Rules.IncludeAllWater(*Stage);
        if (!High || High->Source!=Key || High->Bed!=Face) return {};
        for (int I=0;I<3;++I)
        {
            if (!FMath::IsFinite(Stage->HighM[I]) || !FMath::IsFinite(High->HighM[I])) return {};
            High->HighM[I]=FMath::Max(Stage->HighM[I],High->HighM[I]);
        }
        return High;
    }
    bool Clear(FKey Key,Odyssey::Point A,Odyssey::Point B) const
    {
        return Current(Key) && Odyssey::Clearance(Walker,Surface.Ground,Surface.Support.WorldOrigin,
            Key,A,B,Surface.Support,Rules.Rights,Rules.Cameras);
    }

    // A proposed start, never a teleport. The caller still owns spawning.
    std::optional<Odyssey::Arrival> Start(const Odyssey::Chart& Chart,const Odyssey::Route& Route,
                                           const Odyssey::Admission& State) const
    {
        return Odyssey::Offer(Chart,Surface.Ground,Route,State,*this,
            [this](auto K,auto A,auto B){return Clear(K,A,B);},
            [this](const auto& Id,auto K){return Current(K) && Rules.Current(Id,K)==true;});
    }
    bool Edge(const Odyssey::Route& Route,int Index,const Odyssey::Admission& State) const
    {
        return Odyssey::Verify(Surface.Ground,Route,Index,State,
            [this](auto K,const auto& Face){return Read(K,Face);},
            [this](auto K,const auto& Face){return Bound(K,Face);},
            [this](auto K,auto A,auto B){return Clear(K,A,B);},
            [this](const auto& Id,auto K){return Current(K) && Rules.Current(Id,K)==true;});
    }
};
}
