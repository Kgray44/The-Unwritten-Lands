#include "Mill.h"
#include "Fellowship/GuestSight.h"
#include "Touchstone/Companionship.h"
#include <memory>
#include <iostream>

namespace Trial
{
namespace T=Touchstone;

// Use Touchstone's own seat, grant and ticket lifetime on the real visit
// handles. The actor's private policy never enters a repair projection.
struct Meeting
{
    T::Scene Scene{};
    T::Companionship Pair;
    T::Reply Reply{};

    void Start(F::Link First,F::Link Second)
    {
        const T::Neighbours Seats{{91,{First.Actor,First.Serial},301,6,81},
                                  {91,{Second.Actor,Second.Serial},302,7,82}};
        const unsigned Library=T::Bit(T::Pose::Shoulder);
        Scene={{Seats,60.,6.,2.,.98,true,true,true,true},Library,Library,T::Hand::None,T::Hand::None,
               true,true,{Seats,11,100,10000,T::Permission::Ask,true}};
        T::Rest A(Seats.A),B(Seats.B);
        Reply={T::Activity::Shoulder,124,Seats.B.Who,Seats.A.Who};
        REQUIRE(Pair.Invite(A,B,Scene,124,101) && Pair.Answer(Reply,true,Scene,102));
        REQUIRE(Pair.Observe(Scene,103).Variation==T::Pose::Shoulder);
    }

    void Leave(F::Link Who)
    {
        Pair.End({Who.Actor,Who.Serial},124);
        REQUIRE(!Pair.Observe(Scene,104).Ticket);
    }

    bool Clear()
    {
        return !Pair.Observe(Scene,105).Ticket && !Pair.Answer(Reply,true,Scene,106);
    }
};
struct Player
{
    F::Visit Session;
    F::Link Connection;
    F::Grant Rights;
    F::Guid Builder;
    bool Joined=false;
    F::Inbox Channel;
    Key Sequence=0;

    F::Request Dispatch(const F::Descriptor& Live,F::Action What,Key Op=0,Key Item=0,Key History=0)
    {
        const F::Request Message{What,++Sequence,Live.Generation,500,11,Item,History,Op};
        const auto Stamp=F::AddressOf(Connection);
        auto Check=[&]{return Channel.Route(Session,Connection,Stamp,Live,Rights,Message);};
        const bool Read=What==F::Action::Observe;
        REQUIRE(Check()==(Read ? F::Path::Inspect : What==F::Action::Recover ? F::Path::Recover : F::Path::Execute));
        REQUIRE(Check()==(Read ? F::Path::Inspect : F::Path::Recover));
        return Message;
    }

    Player(Key Epoch,Key Actor,const C::Bay& B)
        : Session(Epoch,Actor),Connection{Epoch,0,Actor},
          Rights{B.World,Actor,B.Rules,B.Site,true,true,Actor==B.StockOwner,Actor==B.Owner,Actor==B.Owner},
          Builder{Actor==7 ? 73u : 74u} {}

    // Exercise the First Companion hook with the same values as the dry tagged Waymark.
    struct Controller
    {
        bool Local,ClientReady;
        bool IsLocalController() const { return Local; }
        bool HasAuthority() const { return true; }
        int GetWorld() const { return 1; }
    };
    struct Landscape
    {
        struct { unsigned A=42,B=42,C=42,D=42; } WorldId;
        int AuthoredRevision=1;
        unsigned Digest=300;
        bool Ready=true;
        bool HasAuthority() const { return true; }
        int GetWorld() const { return 1; }
    };
    F::Participant Current(const F::Descriptor& Live) const
    {
        return F::AtController(Session,Connection,Rights,Builder,Controller{Connection.Actor==8,Joined},Landscape{},Live);
    }

    void Begin(const F::Descriptor& Live)
    {
        Channel={}; Sequence=0;
        ++Connection.Serial;
        REQUIRE(Session.Begin(Connection,Live,Rights,1,10)==F::Admission::Waiting);
    }

    void Join(const F::Descriptor& Live)
    {
        REQUIRE(Session.Finish(Connection,Live,Live,Rights,2,true)==F::Admission::Ready);
        Joined=true;
    }
};

struct Route : Mill
{
    Player Host,Guest;
    F::Exchange Pending;
    F::Reservation Hold;
    Q::BeamFit Binding{};
    Meeting Together;

