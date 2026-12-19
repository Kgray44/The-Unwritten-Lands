// Compile with Biosphere's Pilot and RegionalFixture, Core's retained T3
// and the Arbor headers. No UE launch or simulated renderer.
#include "RegionalFixture.h"
#include "Verdant/Arbor/DisplayInputs.h"
#include <algorithm>
#include <cstdio>
#include <memory>
#include <iomanip>
#include <iostream>

namespace Display=Verdant::Arbor::Pilot;

int main(int argc,char** argv)
{
    const bool cove=argc==2 && std::string_view(argv[1])=="13780f7c";
    auto world=cove ? V::GenerateCove({1166,512.,84.}) : V::Generate({1166,512.,84.});
    Trial trial(world);
    if (argc==2)
    {
        auto receipt=trial.Input(0,0);
        receipt.TerrainRevision=cove ? R::EastCove : V::Revision;
        if (world.Digest!=(cove ? 0x13780f7cu : 0xed5ba057u) ||
            (!cove && std::string_view(argv[1])!="ed5ba057") ||
            !Display::OriginMatches(receipt,world)) return 1;
        std::cout<<std::setprecision(17);
        double x,y;
        while (std::cin>>x>>y)
        {
            const double z=trial.Ground(x,y);
            if (!std::isfinite(z)) return 2;
            std::cout<<z<<'\n';
        }
        return std::cin.eof() ? 0 : 3;
    }
    const auto ticket=trial.Input(0,0);
    assert(Display::OriginMatches(ticket,world));
    auto grant=ticket;
    grant.Epoch=grant.Serial=1;
    assert(Display::CurrentGrant(grant,world,ticket.World,ticket.Edits));
    assert(!Display::CurrentGrant(grant,world,ticket.World,ticket.Edits+1));
    assert(!Display::CurrentGrant(grant,world,{1,4,2,10},ticket.Edits));
    ++grant.Serial;
    assert(!Display::CurrentGrant(grant,world,ticket.World,ticket.Edits));
    --grant.Serial;
    ++grant.Epoch;
    assert(!Display::CurrentGrant(grant,world,ticket.World,ticket.Edits));
    world.Producer=R::EastCove;
    assert(!Display::OriginMatches(ticket,world));
    world.Producer=V::Revision;
    auto changed=ticket;
    ++changed.Terrain;
    assert(!Display::OriginMatches(changed,world));
    changed=ticket;
    ++changed.Tile.Field.Seed;
    assert(!Display::OriginMatches(changed,world));
    std::vector<R::Tree> rows;
    auto plan=std::make_unique<R::Plan>();
    int bodies=0;
    for (int tile=0;tile<R::RouteTiles;++tile)
    {
        auto id=R::RouteTile(ticket,tile);
        assert(id);
        plan->Reset();
        auto state=B::Status::Pending;
        for (int n=0;n<22 && state==B::Status::Pending;++n)
            state=plan->Advance(*id,world,trial);
        const auto* t=plan->Resolve(*id,trial);
        assert(state==B::Status::Ready && t);
        for (const auto& p:t->Trees()) rows.push_back(p);
        bodies+=t->Physical;
    }
    std::sort(rows.begin(),rows.end(),[](const auto& a,const auto& b){
        return a.Form==b.Form ? a.Id<b.Id : a.Form<b.Form;
    });
    std::vector<R::PilotGroup> groups;
    for (int i=0;i<int(rows.size());++i)
    {
        if (!i || rows[i].Form!=rows[i-1].Form) groups.push_back({rows[i].Form,i,0});
        groups.back().Count++;
    }
    assert(rows.size()==70 && bodies==57 && groups.size()==6);
    assert(Display::ValidRows(rows,groups,bodies));
    assert(!Display::ValidRows(rows,groups,0));
    assert(!Display::ValidRows({},groups,bodies));
    assert(!Display::ValidRows(rows,{},bodies));
    auto invalid=groups;
    invalid[1].First++;
    assert(!Display::ValidRows(rows,invalid,bodies));
    invalid=groups;
    invalid.back().Count=INT_MAX;
    assert(!Display::ValidRows(rows,invalid,bodies));
    invalid=groups;
    invalid.back().Form=303;
    assert(!Display::ValidRows(rows,invalid,bodies));
    for (int fault=0;fault<10;++fault)
    {
        auto bad=rows;
        auto& first=bad[0];
        if (fault==0) first=bad[1];
        if (fault==1) first.X=144.;
        if (fault==2) first.Y=-48.001;
        if (fault==3) first.Radius*=1.01;
        if (fault==4) first.Height*=.99;
        if (fault==5) first.Scale=NAN;
        if (fault==6) first.Intent=R::Collision::Decorative;
        if (fault==7) first.Score=0.;
        if (fault==8) first.I++;
        if (fault==9) first.Class=R::Age::Ancient;
        assert(!Display::ValidRows(bad,groups,bodies));
    }
    std::printf("PASS %zu groups, %zu original rows, %d physical, %zu decorative, negative controls rejected\n",
        groups.size(),rows.size(),bodies,rows.size()-bodies);
}
