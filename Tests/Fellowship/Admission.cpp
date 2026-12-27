#include "Fellowship/Visit.h"
#include <cstdio>
#include <cstdlib>

using namespace Fellowship;
#define CHECK(X) do { if (!(X)) { std::fprintf(stderr,"line %d: %s\n",__LINE__,#X); std::exit(1); } } while(false)

struct Endpoint
{
    int World=1;
    bool Server=true,Local=false,ClientReady=false,Ready=true;
    struct { unsigned A=42,B=42,C=42,D=42; } WorldId;
    int AuthoredRevision=1;
    unsigned Digest=300;
    bool HasAuthority() const {return Server;}
    bool IsLocalController() const {return Local;}
    int GetWorld() const {return World;}
};

int main()
{
    constexpr Descriptor Live{{{42,42,42,42},1,300},91,1,700,4,1};
    Endpoint Host,Guest,Land;
    Host.Local=true;
    CHECK(CompanionReady(Host,Land,Live.Land));
    CHECK(!CompanionReady(Guest,Land,Live.Land));
    Guest.ClientReady=true;
    CHECK(CompanionReady(Guest,Land,Live.Land));
    auto Wrong=Guest;
    Wrong.World=2;
    CHECK(!CompanionReady(Wrong,Land,Live.Land));
    Wrong=Guest; Wrong.Server=false;
    CHECK(!CompanionReady(Wrong,Land,Live.Land));
    Land.Ready=false;
    CHECK(!CompanionReady(Guest,Land,Live.Land));
    Land.Ready=true;

    Visit Remote(10,7);
    Grant G{91,7,4,500,true,true,true};
    Link L{10,1,7};
    using A=Admission;
    auto Start=[&] {CHECK(Remote.Begin(L,Live,G,11,20)==A::Waiting);};
    auto Finish=[&](Descriptor Seen,Key Now=12) {return Remote.Finish(L,Seen,Live,G,Now,true);};
    bool Paired=false;
    int Releases=0;
    auto Release=[&](Link Who)
    {
        CHECK(Who==L && !Remote.Allows(Who,Live,G,Right::Visit));
        Paired=false;
        ++Releases;
    };
    Start();
    CHECK(Remote.Finish(L,Live,Live,G,12,false)==A::Waiting);
    CHECK(!Remote.Allows(L,Live,G,Right::Visit));
    CHECK(Finish(Live)==A::Ready);
    CHECK(Remote.Allows(L,Live,G,Right::Supply,500));
    CHECK(!Remote.Allows(L,Live,G,Right::Supply,501));
    CHECK(!Remote.Allows(L,Live,G,Right::Fit,500));
    CHECK(Remote.Begin({10,2,7},Live,G,12,20)==A::Busy);
    Paired=true;
    auto First=L;
    CHECK(Remote.End(L,Release) && !Paired);
    CHECK(!Remote.End(L,Release) && Remote.Begin(L,Live,G,12,20)==A::Stale);
    ++L.Serial; Start();
    CHECK(Remote.End(L,Release) && Finish(Live)==A::Stale);
    ++L.Serial; Start();
    auto Bad=Live; ++Bad.Content;
    CHECK(Finish(Bad)==A::Content && Finish(Live)==A::Stale);
    ++L.Serial; Start(); G.Enter=false;
    CHECK(Finish(Live)==A::Denied);
    ++L.Serial; CHECK(Remote.Begin(L,Live,G,12,20)==A::Denied);
    G.Enter=true;
    ++L.Serial; Start(); CHECK(Finish(Live,20)==A::Expired);
    ++L.Serial; Start(); Bad=Live; ++Bad.Land.Terrain; CHECK(Finish(Bad)==A::IslandMismatch);
    ++L.Serial; Start(); Bad=Live; ++Bad.Rules; CHECK(Finish(Bad)==A::Rules);
    ++L.Serial; Start(); Bad=Live; ++Bad.Protocol; CHECK(Finish(Bad)==A::Protocol);
    ++L.Serial; Start(); Bad=Live; ++Bad.Generation;
    CHECK(Remote.Finish(L,Live,Bad,G,12,true)==A::Refresh);
    ++L.Serial; Start();
    CHECK(!Remote.End(First,Release) && Finish(Live)==A::Ready && !Paired);
    CHECK(!Remote.Allows(First,Live,G,Right::Visit));
    G.Observe=false;
    CHECK(!Remote.Allows(L,Live,G,Right::Supply,500) && Remote.Allows(L,Live,G,Right::Visit));
    G.Actor=8;
    CHECK(!Remote.Allows(L,Live,G,Right::Visit));
    CHECK(Remote.End(L,Release) && Releases==3);
    CHECK(CompanionReady(Host,Land,Live.Land));
    std::puts("PASS portable admission, cancel, digest, rights, expiry, superseded link, clean local return");
}
