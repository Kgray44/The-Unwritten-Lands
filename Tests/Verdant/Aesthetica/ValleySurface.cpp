// MSVC C++20 /I Source/UnwrittenLands/Verdant/Terra at f63cde69.
// Exercise the candidate only. Elevation > 7 m excludes the strand from
// the counts. We make no inference about actual water or placement.
#include <Valley.h>
#include "../../../Source/UnwrittenLands/Verdant/Aesthetica/Watershed.h"
#include <cassert>
#include <cstdio>
#ifdef NDEBUG
#error This test requires assertions
#endif

int main()
{
    using namespace Terra::Valley;
    using Verdant::Aesthetica::Watershed;
    struct Example { Coast::U32 Seed,Digest; };
    for (const Example e : {Example{1166,0xed5ba057u},{31,0x03ce88fau},{109,0x29f974d6u}})
    {
        const auto world=Generate({e.Seed,512.,84.});
        assert(world.Valid() && world.Digest==e.Digest);
        int dry=0,sandstone=0,slate=0,quartz=0,scree=0,fines=0,stone=0,duff=0;
        for (int k=0;k<Count;++k)
        {
            const auto s=world.At(X(k),Y(k));
            assert(s && s->TalusM>=0. && s->TalusM<=s->SedimentM);
            const auto m=Watershed(*s);
            for (float v:{m.Hardness,m.Bedrock,m.Moisture,m.Deposit})
                assert(v>=0.f && v<=1.f);
            assert(m.Hardness==world.Nodes[k].Hardness && m.Bedrock==world.Nodes[k].Bedrock &&
                   m.Moisture==world.Nodes[k].Moisture && m.Deposit>0.f);
            if (s->ElevationM<=7.) continue;
            ++dry;
            if (m.Hardness<.45f) ++sandstone;
            else if (m.Hardness<.72f) ++slate;
            else ++quartz;
            if (m.Deposit>.52f) ++scree;
            if (m.Deposit<.48f) ++fines;
            if (m.Bedrock>.55f && s->NormalZ<.9) ++stone;
            if (m.Moisture>.32f && m.Bedrock<.24f) ++duff;
        }
        // At shared 12 m edges, independently blend the end points of the
        // canonical segment. The nonlinear balance must be computed AFTER
        // interpolating the two thicknesses at the final 1 m position.
        for (int edge=-504;edge<=504;edge+=12)
        for (int a=-Half;a<=Half;++a)
        for (bool vertical:{false,true})
        {
            const int line=(edge+Half)/Step, i=std::min(Width-2,(a+Half)/Step);
            const int k=vertical?Index(line,i):Index(i,line);
            const double t=(a+Half-i*Step)/double(Step);
            auto blend=[&](float Node::*field)
            {
                return (1.-t)*(world.Nodes[k].*field)+t*(world.Nodes[k+(vertical?Width:1)].*field);
            };
            Site expected{};
            expected.Hardness=blend(&Node::Hardness);
            expected.Moisture=blend(&Node::Moisture);
            expected.Bedrock=blend(&Node::Bedrock);
            expected.SedimentM=blend(&Node::SedimentM);
            expected.TalusM=blend(&Node::TalusM);
            const auto l=Watershed(expected);
            const auto r=Watershed(world.At(vertical?edge:a,vertical?a:edge).value());
            assert(l.Hardness==r.Hardness && l.Bedrock==r.Bedrock &&
                   l.Moisture==r.Moisture && l.Deposit==r.Deposit);
        }
        std::printf("%08x high=%d sandstone/slate/quartz=%d/%d/%d talus/fines=%d/%d rock/duff=%d/%d\n",
                    world.Digest,dry,sandstone,slate,quartz,scree,fines,stone,duff);
        assert(scree && fines && stone && duff && sandstone && slate && quartz);
    }
}
