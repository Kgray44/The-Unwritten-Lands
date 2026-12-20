#pragma once
#include "WorkshopHands.h"

namespace WayfinderII::Jig
{
struct CircuitHint
{
    Wire Pair;
    const char* Text;
};
inline bool HasMotor(const Layout& L)
{
    for (int I=0;I<L.Count;++I) if (L.Parts[I].Type==Kind::Motor) return true;
    return false;
}
inline bool HasBattery(const Layout& L)
{
    for (int I=0;I<L.Count;++I) if (L.Parts[I].Type==Kind::Battery) return true;
    return false;
}

// A switch's role is determined by its wiring, never tray order or location.
// Match both orientations of every installed lead. Leave custom circuits alone.
inline std::optional<CircuitHint> BatteryHint(const Layout& L)
{
    Model::Id G=0,B=0,Lamp=0,Knives[2]={};
    int N=0;
    for (int I=0;I<L.Count;++I)
    {
        const auto& P=L.Parts[I];
        if (!P.Terminal()) continue;
        if (P.Type==Kind::Switch)
        {
            if (N==2) return {};
            Knives[N++]=P.Id;
            continue;
        }
        if (P.Type!=Kind::Battery && P.Type!=Kind::Generator && P.Type!=Kind::Lamp) return {};
        auto& Id=P.Type==Kind::Battery ? B : P.Type==Kind::Generator ? G : Lamp;
        if (Id) return {};
        Id=P.Id;
    }
    if (!B || !N || N!=int(G!=0)+int(Lamp!=0) || L.Wires>=3*N) return {};
    std::optional<CircuitHint> Next;
    for (int Option=0;Option<N;++Option)
    {
        const auto A=Knives[Option],D=Knives[N-1-Option];
        const CircuitHint Steps[]={
            {{0,G,A,0,0},"Try generator + to charge switch +"},
            {{0,A,B,1,0},"Try charge switch - to battery +"},
            {{0,B,G,1,1},"Try battery - to generator -"},
            {{0,B,D,0,0},"Try battery + to lamp switch +"},
            {{0,D,Lamp,1,0},"Try lamp switch - to lamp +"},
            {{0,Lamp,B,1,1},"Try lamp - to battery -"}};
        const int First=G ? 0 : 3,End=Lamp ? 6 : 3;
        bool Found[6]={};
        int Matched=0;
        for (int I=0;I<L.Wires;++I)
        {
            const auto& W=L.Cables[I];
            for (int K=First;K<End;++K)
            {
                const auto& Q=Steps[K].Pair;
                if (!Found[K] && W.Uses(Q.A,Q.From) && W.Uses(Q.B,Q.To))
                { Found[K]=true; ++Matched; break; }
            }
        }
        if (Matched!=L.Wires) continue;
        for (int K=First;K<End;++K) if (!Found[K])
        {
            if (Next && Next->Pair!=Steps[K].Pair) return {};
            Next=Steps[K];
            break;
        }
    }
    return Next;
}

inline std::optional<CircuitHint> StarterHint(const Layout& L)
{
    if (HasBattery(L)) return BatteryHint(L);
    Model::Id G=0,S=0,B=0;
    bool Motor=false;
    for (int I=0;I<L.Count;++I)
    {
        const auto& P=L.Parts[I];
        if (!P.Terminal()) continue;
        if (P.Type==Kind::Motor) Motor=true;
        else if (P.Type!=Kind::Generator && P.Type!=Kind::Switch && P.Type!=Kind::Lamp) return {};
        auto& Id=P.Type==Kind::Generator ? G : P.Type==Kind::Switch ? S : B;
        if (Id) return {};
        Id=P.Id;
    }
    if (!G || !S || !B) return {};
    const CircuitHint Steps[]={
        {{0,G,S,0,0},"Try generator + to switch +"},
        {{0,S,B,1,0},Motor ? "Try switch - to motor +" : "Try switch - to lamp +"},
        {{0,B,G,1,1},Motor ? "Try motor - to generator -" : "Try lamp - to generator -"}};
    for (const auto& Step:Steps)
    {
        const auto& W=Step.Pair;
        bool Found=false;
        for (int I=0;I<L.Wires;++I)
        {
            const bool A=L.Cables[I].Uses(W.A,W.From),Z=L.Cables[I].Uses(W.B,W.To);
            if (A!=Z) return {};
            Found|=A && Z;
        }
        if (!Found) return Step;
    }
    return {};
}

// One lead owns the station's preview until cancelled or submitted.
// The second post is selected explicitly, never inferred on release.
class LeadRoute
{
    std::optional<LeadStart> Start;
    Model::Id From=0,To=0;
    int Source=-1,End=-1;
    Model::Proposal Trial{};

