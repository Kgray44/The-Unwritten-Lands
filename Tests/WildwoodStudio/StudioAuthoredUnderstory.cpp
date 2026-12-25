#include "WildwoodStudio/AuthoredUnderstory.h"
#include <cassert>
using namespace WildwoodStudio::Art::AuthoredUnderstory;
int main(){
    const Source rowan{true,true,true,true,2.76,2.05,.05}, fern{true,true,true,true,.9,1.5,.12}, empty{};
    const Site gap{.5,.5,.55,.17,.05,8.,.72,.8,1.0,true,false};
    const Site shady{.56,.19,.68,.13,.1,4.,.4,.7,1.0,true,false};
    for(auto proposed:{ExistingNiche::Regeneration,ExistingNiche::FernColony,ExistingNiche::Other})
      for(std::uint64_t i=0;i<2000;++i)assert(Select(proposed,gap,empty,empty,i)==Candidate::Original);
    unsigned saplings=0,colonies=0;
    for(std::uint64_t i=0;i<10000;++i){
      const auto a=Select(ExistingNiche::Regeneration,gap,rowan,fern,i);
      const auto b=Select(ExistingNiche::FernColony,shady,rowan,fern,i);
      assert(a==Select(ExistingNiche::Regeneration,gap,rowan,fern,i));
      assert(a!=Candidate::BrackenFrondColony&&b!=Candidate::RowanSapling);
      saplings+=a==Candidate::RowanSapling;colonies+=b==Candidate::BrackenFrondColony;
      Site wet=gap;wet.wet=true;assert(Select(ExistingNiche::Regeneration,wet,rowan,fern,i)==Candidate::Original);
      Site blocked=shady;blocked.clearanceM=.01;assert(Select(ExistingNiche::FernColony,blocked,rowan,fern,i)==Candidate::Original);
      Site open=shady;open.canopy=0.;open.exposure=1.;assert(Select(ExistingNiche::FernColony,open,rowan,fern,i)==Candidate::Original);
    }
    assert(saplings>1000&&saplings<9000&&colonies>1000&&colonies<9000);
}
