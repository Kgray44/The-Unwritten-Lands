#include "MillFixture.h"
#include "Menagerie/WildsBridge.h"
#include <limits>

using namespace MillFixture;

static void Records()
{
    auto R=FirstMeeting(Mill);
    R.Dogs[0].Playfulness=77;
    auto& A=R.Dogs[0];
    CHECK_MN(A.Remember(First,3) && !A.Remember(First,3) && !A.Remember(First,2));
    CHECK_MN(A.Remember(Second,4) && A.Knows(First)==1 && R.Dogs[1].Knows(First)==0);
    CHECK_MN(!A.Remember({},1));
    for (Word I=0; I<14; ++I) CHECK_MN(A.Remember({I+100},1));
    CHECK_MN(!A.Remember({999},1) && A.Knows(First)==1);
    Record Image{};
    Residents Out{};
    CHECK_MN(Encode(R,Image) && Decode(Image,Mill,Out) && Out==R);
    const auto Kept=Out;
    auto Reject=[&](auto Bytes,Home H=Mill)
    {
        CHECK_MN(!Decode(Bytes,H,Out) && Out==Kept);
    };
    for (std::size_t I=0; I<Image.size(); ++I) Reject(std::span(Image).first(I));
    Home Wrong=Mill;
    ++Wrong.World[3]; Reject(Image,Wrong);
    Wrong=Mill; ++Wrong.Mill; Reject(Image,Wrong);
    Wrong=Mill; ++Wrong.Terrain; Reject(Image,Wrong);
    Wrong=Mill; ++Wrong.Site; Reject(Image,Wrong);
    auto Broken=Image;
    ++Broken[3]; Reject(Broken);
    Broken=Image;
    Broken[40]=120; Reject(Broken);
    Broken=Image;
    std::copy_n(Image.begin()+36,4,Broken.begin()+36+407); Reject(Broken);
    Broken=Image;
    std::copy_n(Image.begin()+43,16,Broken.begin()+43+25); Reject(Broken);
    R.Dogs[1].Id=R.Dogs[0].Id;
    CHECK_MN(!Encode(R,Broken));
    std::printf("PASS record %zu truncations, foreign world/terrain/mill/site, duplicate resident/avatar, cap, replay\n",Image.size());
}

static void Streaming()
{
    Yard Y;
    Window Bad=Y.W;
    Bad.Authority=false;
    CHECK_MN(Y.Site.Enter(Bad,0,Y.Layout,{},Y)==Admission::Denied);
    Bad=Y.W; Bad.Enabled=false;
    CHECK_MN(Y.Site.Enter(Bad,0,Y.Layout,{},Y)==Admission::Denied);
    Y.Available=false;
    CHECK_MN(Y.Site.Enter(Y.W,0,Y.Layout,{},Y)==Admission::Held && !Y.Site.Find(Y.Memory.Dogs[0].Id));
    Y.Available=true;
    auto P=std::array{Guest(First),Guest(Second,1,{3.2,3.25})};
    Y.Wake(P);
    const auto* A=&Y.Pet(0);
    const auto* B=&Y.Pet(1);
    CHECK_MN(A!=B);
    for (int I=0; I<128; ++I)
    {
        std::swap(P[0],P[1]);
        CHECK_MN(Y.Site.Enter(Y.W,0,Y.Layout,P,Y)==Admission::Occupied);
        CHECK_MN(&Y.Pet(0)==A && &Y.Pet(1)==B);
    }
    Y.Step(100,P);
    std::swap(P[0],P[1]);
    Y.Step(120,std::span(P).first(1));
    Y.Step(100,P);
    Y.Trace("rejoin");
    CHECK_MN(Y.Memory.Dogs[0].Knows(First)==1 && Y.Memory.Dogs[0].Knows(Second)==1);
    const auto Before=Y.Memory;
    const Window Old=Y.W;
    CHECK_MN(Y.Site.Leave(Y.W) && !Y.Site.Find(Y.Memory.Dogs[1].Id));
    CHECK_MN(Y.Site.Enter(Old,Y.Now,Y.Layout,P,Y)==Admission::Denied);
    const int Calls=Y.Calls;
    for (int I=0; I<10000; ++I)
        CHECK_MN(Y.Site.Advance(Old,Y.Now+I,Y.Layout,{},Y)==Update::Stale);
    CHECK_MN(Y.Calls==Calls && Y.Memory==Before);
    Y.Now+=604800.; ++Y.W.Sequence;
    Y.Wake(P);
    CHECK_MN(!Y.Site.Leave(Old));
    CHECK_MN(Y.Site.Advance(Old,Y.Now+.05,Y.Layout,P,Y)==Update::Stale);
    Y.Step(100,P);
    CHECK_MN(Y.Memory==Before);
    Y.W.Enabled=false;
    CHECK_MN(Y.Site.Advance(Y.W,Y.Now+.05,Y.Layout,P,Y)==Update::Suspended);
    CHECK_MN(Y.Memory==Before && !Y.Site.Find(Before.Dogs[0].Id));
    std::printf("PASS 128 duplicate windows, split/rejoin, 10000 distant callbacks, 0 distant probes, opt-out\n");
}

