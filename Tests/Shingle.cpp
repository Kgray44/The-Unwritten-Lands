#include "../Source/UnwrittenLands/CoastShingle.h"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace Coast;

struct Counts
{
    int Total=0, Toe=0, Upper=0, Inner=0;
    double ToeSize=0.,UpperSize=0.;
};

int main()
{
    Field field{1166,512.,84.};
    Rill bed;
    auto sample=[&]()
    {
        std::vector<Shingle> all;
        ScatterShingle(field,bed,[&](Shingle p){
            assert(p.X*p.X+p.Y*p.Y>36. && std::isfinite(p.Heading));
            assert(p.Length>=.047 && p.Length<=.402 && p.Width<=p.Length && p.Height<.19);
            all.push_back(p);
        });
        return all;
    };
    assert(sample().empty());
    bed.Count=200;
    for (int i=0;i<bed.Count;++i)
    {
        bed.Path[i]={20.+i,0.,15.-.05*i,double(i)};
        bed.Width[i]=2.;
        bed.Apron[i]=1.6;
        bed.Stone[i]=.68;
        bed.Turn[i]=.12;
    }
    auto trial=sample(),repeat=sample();
    assert(trial.size()==repeat.size());
    std::array<int,398> bins{};
    int sheltered=0,overlaps=0;
    Counts tally;
    for (size_t i=0;i<trial.size();++i)
    {
        const auto& p=trial[i];
        assert(p.X==repeat[i].X && p.Y==repeat[i].Y && p.Length==repeat[i].Length);
        assert(p.Heading==repeat[i].Heading && p.Width==repeat[i].Width && p.Height==repeat[i].Height);
        assert(p.X>=20. && p.X<219.);
        assert(std::abs(p.Y)>=1.02 && std::abs(p.Y)<4.);
        ++bins[int(p.X-20.)+(p.Y>0. ? 199 : 0)];
        bool behind=false;
        for (size_t j=0;j<trial.size();++j)
        {
            const auto& q=trial[j];
            const double dx=p.X-q.X,dy=p.Y-q.Y;
            if (i>j && dx*dx+dy*dy<.0625*(p.Width+q.Width)*(p.Width+q.Width)) ++overlaps;
            if (p.Length<.124 && q.Length>.19 && dx>=.11 && dx<.46 && std::abs(dy)<.16)
                behind=true;
        }
        if (behind) ++sheltered;
        ++tally.Total;
        if (p.Y>0.) ++tally.Inner;
        if (std::abs(p.Y)<1.9) { ++tally.Toe; tally.ToeSize+=p.Length; }
        if (std::abs(p.Y)>2.65) { ++tally.Upper; tally.UpperSize+=p.Length; }
    }
    assert(tally.Toe>40 && tally.Upper>40 && tally.Inner>.55*tally.Total);
    assert(tally.ToeSize/tally.Toe>1.1*tally.UpperSize/tally.Upper);
    const int empty=int(std::count(bins.begin(),bins.end(),0));
    const int dense=int(std::count_if(bins.begin(),bins.end(),[](int n){return n>=10;}));
    printf("One-metre banks bare=%d dense=%d sheltered=%d overlaps=%d\n",empty,dense,sheltered,overlaps);
    // This constant-width fixture had 18 empty metres, 20 dense metres,
    // 83 sheltered fines and 25 severe centre overlaps before redistribution.
    assert(empty>=25 && dense>=30 && sheltered>150 && overlaps<=2);
    assert(tally.Total>1800 && tally.Total<2100);
    // Turn the same channel through ninety degrees. Placement must follow
    // the channel tangent, including the sheltered side of each cobble.
    for (int i=0;i<bed.Count;++i)
    {
        bed.Path[i].Y=bed.Path[i].X;
        bed.Path[i].X=0.;
    }
    auto rotated=sample();
    assert(rotated.size()==trial.size());
    for (size_t i=0;i<rotated.size();++i)
    {
        assert(std::abs(rotated[i].X+trial[i].Y)<1.e-8);
        assert(std::abs(rotated[i].Y-trial[i].X)<1.e-8);
    }
    bed.Stone.fill(.04);
    assert(sample().size()<trial.size()/3);
    printf("Shingle inner=%d/%d toe=%.1f upper=%.1f cm\n",tally.Inner,tally.Total,
           100.*tally.ToeSize/tally.Toe,100.*tally.UpperSize/tally.Upper);
    for (U32 seed : {1166u,31u,109u,781u,87651u,0u,4294967295u,57u,140u})
    {
        field.Seed=seed;
        auto z=[&](int k){return 100.*TerrainHeight(field,3,(k%257-128)*4.,(k/257-128)*4.);};
        bed.Build(field,TraceCreek(field,3,true,z),z);
        auto bars=sample();
        assert(bars.size()<=size_t(24*std::max(0,bed.Count-1)));
        if (seed==1166u)
        {
            printf("Windward shingle %zu\n",bars.size());
            assert(bars.size()>1000 && bars.size()<1900);
        }
    }
    puts("Shingle PASS");
}
