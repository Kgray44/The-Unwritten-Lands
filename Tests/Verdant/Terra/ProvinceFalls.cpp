#include "ProvinceWater.h"
#include <chrono>
#include <cstdlib>

int main(int argc,char** argv)
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    namespace P=Terra::Province;
    using Clock=std::chrono::steady_clock;
    const unsigned seed=argc>1?unsigned(std::strtoul(argv[1],nullptr,10)):204u;
    const auto map=Verdant::Province::Make(seed);
    const auto start=Clock::now();
    const auto g=P::Ground::BuildFalls(seed,map);
    const double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
    std::printf("falls seed=%u layout=%016llx terrain=%016llx bake_ms=%.3f\n",
        seed,static_cast<unsigned long long>(map.Signature()),static_cast<unsigned long long>(g.Digest()),ms);
    if (!g.Valid()) return 2;
    const auto& cost=g.Stats();
    const auto safe=g.Footprint(map.Start.X,map.Start.Y,8.);
    assert(safe && safe->MaxGrade<=.25 && safe->ElevationM-safe->DropM>=2.);
    assert(cost.FluvialM3>0. && cost.TalusM3>0. && cost.SeaOutletM2+cost.RiverM2==cost.LandM2);
    std::printf("resident=%llu routing=%llu fluvial/talus/fill m3=%.3f/%.3f/%.3f start max grade %.5f\n",
        static_cast<unsigned long long>(cost.ResidentBytes),static_cast<unsigned long long>(cost.RoutingBytes),
        cost.FluvialM3,cost.TalusM3,cost.FillM3,safe->MaxGrade);
    for (int r:{0,1,2}) assert(g.Headwater(r) && g.Drop(r));
    P::Proof::Water(g,map);
}
