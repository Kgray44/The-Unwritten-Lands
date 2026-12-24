#include "../../Source/UnwrittenLands/CompassNative/IslandSketch.h"
#include "../../Source/UnwrittenLands/Compass/DomainContracts.h"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace Compass;
using namespace Compass::Creation;
using namespace CompassNative::IslandCreation;
static Draft MakeDraft(IslandRecipe R)
{
    Draft D;D.Name="New island";D.Recipe=R;D.CustomSeed=true;
    D.Rules={{"World.Creation.Seed",std::int64_t(R.Seed)},{"World.Creation.Radius",R.RadiusM},{"World.Creation.Relief",R.ReliefM}};return D;
}
int main()
{
    assert(ParseSeed("-2147483648")==std::numeric_limits<std::int32_t>::min());
    assert(ParseSeed("2147483647")==std::numeric_limits<std::int32_t>::max());
    assert(ParseSeed(" -42 ")==-42&&ParseSeed("+0")==0&&ParseSeed("0")==0);
    for(const char* Bad:{"","+","+-1","--1","2147483648","-2147483649","2.0","1e3","42x","0 0"})assert(!ParseSeed(Bad));
    unsigned Maps=0;
    for(int Version:{1,7})for(int Seed:{0,204,-17,std::numeric_limits<std::int32_t>::min(),std::numeric_limits<std::int32_t>::max()})
    for(int I=0;I<3;++I)
    {
        IslandRecipe R;R.Seed=Seed;R.Version=Version;R=Preset(I,R);assert(Valid(R));
        const auto A=Sample(R),B=Sample(R);assert(A&&B&&A->Signature==B->Signature&&A->HeightCm==B->HeightCm);
        assert(A->LandCells>0&&A->LandCells<Side*Side&&A->HeightCm[(Side*Side)/2]>0&&A->MinCm<0&&A->MaxCm>0);
        const Coast::Field F{std::uint32_t(Seed),R.RadiusM,R.ReliefM};
        // Each visible pixel really samples the actual Coast generator.
        for(int Y=0;Y<Side;++Y)for(int X=0;X<Side;++X)
        {
            const double N=R.RadiusM*(1.-2.*Y/(Side-1)),E=R.RadiusM*(2.*X/(Side-1)-1.);
            assert(A->HeightCm[Y*Side+X]==int(std::round(Coast::TerrainHeight(F,Version,N,E)*100.)));
        }
        ++Maps;
    }
    IslandRecipe R;R.Seed=-17;R.Version=7;
    const auto Base=Sample(R);auto Other=R;Other.ReliefM=85;assert(Sample(Other)->Signature!=Base->Signature);
    Other=R;Other.RadiusM=640;assert(Sample(Other)->Signature!=Base->Signature);
    Other=R;Other.ForestVersion=1;assert(!Sample(Other));Other=R;Other.BankEdition=1;assert(!Sample(Other));
    Other=R;Other.RadiusM=255;assert(!Sample(Other));Other=R;Other.Version=8;assert(!Sample(Other));
    Other=R;Other.ReliefM=84.5;assert(!Sample(Other));
    Registry Reg;assert(!Contracts::RegisterCreation(Reg,{}));assert(Contracts::RegisterCreation(Reg,{"genesis.recipe.edit"}));assert(Reg.Seal());
    bool Authority=true,Fault=false;unsigned Writes=0;std::optional<Created> Disk;
    Owner Actual;
    Actual.Validate=[&](const Draft& D){return Authority&&Valid(D.Recipe)&&D.Rules==MakeDraft(D.Recipe).Rules?Result::Success():Result::Reject("not admitted");};
    Actual.MakePreview=[](std::uint64_t Ticket,const Draft& D)->std::optional<Preview>{
        auto P=Sample(D.Recipe);if(!P)return std::nullopt;
        // Pure tests use a stand-in terrain receipt, not a claimed native digest.
        return Preview{Ticket,D,123,P->Signature,"actual coarse sample; fake durable owner",false};};
    Actual.Create=[&](std::string_view Op,const Draft& D,const Preview& P)->std::optional<Created>{
        ++Writes;Disk=Created{std::string(Op),"new unique identity",D,P.TerrainDigest,P.LayoutDigest,true,true};
        if(Fault)return std::nullopt;return Disk;};
    Actual.Lookup=[&](std::string_view Op)->std::optional<Created>{return Disk&&Disk->Operation==Op?Disk:std::nullopt;};
    Compass::Creation::Session Flow(Reg,Actual,MakeDraft(R));
    assert(!Flow.Create("alpha")&&Writes==0);
    auto Ticket=Flow.BeginPreview();assert(Ticket);auto Stale=Actual.MakePreview(*Ticket,Flow.Pending());assert(Stale);
    auto New=R;New.RadiusM=640;assert(Flow.Edit(MakeDraft(New)));assert(!Flow.Attach(*Stale));
    auto Bad=MakeDraft(New);Bad.Rules["World.Physics.Gravity"]=1.;assert(!Flow.Edit(Bad));
    assert(Flow.PreviewNow());Authority=false;assert(!Flow.Create("alpha")&&Writes==0);Authority=true;
    Fault=true;assert(!Flow.Create("alpha")&&Writes==1&&Disk&&!Flow.Done());
    assert(!Flow.Edit(MakeDraft(R)));assert(!Flow.Create("other")&&Writes==1);
    auto Good=*Disk;Disk->LayoutDigest^=1;assert(!Flow.Create("alpha")&&Writes==1);Disk=Good;
    assert(Flow.Create("alpha")&&Flow.Done()&&Writes==1);
    assert(Flow.Create("alpha")&&Writes==1&&!Flow.Create("other"));
    assert(Maps==30);
    std::printf("Island creation portable PASS: %u actual Coast sketches, %u actual pixel samples; signed bounds, stale preview, authority and idempotent durable-lookup contract\n",Maps,Maps*unsigned(Side*Side));
}