    template<class Station>
    bool PostVisible(const Model::Snapshot& S,Station& Host,Model::Id Id,int Pin) const
    {
        const int I=S.Installed.Index(Id);
        return I>=0 && Pin>=0 && Pin<=1 && Host.Visible(Id) &&
            Host.Clear(S.Installed.Parts[I].Post(Pin));
    }
public:
    bool IsSource(Model::Id Id,int Pin) const { return Start && Id==From && Pin==Source; }
    bool EndsAt(Model::Id Id,int Pin) const { return Paired() && Id==To && Pin==End; }
    const Vec* Origin() const {return Start ? &Start->Origin : nullptr;}
    bool Started() const { return Start.has_value(); }
    bool Paired() const { return Trial.Key.Sequence!=0; }
    template<class Station>
    void Cancel(Station& Host)
    {
        if (Trial.Key.Sequence) Host.Cancel(Trial.Key);
        *this={};
    }
    template<class Station>
    bool Current(const Model::Snapshot& S,Station& Host)
    {
        if (S.Read.Status==Model::Result::Available && S.Write.Status==Model::Result::Available &&
            (!Start || (Start->Seen==S.Seen && PostVisible(S,Host,From,Source) &&
            (!Paired() || (Trial.Key.Seen==S.Seen && PostVisible(S,Host,To,End)))))) return true;
        Cancel(Host);
        return false;
    }
    template<class Station>
    Model::Reply Pick(const Model::Snapshot& S,Station& Host,Model::Id Id,int Pin)
    {
        if (!Current(S,Host)) return Model::Reject(Model::Reason::Stale,"Choose a post again");
        if (Paired()) return Model::Reject(Model::Reason::Busy,"Confirm the lead or cancel");
        if (!PostVisible(S,Host,Id,Pin))
            return Model::Reject(Model::Reason::BadPost,"Point at a visible terminal");
        if (!Start)
        {
            Start=LeadStart::Take(S,Id,Pin);
            if (!Start) return Model::Reject(Model::Reason::BadPost,"Choose an open post");
            From=Id;
            Source=Pin;
            return {Model::Result::Available,Model::Reason::None,"Choose the second post"};
        }
        for (int I=0;I<Start->Ends.Count;++I)
        {
            const auto& E=Start->Ends.Items[I];
            if (E.Connection.B!=Id || E.Connection.To!=Pin) continue;
            if (E.Match.Status!=Model::Result::Available) return E.Match;
            To=Id;
            End=Pin;
            Trial=Host.Preview(Start->Seen,E.Connection);
            return Trial.State;
        }
        return Model::Reject(Model::Reason::BadPost,"No matching post");
    }
    // During direct routing only the loose end changes. Never submit or
    // cancel another proposal, even if a post is lost between render frames.
    template<class Station>
    Model::Reply Follow(const Model::Snapshot& S,Station& Host,Model::Id Id,int Pin)
    {
        if (!Start || !Current(S,Host)) return Model::Reject(Model::Reason::Stale,"Source lost");
        if (EndsAt(Id,Pin)) return Trial.State;
        if (Paired()) Host.Cancel(Trial.Key);
        Trial={};
        To=0;
        End=-1;
        if (!Id || Pin<0 || IsSource(Id,Pin))
            return {Model::Result::Available,Model::Reason::None,"Drag onto a second post"};
        return Pick(S,Host,Id,Pin);
    }
    template<class Station,class Paint>
    const Model::Proposal* Show(const Model::Snapshot& S,Station& Host,Sight Ray,Paint Line)
    {
        if (!Start || !Current(S,Host)) return nullptr;
        if (Paired()) return &Trial;
        Start->Aim(S,Ray,[&](Vec V){ return Host.Clear(V); },Line);
        return nullptr;
    }
    template<class Station>
    Model::Reply Confirm(const Model::Snapshot& S,Station& Host,Model::Token Displayed)
    {
        if (!Current(S,Host) || !Paired() || Displayed!=Trial.Key ||
            Trial.State.Status!=Model::Result::Preview || !Trial.Lead)
            return Model::Reject(Model::Reason::Stale,"Review both ends of the lead");
        *this={};
        return Host.Submit(Displayed);
    }
};
}