static void Contact()
{
    for (int Case=0; Case<8; ++Case)
    {
        Yard Y;
        auto P=std::array{Guest(First)};
        auto& V=P[0];
        V.Target=Y.Memory.Dogs[0].Id;
        V.Begin=true; V.Ticket=Hand;
        Y.Wake(P); Y.Step(1,P);
        V.Begin=false;
        Y.Step(120,P);
        CHECK_MN(Y.Pet(0).Asking && Y.Pet(0).Contact==Guid{} && !Y.Pet(1).Asking);
        V.Begin=true; Y.Step(1,P); V.Begin=false;
        CHECK_MN(Y.Pet(0).Contact==Hand && !Y.Pet(0).Asking);
        Y.Step(5,P);
        CHECK_MN(Y.Pet(0).Contact==Hand);
        const auto Prior=Y.Memory;
        switch (Case)
        {
        case 0: V.ReachClear=false; break;
        case 1: V.Interested=false; break;
        case 2: V.SeenBy=0; break;
        case 3: V.Ticket={}; break;
        case 4: V.Player=Second; break;
        case 5: ++Y.Layout.Revision; Y.Furniture[1].X=540; break;
        case 6: Y.Step(1); break;
        case 7:
        {
            const auto Crowd=std::array{V,Guest(Second,1,Y.Pet(0).Feet+XY{.3,.2})};
            Y.Step(1,Crowd);
            CHECK_MN(Y.Pet(0).Action==Intent::Retreat);
            break;
        }
        }
        if (Case<6) Y.Step(1,P);
        CHECK_MN(Y.Pet(0).Contact==Guid{} && Y.Memory==Prior);
        V=Guest(First); V.Target=Prior.Dogs[0].Id; V.Ticket=Hand;
        Y.Step(120,P);
        CHECK_MN(Y.Pet(0).Contact==Guid{} && Y.Memory==Prior);
    }
    std::puts("PASS 8 interruptions, no replay or extra trust");
}