    Route(bool Reverse,Key Epoch) : Mill(Reverse),Host(Epoch,8,Site),Guest(Epoch,7,Site)
    {
        Host.Begin(Live); Host.Join(Live);
    }

    void Leave(Player& P)
    {
        REQUIRE(P.Session.End(P.Connection,[&](F::Link Was)
        {
            Pending.Cancel(Was);
            Together.Leave(Was);
            P.Joined=false;
            if (Binding.Operation && Binding.Actor==Was.Actor)
            {
                REQUIRE(Hold.Release(Was,Goods.Claims)==Q::Result::Applied);
                Binding={};
            }
        }));
    }

    F::Readback View(const Player& P,const Q::BeamOffer* Transfer=nullptr,const C::Intent* Retry=nullptr) const
    {
        return F::Inspect(P.Current(Live),Live,Mark.Land,Published,Site,*this,Goods.Rack,Goods.Transfer,
            Published.Mill.Accepted.Operation ? Order(Goods.ClaimRevision) : Q::BeamFit{},Transfer,Retry);
    }

    void Observe(Player& P,const std::string& Action)
    {
        const auto& R=Published.Mill;
        REQUIRE(Together.Clear() && P.Session.Allows(P.Connection,Live,P.Rights,F::Right::Visit));
        if (Live.Generation==1)
        {
            REQUIRE(Q::LocateBeam(Offer,Goods.Rack,R.Stock,R.Installed,true)==Q::BeamHome::GiverRack);
            const auto Index=Q::FindPack(Goods.Load,Piece.Id);
            REQUIRE(Index!=Q::MaxPackNodes && Goods.Load.Nodes[Index].Parent==Site.StockTile);
            // Test-only custody assertion. Private pack contents are not sent.
            std::cout<<"recoverable-before";
            return;
        }
        const auto Message=Action=="observe" ? P.Dispatch(Live,F::Action::Observe) :
            Action=="fit-retry" ? P.Dispatch(Live,F::Action::Recover,Fit.Operation,Fit.Item,Fit.History) :
            P.Dispatch(Live,F::Action::Recover,Offer.Operation,Offer.Prepared.Item,Offer.Prepared.History);
        const auto Reply=View(P,Action=="delivery-retry" ? &Offer : nullptr,Action=="fit-retry" ? &Fit : nullptr);
        REQUIRE(Reply.Status==(Action=="observe" ? Result::Ready : Result::Replay));
        const auto Answer=F::ReadMessage(P.Current(Live),Live,Mark.Land,Published,Site,*this,Goods.Rack,
            Goods.Transfer,R.Accepted.Operation ? Order(Goods.ClaimRevision) : Q::BeamFit{},Message);
        REQUIRE(Answer.Status==F::Outcome::Committed && Answer.View==Reply.View);
        const auto& V=Answer.View;
        REQUIRE(V==View(Host).View && V.Generation==Live.Generation);
        REQUIRE(R.Stock.Count==(V.Operation ? 2 : 3) && R.Installed.Count==(V.Operation ? 1 : 0));
        REQUIRE(R.Offcut.Item==103 && R.LossGrams==200 && R.Delivered.Actor==Site.StockOwner);
        if (V.Operation) REQUIRE(R.Event.Actor==Site.Owner && R.Accepted.Builder==Fit.Builder);
        std::cout<<"view";
        for (auto Value : {V.Generation,V.Site,V.Slot,V.Neighbor,V.Transfer,V.Operation,V.Item,V.Origin,
                           V.Shaped,V.Delivered,V.Installed,V.StockRevision,V.AssemblyRevision})
            std::cout<<" "<<Value;
        std::cout<<" "<<V.Piece[0];
    }

