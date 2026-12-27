#pragma once

#include "MillRoom.h"

namespace Menagerie
{
enum class Intent : Byte { Rest, Observe, Approach, Play, Retreat };
struct Scores
{
    double Rest{},Observe{},Approach{},Play{};
    double Value(Intent Action) const
    {
        switch (Action)
        {
        case Intent::Rest: return Rest;
        case Intent::Observe: return Observe;
        case Intent::Approach: return Approach;
        case Intent::Play: return Play;
        default: return 0.;
        }
    }
};

struct Pose
{
    double Ear{},Chest{},ForeWeight{},Bow{},Down{},GazeYaw{},PawPhase{};
};
struct Dog
{
    XY Feet{};
    Intent Action=Intent::Rest;
    double Age{},Speed{},Yaw{},Attention{},Calm{},Settled{},SpaceFor{};
    XY ApproachSide{},EscapeTo{};
    Guid Watching{},Contact{};
    Key Revision{},WatchingVisit{};
    Place Bed{};
    Scores Options{};
    Pose Cues{};
    bool Asking{},Blocked{};
    int Queries{};
};

struct Senses
{
    const Visitor* Focus{};
    std::array<XY,4> Offsets{};
    int Count{},Close{},Familiar{};
    double Distance=100.;
    bool Crowded{},Noise{};
};

// Stable tie break on the complete avatar identity, independent of arrival order.
// A wall can suppress recognition while nearby physical bodies still limit travel.
inline Senses Sense(int Slot,const Individual& D,const Dog& Live,std::span<const Visitor> People)
{
    Senses S;
    double Best=-1.e3;
    for (const auto& P : People)
    {
        const auto To=P.Feet-Live.Feet;
        const double Range=Length(To);
        if (Range<2.4)
        {
            S.Offsets[S.Count++]=To;
            if (Range<1.65) ++S.Close;
            if (Range<.88+.22*(1.-D.Confidence*.01) || (Range<1.6 && P.Speed>1.8))
                S.Crowded=true;
        }
        if (!Wilds::Perceived(Wilds::Cue::Sight,(P.SeenBy&(1u<<Slot))==0) || Range>6.)
        {
            if (Range<2.5 && P.Speed>1.) S.Noise=true;
            continue;
        }
        if (!P.Interested || P.Player==Guid{} || !P.Visit) continue;
        // A credit changes the next visit only, including distance and
        // target ranking. A mid-greeting step could break hand contact.
        int Prior=0;
        for (const auto& F : D.Friends)
            if (F.Player==P.Player) { Prior=F.Trust-int(F.Visit==P.Visit); break; }
        const double Rank=.5*Prior-Range+(Live.Watching==P.Player ? .55 : 0.);
        if (!S.Focus || Rank>Best || (Rank==Best && P.Player<S.Focus->Player))
        {
            S.Focus=&P; S.Distance=Range; S.Familiar=Prior; Best=Rank;
        }
    }
    S.Crowded|=S.Close>1;
    return S;
}

inline void Choose(Dog& Live,const Individual& D,const Senses& S,bool Disturbed,double Now,double Dt)
{
    const auto* P=S.Focus;
    const Guid Who=P ? P->Player : Guid{};
    const Key Visit=P ? P->Visit : 0;
    if (Who!=Live.Watching || Visit!=Live.WatchingVisit)
    {
        Live.Watching=Who;
        Live.WatchingVisit=Visit;
        Live.Attention=Live.Calm=0.;
        Live.ApproachSide={};
        Live.Asking=false;
        Live.Contact={};
    }
    Live.Attention=P ? Live.Attention+Dt : 0.;
    const bool Quiet=P && Wilds::StillAtAnchor(P->Speed,0.) && P->StillFor>=.5 &&
                     !S.Crowded && !Disturbed && !S.Noise;
    Live.Calm=Quiet ? Live.Calm+Dt : 0.;
    const double Familiar=S.Familiar;
    const bool Alert=S.Crowded || Disturbed;
    Live.SpaceFor=Alert ? 3. : std::max(0.,Live.SpaceFor-Dt);
    const bool CanGreet=Quiet && Live.SpaceFor==0. && Live.Calm>=.8 && S.Close<2;
    // Different quiet/play intervals on the world clock. A play bow needs
    // space, never consumes a toy, and ends without a scripted reward.
    const double Phase=std::fmod(Now+Wilds::Unit(D.Id)*29.,41.);
    const bool Tired=Live.Settled>2. && Live.Settled<10. && Live.Attention<2.;
    Live.Options={
        Tired ? 1.4 : P || S.Noise ? .38 : .60,
        P || S.Noise ? .64 : .2,
        CanGreet ? .36+.52*D.Confidence*.01+.25*std::min(2.,Familiar) : 0.,
        !P && !S.Count && !S.Noise && Phase>34. && Live.SpaceFor==0. &&
            (Live.Action==Intent::Play || Live.Settled>=10.) ? .49+.5*D.Playfulness*.01 : 0.
    };
    Intent Next=Intent::Rest;
    for (Intent I : {Intent::Observe,Intent::Approach,Intent::Play})
        if (Live.Options.Value(I)>Live.Options.Value(Next)) Next=I;
    Live.Age+=Dt;
    const double Current=Live.Options.Value(Live.Action);
    if (Current>0. && (Live.Age<1.1 || Live.Options.Value(Next)<Current+.08)) Next=Live.Action;
    if (Alert || (Live.Action==Intent::Retreat && Live.SpaceFor>2.)) Next=Intent::Retreat;
    if (Next!=Live.Action)
    {
        Live.Action=Next;
        Live.ApproachSide={};
        Live.EscapeTo=Live.Feet;
        Live.Age=Live.Settled=0.;
        Live.Contact={};
        Live.Asking=false;
    }
}

inline double Turn(double From,double To,double Limit)
{
    const double Angle=std::remainder(To-From,6.283185307179586);
    return From+std::clamp(Angle,-Limit,Limit);
}

inline void Express(Dog& L,const Individual& D,const Senses& S,double Now,double Dt)
{
    auto& C=L.Cues;
    const bool Moving=L.Speed>.01, Away=L.Action==Intent::Retreat;
    const bool Resting=L.Action==Intent::Rest && !Moving && L.Settled>.5;
    const double Seed=Wilds::Unit(D.Id);
    const double Beat=std::sin(Now*(1.7+Seed*.55)+6.28*Seed);
    const auto Ease=[&](double& Value,double Target,double Rate)
    {
        Value+=std::clamp(Target-Value,-Rate*Dt,Rate*Dt);
    };
    // Orient the ears and eyes before loading the forelegs. The renderer
    // can sample these same channels at either camera distance.
    Ease(C.Ear,Away ? -.85 : S.Focus || S.Noise ? .9 : .07*Beat,4.);
    Ease(C.Down,Resting ? 1. : 0.,1.7);
    Ease(C.Bow,L.Action==Intent::Play && C.Down<.1 ? .7+.25*std::sin(3.*L.Age) : 0.,2.);
    const bool Lean=L.Action==Intent::Approach && !L.Blocked;
    Ease(C.ForeWeight,Away ? -.6 : Moving ? .42 : Lean ? .72 : -.12,2.);
    C.Chest=(1.+.2*C.Down)*Beat;
    const auto To=S.Focus ? S.Focus->Feet-L.Feet : XY{};
    const double Look=S.Focus && !Away ? std::atan2(To.Y,To.X) : L.Yaw;
    // Never ask the neck alone to follow a visitor all the way around.
    // During a walk the feet still steer the body.
    if (S.Focus && !Away && !Moving && C.Down<.1 && L.Attention>.18 &&
        (L.Action==Intent::Observe || (Lean && S.Distance<=1.32)))
        L.Yaw=Turn(L.Yaw,Look,2.8*Dt);
    C.GazeYaw=Turn(L.Yaw,Turn(C.GazeYaw,Look,4.*Dt),.88);
    C.PawPhase=std::fmod(C.PawPhase+L.Speed*Dt/.74,1.);
}

template<class Path>
void Travel(Dog& L,const Individual& D,const Room& R,int Slot,const Senses& S,const Path& Route,double Dt)
{
    XY Goal=L.Feet;
    L.Blocked=false;
    const Place Prior=L.Bed;
    L.Bed=Place::None;
    if (L.Action==Intent::Retreat)
    {
        const auto Offsets=std::span(S.Offsets).first(S.Count);
        const auto Continue=L.EscapeTo-L.Feet;
        if (Continue.Size2()>.0004 && Wilds::Hare::Away(Offsets,Continue.Unit()) &&
            Route.Clear(L.Feet,L.EscapeTo,true))
            Goal=L.EscapeTo;
        else if (S.Crowded || (R.Disturbed && L.Age<1.8))
        {
            const auto Away=Wilds::Hare::Escape(Offsets,
                XY{std::cos(L.Yaw),std::sin(L.Yaw)},[&](XY Step)
                {
                    return Route.Clear(L.Feet,L.Feet+Step,true);
                });
            L.Blocked=!Away.Clear;
            L.EscapeTo=Goal=L.Feet+Away.Direction.Scale(Away.Metres);
        }
    }
    else if (L.Action==Intent::Approach && S.Focus)
    {
        const auto To=S.Focus->Feet-L.Feet;
        const double Gap=1.04+.28*(1.-.01*D.Confidence)-.03*std::min(2,S.Familiar);
        if (S.Distance>Gap+.02)
        {
            // Try a shoulder to either side when the direct line grazes
            // furniture. Retain the selected side through the approach.
            auto Aim=[&](XY Side)
            {
                const XY End=S.Focus->Feet+Side.Scale(Gap);
                for (const auto& P : Route.People)
                    if (&P!=S.Focus && Separation2(L.Feet,End,P.Feet)<1.65*1.65) return false;
                if (!Route.Clear(L.Feet,End)) return false;
                L.ApproachSide=Side;
                Goal=End;
                return true;
            };
            L.Blocked=L.ApproachSide.Size2()<.99 || !Aim(L.ApproachSide);
            const XY Out=To.Unit().Scale(-1.);
            for (double Angle : {0.,.52,-.52,1.04,-1.04})
            {
                if (!L.Blocked) break;
                const double C=std::cos(Angle),Sn=std::sin(Angle);
                L.Blocked=!Aim({Out.X*C-Out.Y*Sn,Out.X*Sn+Out.Y*C});
            }
        }
    }
    else if (L.Action==Intent::Rest)
    {
        L.Bed=FindBed(R,Slot,D.Favorite,&L.Feet,Route,Goal);
        L.Blocked=L.Bed==Place::None;
    }
    if (Prior!=L.Bed) L.Settled=0.;
    const auto Delta=Goal-L.Feet;
    const double Range=Length(Delta);
    const bool Retreat=L.Action==Intent::Retreat;
    if (Range>.02 && !L.Blocked)
    {
        const double Aim=std::atan2(Delta.Y,Delta.X);
        L.Yaw=Turn(L.Yaw,Aim,Dt*(Retreat ? 5.5 : 3.5));
        const bool Facing=std::cos(Aim-L.Yaw)>.98;
        const double Pace=Retreat ? 1.55 : .98;
        if (Facing && L.Age>=(Retreat ? .12 : .45) && L.Cues.Down<.1)
        {
            L.Speed=std::min({L.Speed+Dt*2.8,Pace,std::sqrt(3.5*Range),Range/Dt});
            const auto Step=L.Feet+Delta.Unit().Scale(L.Speed*Dt);
            if (Route.Clear(L.Feet,Step,Retreat)) L.Feet=Step;
            else { L.Blocked=true; L.Speed=0.; }
        }
        else L.Speed=0.;
    }
    else L.Speed=0.;
    L.Settled=L.Bed!=Place::None && Range<=.02 && !L.Blocked ? L.Settled+Dt : 0.;
}

// Only report willingness to Touchstone after orientation and a quiet pause.
// The owner's ticket must remain valid, including hand fit and cancellation.
// Return no reservation across a layout edit, changed target or interruption.
inline void Respond(Dog& L,Individual& D,const Senses& S,bool Edited,Guid Previous)
{
    const auto* P=S.Focus;
    const bool Calm=P && L.Calm>=4. && !L.Blocked && !L.SpaceFor && S.Distance<4. &&
                    (L.Action==Intent::Observe || L.Action==Intent::Approach);
    if (Calm) D.Remember(P->Player,P->Visit);
    if (L.Settled>=3. && D.Favorite==Place::None) D.Favorite=L.Bed;
    const XY Face{std::cos(L.Yaw),std::sin(L.Yaw)};
    const bool Ready=!Edited && P && Face.Dot((P->Feet-L.Feet).Unit())>.96 &&
                     (!P->Target || P->Target==D.Id) && S.Count==1 &&
                     L.Action==Intent::Approach && !L.Blocked &&
                     L.Speed==0. && L.Age>=1.2 && L.Calm>=2. && S.Distance<=1.32 &&
                     L.Cues.Ear>.5 && L.Cues.ForeWeight>.5 && P->ReachClear;
    Guid Next{};
    if (Ready && P->Target==D.Id && P->Ticket!=Guid{} &&
        (P->Ticket==L.Contact || (L.Asking && P->Begin && Previous==Guid{})))
        Next=P->Ticket;
    L.Contact=Next;
    L.Asking=Ready && Next==Guid{};
}
}