static void Greeting()
{
    Yard Y;
    Y.Wake();
    auto P=std::array{Guest(First,1,{-1.08,1.85})};
    auto& V=P[0];
    V.Target=Y.Memory.Dogs[0].Id;
    Y.Step(15,P);
    CHECK_MN(!Y.Pet(0).Asking && std::cos(Y.Pet(0).Yaw)>-.96);
    Y.Step(35,P);
    CHECK_MN(Y.Pet(0).Asking && std::cos(Y.Pet(0).Yaw)<-.96);
    CHECK_MN(!Y.Memory.Dogs[0].Knows(First));
    V.Begin=true; V.Ticket=Hand; Y.Step(1,P); V.Begin=false;
    const XY Before=Y.Pet(0).Feet;
    for (int I=0; I<75; ++I)
    {
        Y.Step(1,P);
        CHECK_MN(Y.Pet(0).Contact==Hand && Length(Y.Pet(0).Feet-Before)<.0001);
    }
    CHECK_MN(Y.Memory.Dogs[0].Knows(First)==1);
    auto Stale=Y.Layout;
    Stale.Exit={0,185,80,80,1,0};
    CHECK_MN(Y.Site.Advance(Y.W,Y.Now-.1,Stale,P,Y)==Update::Stale && Y.Pet(0).Contact==Hand);
    auto LostFloor=[](XY A,XY,double,Key) { return Wilds::Support{A.Y>0.,true,0.,0.}; };
    const auto Prior=Y.Memory;
    CHECK_MN(Y.Site.Advance(Y.W,Y.Now+.05,Y.Layout,P,LostFloor)==Update::Suspended);
    CHECK_MN(!Y.Site.Find(V.Target) && Y.Memory==Prior);
    Yard Blocked;
    Blocked.Furniture[1]={150,185,27,140,1,0};
    V=Guest(First,1,{3.,1.85});
    Blocked.Wake(P); Blocked.Step(110,P);
    CHECK_MN(Blocked.Pet(0).Blocked && !Blocked.Pet(0).Asking &&
             Blocked.Pet(0).Cues.ForeWeight<=0. && Blocked.Memory.Dogs[0].Knows(First)==0);
    std::puts("PASS rear arrival, held greeting across credit, stale edit, lost support, blocked posture");
}

static void Space()
{
    Yard Y;
    Y.Wake();
    auto People=std::array{Guest(First,1,{.45,1.85}),Guest(Second,1,{.45,-1.85})};
    Y.Step(1,People);
    for (int I=0; I<2; ++I) CHECK_MN(Y.Pet(I).Action==Intent::Retreat);
    for (int J=0; J<25; ++J)
    {
        const double Gaps[]={Length(Y.Pet(0).Feet-People[0].Feet),Length(Y.Pet(1).Feet-People[1].Feet)};
        Y.Step(1,People);
        for (int I=0; I<2; ++I)
            CHECK_MN(Length(Y.Pet(I).Feet-People[I].Feet)>=Gaps[I]-.0001);
    }
    Y.Trace("crowd");
    for (int I=0; I<2; ++I)
        CHECK_MN(Length(Y.Pet(I).Feet-People[I].Feet)>.9 && !Y.Pet(I).Asking);
    Y.Step(180,People);
    CHECK_MN(Y.Peak<=31 && Y.Changes[0]<6 && Y.Changes[1]<6);
    Yard Z;
    Z.Wake();
    const auto Pair=std::array{Guest(First,1,{.55,1.65}),Guest(Second,1,{.5,2.1})};
    Z.Step(24,Pair);
    CHECK_MN(Length(Z.Pet(0).Feet-Pair[0].Feet)>.9 && Length(Z.Pet(0).Feet-Pair[1].Feet)>.9);
    std::printf("PASS crowd, max support calls/dog/step=%d switches=%d/%d\n",std::max(Y.Peak,Z.Peak),Y.Changes[0],Y.Changes[1]);
}

static void RoomChanges()
{
    Yard Y;
    Y.Wake();
    CHECK_MN(!Fits(Y.Layout,{-1.,2.},{-1.,-2.}));
    CHECK_MN(!Fits(Y.Layout,{0,1.85},{5.9,1.85}));
    CHECK_MN(!Fits(Y.Layout,{4,1.85},{2.8,.74}));
    Y.Furniture[1]={0,185,27,27,1,0};
    CHECK_MN(!Y.Site.CanFurnish(Y.Layout));
    Y.Furniture[1]={400,185,27,27,1,0};
    ++Y.Layout.Revision;
    CHECK_MN(Y.Site.CanFurnish(Y.Layout));
    Y.Memory.Dogs[0].Favorite=Place::Hearth;
    Y.Step(195);
    CHECK_MN(Y.Pet(0).Bed==Place::Quiet && Y.Memory.Dogs[0].Favorite==Place::Hearth);
    CHECK_MN(Y.Site.Leave(Y.W)); ++Y.W.Sequence; Y.Wake();
    CHECK_MN(Y.Pet(0).Bed==Place::Quiet && Y.Pet(1).Bed==Place::Hearth);
    Y.Furniture[1].X=560.; ++Y.Layout.Revision;
    Y.Step(195);
    Y.Trace("chair-away");
    CHECK_MN(Y.Pet(0).Bed==Place::Hearth && Y.Pet(0).Settled>1.);
    Y.Layout.Exit.Cos=std::numeric_limits<double>::quiet_NaN();
    CHECK_MN(Y.Site.Advance(Y.W,Y.Now+.05,Y.Layout,{},Y)==Update::Suspended);
    std::puts("PASS swept exit, hearth corner, occupied chair, fallback and restored favorite");
}