    void Sight(Player& P,bool Occluded)
    {
        namespace E=Echoes;
        REQUIRE(&P==&Guest && P.Joined);
        const auto R=P.Dispatch(Live,F::Action::Observe);
        const auto& Pin=Goods.Bank;
        const E::Audience Who{P.Connection.Actor,E::JournalKey(P.Connection.Actor),Live.Land.Id,
                              unsigned(Live.Land.Authored),Live.Land.Terrain};
        const E::Observer Peer{P.Session,P.Connection,Live,P.Rights,Who};
        const auto Forbidden=[](const E::Site&)->std::optional<E::Trace>{ REQUIRE(false); return {}; };
        REQUIRE(!F::InspectGuest(Host.Connection,R,Pin,Peer,Forbidden));
        auto Old=P.Connection;
        --Old.Serial;
        REQUIRE(!F::InspectGuest(Old,R,Pin,Peer,Forbidden));
        auto Altered=R;
        Altered.What=F::Action::Recover;
        REQUIRE(!F::InspectGuest(P.Connection,Altered,Pin,Peer,Forbidden));
        Altered=R; Altered.Slot=Site.Neighbor;
        REQUIRE(!F::InspectGuest(P.Connection,Altered,Pin,Peer,Forbidden));
        Altered=R; --Altered.Generation;
        REQUIRE(!F::InspectGuest(P.Connection,Altered,Pin,Peer,Forbidden));
        auto Foreign=Pin;
        ++Foreign.Terrain;
        REQUIRE(!F::InspectGuest(P.Connection,R,Foreign,Peer,Forbidden));

        // Both samples must be visible to this visitor. Only the first
        // wheel sample survives the synthetic obstruction. No UE raycast.
        const E::Perspective View{{-3.4,0.,1.55},{1.,0.,0.},{-3.4,0.,1.}};
        const auto Read=[&](const E::Site& Current)
        {
            REQUIRE(Current==Pin);
            return E::Recognize(Room.Axle,View,[&](E::Trace T,E::Point Sample)
            {
                return T==E::Trace::Wheel && (!Occluded || Sample.Y<Room.Axle.Y);
            });
        };
        REQUIRE(!F::InspectGuest(P.Connection,R,Pin,Peer,[&](const E::Site& S)
        {
            P.Rights.Observe=false;
            return Read(S);
        }));
        REQUIRE(!F::InspectGuest(P.Connection,R,Pin,Peer,Forbidden));
        P.Rights.Observe=true;
        const auto Seen=F::InspectGuest(P.Connection,R,Pin,Peer,Read);
        if (Occluded)
        {
            REQUIRE(!Seen);
            std::cout<<"hidden";
            return;
        }
        REQUIRE(Seen && Seen->Observer==Who.Observer && Seen->Seen==E::Trace::Wheel &&
                Seen->Site==Site.Site && Seen->Generation==Mark.Land.Terrain &&
                !Seen->Committed && !Seen->Sequence && Seen->EventId.empty() && !Peer.MayDeliver(Pin,*Seen));
        std::cout<<"visible";
    }

