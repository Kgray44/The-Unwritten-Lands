#include "StockFixture.h"
#include "Verdant/Biosphere/MixedStand.h"
#include <cstdio>
#include <limits>
using namespace Verdant::Biosphere;
int main()
{
    const StockFixture land;
    const Landscape sample{land,land};
    int total=0,eligible=0,selected=0;
    std::vector<StockFixture::Rock> envelopes;
    auto choice=[&](const auto& t){
        return ChooseMaple(land.Field,t.X,t.Y,t.Z,t.Roll,t.SX,t.SY,t.SZ);
    };
    for (const auto& t:land.Trees) selected+=choice(t)!=MapleChoice::Stock;
    assert(selected==2);
    for (const auto& t:land.Trees)
    {
        const double x=t.X,y=t.Y;
        const bool grove=std::hypot(x-23.5,y-.57)<=20.5;
        if (!grove && std::hypot(x+1.,y-66.5)>20.5) continue;
        ++total;
        const auto s=sample.Read(x,y);
        const auto& p=s.Patch;
        const double pad=std::max(t.SX,t.SY);
        if (!s.Valid() || p.Soil<.45 || p.Water<.34 || p.Water>.76 || p.Drainage<.20 ||
            s.Salt>.12 || p.Grade>.20 || std::abs(t.Roll)>3. || t.SZ<.78 ||
            land.BankDistance(x,y)<4.35+pad || land.OnStone(x,y,pad) ||
            (x>0. && std::abs(y)<2.28+pad) || std::hypot(x,y)<5.+pad) continue;
        const double h=land.Ground(x,y);
        double relief=0.;
        for (double d:{.5,1.,pad})
        for (int j=0;j<32;++j)
        {
            const double a=j*6.283185307179586/32.;
            relief=std::max(relief,std::abs(h-land.Ground(x+d*std::cos(a),y+d*std::sin(a))));
        }
        double gap=100.;
        for (const auto& u:land.Trees)
            if (&t!=&u) gap=std::min(gap,std::hypot(u.X-x,u.Y-y)-.25*std::max(u.SX,u.SY));
        if (relief>.20 || gap<pad || std::abs(t.Z+.02*t.SX-h)>.005) continue;
        ++eligible;
        const auto form=choice(t);
        if (form==MapleChoice::Stock) continue;
        const auto& a=MapleAnchors[form==MapleChoice::Vault ? 0 : 1];
        assert(a.I==t.I && a.J==t.J && a.Form==form);
        // Include crown padding and the projection of the tallest tip on roll.
        const double crown=(form==MapleChoice::Vault ? 3.26 : 3.91)+std::hypot(.35,.35);
        const double top=form==MapleChoice::Vault ? 11.95 : 10.15;
        const double radius=crown*pad+top*t.SZ*std::abs(std::sin(t.Roll*.017453292519943295));
        for (const auto& old:envelopes) assert(std::hypot(x-old.X,y-old.Y)>radius+old.R);
        envelopes.push_back({x,y,radius});
        for (double StockFixture::Trunk::*member:{&StockFixture::Trunk::X,&StockFixture::Trunk::Y,
            &StockFixture::Trunk::Z,&StockFixture::Trunk::Roll,&StockFixture::Trunk::SX,
            &StockFixture::Trunk::SY,&StockFixture::Trunk::SZ})
        {
            auto bad=t;
            bad.*member+=.01;
            assert(choice(bad)==MapleChoice::Stock);
            bad.*member=std::numeric_limits<double>::quiet_NaN();
            assert(choice(bad)==MapleChoice::Stock);
        }
        assert(ChooseMaple({31,512.,84.},x,y,t.Z,t.Roll,t.SX,t.SY,t.SZ)==MapleChoice::Stock);
        std::printf("%s %d %d xy=%.4f,%.4f pivot=%.8f roll=%.4f scale=%.4f,%.4f,%.4f soil=%.3f water=%.3f drainage=%.3f grade=%.3f relief=%.3f gap=%.3f\n",
            grove ? "walk" : "woods",t.I,t.J,x,y,t.Z,t.Roll,t.SX,t.SY,t.SZ,p.Soil,p.Water,p.Drainage,p.Grade,relief,gap);
    }
    assert(total==46 && eligible==5 && int(envelopes.size())==selected);
    std::printf("PASS split=%d eligible=%d selected=%d\n",total,eligible,selected);
}