static void Quiet()
{
    Yard Y;
    Y.Wake();
    bool Played[2]{};
    for (int J=0; J<1200; ++J)
    {
        Y.Step(1);
        for (int I=0; I<2; ++I)
        {
            const auto& D=Y.Pet(I);
            if (!Played[I] && D.Action==Intent::Play && D.Cues.Bow>.5)
            {
                Played[I]=true;
                Y.Trace("play");
            }
        }
    }
    CHECK_MN(Played[0] && Played[1] && Y.Changes[0]<=5 && Y.Changes[1]<=5);
    const auto Prior=Y.Memory;
    auto P=std::array{Guest(First)};
    P[0].SeenBy=0; Y.Step(200,P);
    P[0].Interested=false; P[0].SeenBy=3; Y.Step(200,P);
    CHECK_MN(Y.Memory==Prior && !Y.Pet(0).Asking && !Y.Pet(1).Asking);
    Y.Layout.Disturbed=true;
    Y.Step(1,P);
    CHECK_MN(Y.Pet(0).Action==Intent::Retreat && Y.Pet(1).Action==Intent::Retreat);
    std::printf("PASS quiet minute, play, sight, opt-out, disturbance, memory local=%zu live=%zu bytes\n",
                sizeof(Residents),sizeof(Meeting));
}

// Match the member shapes read on the Wilds game thread. A quarter-turn
// and nonzero origin guard centimetres vs metres and local vs world axes.
static void Boundary()
{
    struct Vector { double X,Y,Z; };
    struct Id { Word A,B,C,D; };
    struct Site { Word Key=731; Vector Origin{300,600,30},Forward{0,1,0}; };
    struct List
    {
        Site Patch;
        bool IsValidIndex(int I) const { return I==0; }
        const Site& operator[](int I) const { CHECK_MN(I==0); return Patch; }
    };
    struct Census { Id World{42,42,42,42}; Word Terrain=300; int Revision=6,Recipe=7; List Sites; };
    struct Island
    {
        Id WorldId{42,42,42,42};
        Word Digest=300,TerrainDigest=300;
        int AuthoredRevision=6;
        struct { int Version=7; } Recipe;
        bool Ready=true,Host=true;
        int Scene=1;
        bool HasAuthority() const { return Host; }
        int GetWorld() const { return Scene; }
    };
    struct Walker
    {
        Vector Feet{300,800,30};
        double Speed=0.,StillFor=2.;
        bool SightBlocked(int& Queries,Vector Eye,Word Patch,double Time) const
        {
            CHECK_MN(Patch==731 && Time>=0. && Eye.Z>58. && Eye.Z<=78.);
            ++Queries;
            return Eye.X>300.;
        }
    };
    Yard Y;
    Census Survey;
    Island Land;
    auto Owner=Land;
    const auto H=ProjectHome(Land,Mill.Mill,Mill.Site);
    CHECK_MN(H==Mill);
    const auto Attach=[&](){return Bind(Owner,Land,Survey,0,H,1,true);};
    Owner.Host=false; CHECK_MN(!Attach().Authority);
    Owner.Host=true; Owner.Scene=2; CHECK_MN(!Attach().Authority);
    Owner.Scene=1; Survey.Revision=5; CHECK_MN(!Attach().Authority);
    Survey.Revision=6; ++Survey.Sites.Patch.Key; CHECK_MN(!Attach().Authority);
    --Survey.Sites.Patch.Key;
    Y.W=Attach();
    Y.Wake();
    Walker Person;
    std::array<Visitor,1> P{};
    auto& V=P[0];
    int Queries=0;
    for (int I=0; I<85; ++I)
    {
        CHECK_MN(Observe(Queries,Survey.Sites.Patch,Person,Y.Site,Y.Now,First,1,true,V));
        CHECK_MN(V.Feet.X==2. && V.Feet.Y==0. && V.SeenBy==1);
        const Word Target=Y.Memory.Dogs[0].Id;
        const double Cm=100.*Length(V.Feet-Y.Pet(0).Feet);
        const bool Offered=Offer(V,Target,Cm,true,true,I>=70 ? Hand : Guid{},I==70);
        CHECK_MN(Offered==(Cm<=HomeIntent::UseCm));
        Y.Step(1,P,.1);
    }
    CHECK_MN(Y.Pet(0).Contact==Hand && Y.Memory.Dogs[0].Knows(First)==1);
    CHECK_MN(Y.Memory.Dogs[1].Knows(First)==0 && Queries==170);
    CHECK_MN(!Offer(V,V.Target,90.,true,false,Hand));
    Y.Step(1,P,.1);
    CHECK_MN(Y.Pet(0).Contact==Guid{});
    Person.Feet.Z+=500.;
    CHECK_MN(!Observe(Queries,Survey.Sites.Patch,Person,Y.Site,Y.Now,First,1,true,V));
    std::puts("PASS Wilds 10 Hz rotated mill fixture, authority, sight, full identity, reach, focus loss");
}