    void Run(Player& P,const std::string& Action)
    {
        auto& Sender=Site.StockOwner==7 ? Guest : Host;
        auto& Receiver=Site.Owner==7 ? Guest : Host;
        if (Action=="begin") { P.Begin(Live); std::cout<<"waiting"; }
        else if (Action=="join") { P.Join(Live); REQUIRE(Together.Clear()); std::cout<<"joined"; }
        else if (Action=="leave") { Leave(P); std::cout<<"left"; }
        else if (Action=="behind-wall" || Action=="at-bend") Sight(P,Action=="behind-wall");
        else if (Action=="pair") { REQUIRE(P.Joined); Together.Start(Host.Connection,Guest.Connection); std::cout<<"temporary"; }
        else if (Action=="cancel" || Action=="digest" || Action=="rights")
        {
            REQUIRE(!P.Joined);
            if (Action=="cancel") Leave(P);
            else
            {
                auto Seen=Live;
                if (Action=="digest") ++Seen.Content;
                else P.Rights.Enter=false;
                const auto Expected=Action=="digest" ? F::Admission::Content : F::Admission::Denied;
                REQUIRE(P.Session.Finish(P.Connection,Seen,Live,P.Rights,2,true)==Expected);
                P.Rights.Enter=true;
            }
            REQUIRE(!P.Session.Allows(P.Connection,Live,P.Rights,F::Right::Visit));
            REQUIRE(Host.Session.Allows(Host.Connection,Live,Host.Rights,F::Right::Visit));
            std::cout<<"refused";
        }
        else if (Action=="offer")
        {
            REQUIRE(&P==&Sender && Live.Generation==1);
            P.Dispatch(Live,F::Action::Offer,Offer.Operation,Offer.Prepared.Item,Offer.Prepared.History);
            auto Send=[&]{return Pending.Offer(Live,P.Current(Live),Receiver.Current(Live),F::Address(Site),Offer,3,10);};
            REQUIRE(Send()==Q::Result::Applied && Send()==Q::Result::Replay);
            std::cout<<"offered";
        }
        else if (Action=="accept" || Action=="late")
        {
            REQUIRE(&P==&Receiver);
            P.Dispatch(Live,F::Action::Accept,Offer.Operation,Offer.Prepared.Item,Offer.Prepared.History);
            const auto Consent=Pending.Accept(Live,Sender.Current(Live),P.Current(Live),F::Address(Site),Offer,4,true,true,true);
            if (Action=="late") { REQUIRE(!Consent.Authorized); std::cout<<"denied"; return; }
            REQUIRE(Consent.Authorized);
            Deliver(Consent);
            std::cout<<"delivered";
        }
        else if (Action=="reserve")
        {
            REQUIRE(&P==&Receiver && Live.Generation==2);
            P.Dispatch(Live,F::Action::Reserve,Fit.Operation,Fit.Item,Fit.History);
            Binding=Order(Goods.Claims.Revision);
            auto Moved=Goods.Transfer;
            ++Moved.Bay.Slot;
            const auto Before=Goods.Claims;
            REQUIRE(Hold.Reserve(P.Current(Live),Live,Published.Mill,Moved,Fit,Binding,Goods.Claims,Piece,10,30)==Q::Result::Conflict);
            REQUIRE(Before==Goods.Claims);
            auto Reserve=[&]{return Hold.Reserve(P.Current(Live),Live,Published.Mill,Goods.Transfer,Fit,Binding,Goods.Claims,Piece,10,30);};
            REQUIRE(Reserve()==Q::Result::Applied && Reserve()==Q::Result::Replay);
            REQUIRE(!Hold.Confirm(P.Current(Live),Live,Site,Goods.Transfer,Fit,Binding,30));
            REQUIRE(Q::LocateBeam(Offer,Goods.Rack,Published.Mill.Stock,Published.Mill.Installed,
                true,&Published.Mill.Delivered)==Q::BeamHome::StagingStack);
            std::cout<<"reserved";
        }
        else if (Action=="rival")
        {
            REQUIRE(&P==&Sender);
            auto Rival=Fit;
            Rival.Actor=P.Connection.Actor; Rival.Builder=P.Builder; ++Rival.Operation;
            auto Request=Order(Goods.Claims.Revision);
            Request.Actor=Rival.Actor; Request.Operation=Rival.Operation;
            const auto Before=Goods.Claims;
            F::Reservation Other;
            REQUIRE(Other.Reserve(P.Current(Live),Live,Published.Mill,Goods.Transfer,Rival,Request,Goods.Claims,Piece,11,30)==Q::Result::Denied);
            REQUIRE(Other.Reserve(P.Current(Live),Live,Published.Mill,Goods.Transfer,Fit,Binding,Goods.Claims,Piece,11,30)==Q::Result::Denied);
            // Even a second otherwise valid request by the authorized builder loses the same member.
            Request.Actor=Fit.Actor; Rival.Actor=Fit.Actor; Rival.Builder=Fit.Builder;
            REQUIRE(Other.Reserve(Receiver.Current(Live),Live,Published.Mill,Goods.Transfer,Rival,Request,
                Goods.Claims,Piece,11,30)==Q::Result::Blocked);
            REQUIRE(Goods.Claims==Before);
            std::cout<<"contested";
        }
        else if (Action=="expire")
        {
            REQUIRE(Hold.Expire(29,Goods.Claims)==Q::Result::Stale);
            REQUIRE(Hold.Expire(30,Goods.Claims)==Q::Result::Applied);
            Binding={};
            std::cout<<"expired";
        }
        else if (Action=="revoke")
        {
            P.Rights.Fit=false;
            REQUIRE(!Hold.Confirm(P.Current(Live),Live,Site,Goods.Transfer,Fit,Binding,12));
            REQUIRE(Hold.Release(P.Connection,Goods.Claims)==Q::Result::Applied);
            Binding={};
            P.Rights.Fit=true;
            std::cout<<"released";
        }
        else if (Action=="early")
        {
            REQUIRE(!Hold.Confirm(P.Current(Live),Live,Site,Goods.Transfer,Fit,Binding,12));
            REQUIRE(View(P,nullptr,&Fit).Status==Result::Stale);
            std::cout<<"stale";
        }
        else if (Action=="install" || Action=="damage")
        {
            P.Dispatch(Live,F::Action::Fit,Fit.Operation,Fit.Item,Fit.History);
            auto Claim=Hold.Confirm(P.Current(Live),Live,Site,Goods.Transfer,Fit,Binding,12);
            REQUIRE(Claim);
            auto Status=Install(P.Current(Live),*Claim,Binding,Action=="damage");
            if (Action=="damage")
            {
                REQUIRE(Status==Result::Damaged && Hold.Release(P.Connection,Goods.Claims)==Q::Result::Applied);
                REQUIRE(!fs::exists("3.visible"));
                std::cout<<"discarded";
            }
            else
            {
                REQUIRE(Status==Result::Ready);
                Hold={};
                std::cout<<"installed";
            }
            Binding={};
        }
        else if (Action=="negative")
        {
            F::RepairView Cursor(P.Connection,Site.Site,Site.Slot,Site.Neighbor,2);
            const auto New=View(P);
            REQUIRE(Cursor.Receive(P.Connection,New)==Result::Ready);
            REQUIRE(Cursor.Receive(P.Connection,New)==Result::Replay);
            auto Old=New;
            --Old.View.Generation;
            REQUIRE(Cursor.Receive(P.Connection,Old)==Result::Stale);
            auto Foreign=P.Connection;
            --Foreign.Serial;
            REQUIRE(Cursor.Receive(Foreign,{})==Result::Stale && Cursor.Current());
            auto Mutated=New;
            ++Mutated.View.Item;
            REQUIRE(Cursor.Receive(P.Connection,Mutated)==Result::Conflict && *Cursor.Current()==New.View);
            auto Changed=Fit; ++Changed.PieceId[0];
            REQUIRE(View(P,nullptr,&Changed).Status==Result::Conflict);
            auto Other=Offer; ++Other.Prepared.History;
            REQUIRE(View(P,&Other).Status==Result::Conflict);
            P.Rights.Observe=false;
            auto Denied=View(P);
            REQUIRE(Denied.Status==Result::Denied && Denied.View==F::Observation{});
            REQUIRE(Cursor.Receive(P.Connection,Denied)==Result::Denied && !Cursor.Current());
            REQUIRE(Cursor.Receive(P.Connection,New)==Result::Stale);
            P.Rights.Observe=true;
            auto Mixed=Published;
            ++Mixed.Mill.Site.Neighbor;
            REQUIRE(F::Inspect(P.Current(Live),Live,Mark.Land,Mixed,Site,*this,Goods.Rack,Goods.Transfer,
                Order(Goods.ClaimRevision)).Status!=Result::Ready);
            const auto Saved=Live.Generation;
            --Live.Generation;
            REQUIRE(View(P).Status!=Result::Ready);
            Live.Generation=Saved;
            std::cout<<"protected";
        }
        else if (Action=="observe" || Action=="delivery-retry" || Action=="fit-retry") Observe(P,Action);
        else REQUIRE(false);
    }
};
}

// A trusted test driver binds each command to its transport endpoint.
// The alias and verbs are test controls, never an RPC or an identity source.
int main(int argc,char** argv)
{
    REQUIRE(argc==3);
    auto Game=std::make_unique<Trial::Route>(std::string_view(argv[1])=="reverse",std::stoull(argv[2]));
    std::string Endpoint,Action;
    while (std::cin>>Endpoint>>Action)
    {
        REQUIRE(Endpoint=="host" || Endpoint=="guest");
        Game->Run(Endpoint=="host" ? Game->Host : Game->Guest,Action);
        std::cout<<std::endl;
    }
    REQUIRE(!Game->Guest.Joined && Game->Host.Joined);
    Game->Leave(Game->Host);
}
