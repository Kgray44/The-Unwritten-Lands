#pragma once
#include "WorkshopLines.h"

namespace WayfinderII::Jig
{
// One local route per open station. The first picked rim is the driver.
// Only the station can supply visible part hits, preview and submit a key.
class RimRoute
{
    Model::Stamp Seen{};
    Loop Draft{};
    Model::Proposal Trial{};
    template<class Station>
    void ClearTrial(Station& Host)
    {
        if (Trial.Key.Sequence) Host.Cancel(Trial.Key);
        Trial={};
    }
    template<class Station>
    Model::Reply Fit(Station& Host)
    {
        ClearTrial(Host);
        if (Draft.Count<2)
            return {Model::Result::Available,Model::Reason::None,Draft.Count ? "Pick the next rim" : "Pick the drive rim"};
        Trial=Host.Preview(Seen,Draft);
        return Trial.State;
    }

public:
    template<class Station>
    void Cancel(Station& Host)
    {
        ClearTrial(Host);
        Draft={};
        Seen={};
    }

    template<class Station>
    bool Current(const Model::Snapshot& S,Station& Host)
    {
        if (S.Read.Status==Model::Result::Available && S.Write.Status==Model::Result::Available &&
            (!Draft.Count || S.Seen==Seen) && (!Trial.Key.Sequence || Trial.Key.Seen==Seen))
        {
            int I=0;
            for (;I<Draft.Count && S.Installed.Index(Draft.Wheel[I])>=0 && Host.Visible(Draft.Wheel[I]);++I) {}
            if (I==Draft.Count) return true;
        }
        Cancel(Host);
        return false;
    }

    template<class Station>
    Model::Reply Pick(const Model::Snapshot& S,Station& Host,Model::Id Hit)
    {
        if (!Current(S,Host)) return Model::Reject(Model::Reason::Stale,"Check the drive again");
        const auto Item=S.Inspect(Hit);
        if (Item.State.Status!=Model::Result::Available || !Host.Visible(Hit))
            return Model::Reject(Model::Reason::UnknownPart,"Aim at a visible rim");
        if (!Item.Shape.Wheel()) return Model::Reject(Model::Reason::WrongKind,"Choose a pulley or sprocket");
        for (int I=0;I<Draft.Count;++I)
            if (Draft.Wheel[I]==Hit) return Model::Reject(Model::Reason::Duplicate,"Rim already selected");
        if (Draft.Count==6) return Model::Reject(Model::Reason::Limit,"Six rims selected");
        if (Draft.Count && S.Installed.Parts[S.Installed.Index(Draft.Wheel[0])].Type!=Item.Shape.Type)
            return Model::Reject(Model::Reason::WrongKind,"Use matching rims");
        Seen=S.Seen;
        Draft.Wheel[Draft.Count++]=Hit;
        Draft.Rest=0.;
        return Fit(Host);
    }

    template<class Station>
    Model::Reply Undo(const Model::Snapshot& S,Station& Host)
    {
        if (!Current(S,Host) || !Draft.Count) return Model::Reject(Model::Reason::NoDraft,"No rim selected");
        Draft.Wheel[--Draft.Count]=0;
        Draft.Rest=0.;
        return Fit(Host);
    }

    // One whole link for chains or a two-millimetre belt adjustment.
    // Zero returns to the station's fitted length, even after rejection.
    template<class Station>
    Model::Reply Adjust(const Model::Snapshot& S,Station& Host,int Step)
    {
        if (!Current(S,Host) || Draft.Count<2)
            return Model::Reject(Model::Reason::NoDraft,"Choose at least two rims");
        if (Step)
        {
            if (!Trial.Path || !Trial.Path->Valid || (Step!=-1 && Step!=1))
                return Model::Reject(Model::Reason::InvalidPath,"Check the route first");
            const auto& T=*Trial.Path;
            const double Length=T.Rest+Step*(T.Links ? T.PitchCm : .2);
            if (!(Length>0.)) return Model::Reject(Model::Reason::InvalidPath,"Length must be positive");
            Draft.Rest=Length;
        }
        else Draft.Rest=0.;
        return Fit(Host);
    }

    template<class Station,class Mark>
    const Model::Proposal* Show(const Model::Snapshot& S,Station& Host,Mark Number)
    {
        if (!Current(S,Host) || !Draft.Count) return nullptr;
        for (int I=0;I<Draft.Count;++I)
            Number(S.Installed.Parts[S.Installed.Index(Draft.Wheel[I])],I+1);
        return Draft.Count>=2 ? &Trial : nullptr;
    }

    // Confirm the precise proposal seen by the player. The station rechecks
    // permission and reach. No blind retries after a pending or refused fit.
    template<class Station>
    Model::Reply Confirm(const Model::Snapshot& S,Station& Host,Model::Token Displayed)
    {
        if (!Current(S,Host) || !Displayed.Sequence || Trial.Key!=Displayed ||
            Trial.State.Status!=Model::Result::Preview || !Trial.Path || !Trial.Path->Engaged)
            return Model::Reject(Model::Reason::Stale,"Review the fitted path");
        Trial={};
        Draft={};
        Seen={};
        return Host.Submit(Displayed);
    }
};
}