static void Matched()
{
    // Same origin, opposite starting sides, then exchange only temperament.
    // Per-frame movement and cues remain bounded at both sensor cadences.
    for (int Swap=0; Swap<2; ++Swap)
        for (int Traits=0; Traits<2; ++Traits)
            for (double Dt : {.05,.1})
            {
                Yard Y;
                if (Swap) std::swap(Y.Layout.Spots[0],Y.Layout.Spots[1]);
                if (Traits)
                {
                    auto& Dogs=Y.Memory.Dogs;
                    std::swap(Dogs[0].Confidence,Dogs[1].Confidence);
                    std::swap(Dogs[0].Playfulness,Dogs[1].Playfulness);
                }
                auto P=std::array{Guest(First)};
                Y.Wake(P);
                for (int I=0; I<120; ++I)
                {
                    P[0].Feet.X=2.+(I%2 ? .005 : -.005);
                    Y.Step(1,P,Dt);
                }
                CHECK_MN(Y.Pet(Traits).Asking && Y.Pet(Traits).Action==Intent::Approach);
                CHECK_MN(!Y.Pet(1-Traits).Asking && Y.Pet(1-Traits).Action==Intent::Observe);
                CHECK_MN(Y.Changes[Traits]<=2 && Y.Changes[1-Traits]<=1);
                if (Swap && Dt==.1) Y.Trace(Traits ? "traits-swapped" : "sides-swapped");
            }

    Yard A,B;
    auto P=std::array{Guest(First,1,{.65,1.6}),Guest(Second,1,{.65,2.1})};
    A.Wake(); B.Wake();
    for (int I=0; I<160; ++I)
    {
        A.Step(1,P);
        std::swap(P[0],P[1]); B.Step(1,P); std::swap(P[0],P[1]);
        for (int J=0; J<2; ++J)
        {
            CHECK_MN(Length(A.Pet(J).Feet-B.Pet(J).Feet)<.0001);
            CHECK_MN(A.Pet(J).Action==B.Pet(J).Action && A.Pet(J).Watching==B.Pet(J).Watching);
        }
    }
    CHECK_MN(A.Memory==B.Memory);
    std::puts("PASS 8 matched side/trait/rate runs, 160 reversed visitor samples, 5 mm jitter");
}

int main()
{
    Matched();
    Boundary();
    Records();
    Streaming();
    Contact();
    Greeting();
    Space();
    RoomChanges();
    Quiet();
}
