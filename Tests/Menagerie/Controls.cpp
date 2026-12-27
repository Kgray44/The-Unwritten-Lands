#include "MillFixture.h"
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

int main()
{
    Records();
    Streaming();
    Contact();
    Space();
    RoomChanges();
    Quiet();
}
