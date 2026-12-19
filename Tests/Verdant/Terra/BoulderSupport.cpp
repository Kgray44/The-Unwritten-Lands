#include "../../../Source/UnwrittenLands/Verdant/Terra/BoulderSupport.h"
#include "../../../Source/UnwrittenLands/Verdant/Terra/Valley.h"
#include "../../../Source/UnwrittenLands/CoastDischarge.h"
#include <cassert>
#include <cstdio>
#include <chrono>
#ifdef NDEBUG
#error Keep assertions enabled
#endif

namespace V=Terra::Valley;
using Clock=std::chrono::steady_clock;

static void Limits()
{
    Coast::StoneSite s{3.,3.,0.,1.,0.,0.,1.,1.};
    auto flat=[](int){return 0.;};
    assert(V::BoulderSupported(8,s,flat));
    auto steep=[](int i){return V::X(i)==4 && V::Y(i)==4?220.:0.;};
    s.GroundCm=110.;
    assert(!V::BoulderSupported(8,s,steep)); // far triangle, near half is flat
    assert(!V::BoulderSupported(8,s,flat)); // stale
    s.X=1.97; s.Y=1.97; s.GroundCm=0.;
    auto rim=[](int i){return V::X(i)==4 && V::Y(i)==4?-960.:0.;};
    assert(!V::BoulderSupported(8,s,rim)); // flat centre, unsupported lip
    assert(!V::BoulderSupported(8,s,[](int){return NAN;}));
    for (int recipe=1;recipe<=7;++recipe)
        assert(V::BoulderSupported(recipe,s,[](int){assert(false);return 0.;}));
}
#include "StreamSeat.inl"

static void Survey(unsigned seed,bool cove)
{
    const Coast::Field f{seed,512.,84.};
    const auto w=cove?V::GenerateCove(f):V::Generate(f);
    assert(w.Valid());
    const auto z=[&](int k){return w.HeightCm(k);};
    Coast::Rill course;
    course.Build(f,w.Course,z,true,true,true);
    course.FocusRapids();
    std::vector<Coast::StoneSite> sites;
    for (int j=-93;j<93;++j)
    for (int i=-93;i<93;++i)
    {
        Coast::StoneSite site;
        if (Coast::BoulderAt(f,i,j,true,z,site)) sites.push_back(site);
    }
    std::vector<double> times;
    std::vector<unsigned char> ok(sites.size());
    for (int run=0;run<13;++run)
    {
        const auto begin=Clock::now();
        for (size_t i=0;i<sites.size();++i)
        {
            const size_t k=run%2?sites.size()-1-i:i;
            const bool accepted=V::BoulderSupported(8,sites[k],z);
            if (run) assert(bool(ok[k])==accepted);
            ok[k]=accepted;
        }
        times.push_back(std::chrono::duration<double,std::milli>(Clock::now()-begin).count());
    }
    // Real 109-Valley1166A, Valley31A and Valley109A GENESIS_CHANNEL_ROCK
    // receipts. CoveWalkA confirms the same 1166 obstacle after the cut.
    // The other two recuts reuse these against their unchanged creek beds.
    const Coast::ChannelRock obstacle=seed==1166 ?
        Coast::ChannelRock{-41.000477936350,-47.441166782811,.938264733435,-.345918039413,
                           1.318825640280,.900620121611,12.876583133586} :
        seed==31 ?
        Coast::ChannelRock{13.735055751801,-50.220348636715,.843057007359,.537824211376,
                           .371344502558,.228100956815,7.342127542321} :
        Coast::ChannelRock{26.390271464203,-40.922265885876,.613849804067,-.789422838565,
                           1.563186980789,1.368409714007,8.024540416376};
    int kept=0,steep=0,rim=0,face=0,after=0,rocks=0,retained=0;
    for (size_t i=0;i<sites.size();++i)
    {
        auto& s=sites[i];
        const auto a=*w.At(s.X,s.Y);
        const double grade=std::tan(a.SlopeRad);
        const bool cliff=s.X>=44. && s.X<=188. && s.Y>=12. && s.Y<=64.;
        face+=cliff;
        after+=cliff && ok[i];
        if (ok[i]) {assert(grade<=V::Footing::MaxGrade);++kept;}
        else if (grade>V::Footing::MaxGrade) ++steep;
        else ++rim;
        const auto bed=course.Vertex(f,s.X,s.Y,s.GroundCm*.01);
        if (bed.Depth>0. || bed.Gravel>0.)
        {
            assert(std::hypot(s.X-obstacle.X,s.Y-obstacle.Y)<.2);
            assert(std::abs(1.1020941162109375*s.Scale-obstacle.A)<1.e-6);
            assert(std::abs(std::cos(s.Yaw*std::numbers::pi/180.)-obstacle.U)<1.e-6);
            const double seat=Seated(w,course,s);
            std::printf("minimum fitted rim burial %.6f m\n",seat);
            assert(seat>=.015);
            ++rocks;
            retained+=ok[i];
            std::printf("wet %.3f %.3f grade %.4f keep=%d\n",s.X,s.Y,grade,int(ok[i]));
        }
    }
    std::sort(times.begin(),times.end());
    std::printf("%u %08x %zu->%d steep=%d rim=%d cliff=%d->%d wet=%d->%d p50/max=%.4f/%.4f\n",
        seed,w.Digest,sites.size(),kept,steep,rim,face,after,rocks,retained,times[6],times.back());
    assert(kept && steep && rim && face>after && retained==rocks && rocks==1);
    course.Rocks={&obstacle,1};
    Coast::Catchment basin;
    basin.Gather(w.Course,z);
    Coast::Discharge q;
    const auto floor=[&](double x,double y){return w.At(x,y)->ElevationM;};
    q.Build(f,course,floor,true,&w.Course,&basin);
    assert(q.End>0 && q.Rate>0.);
    double error=0.;
    for (int k=0;k<q.End*q.Subdivisions;++k)
    {
        const auto slice=Coast::Discharge::Sample(f,course,floor,
            k/q.Subdivisions,double(k%q.Subdivisions)/q.Subdivisions);
        error=std::max(error,std::abs(slice.Flow(q.Gains[k])*q.VelocityUnit-q.Supply[k]));
    }
    std::printf("obstructed m3/s=%.8f residual=%.9g\n",q.Rate,error);
    assert(error<.0001);
    if (!cove || seed==1166)
    {
        const double observed=cove?.515194:seed==1166?.513463:seed==31?.576176:.379235;
        assert(std::abs(q.Rate-observed)<.000001);
    }
}
int main()
{
    Limits();
    for (bool cove:{false,true}) for(unsigned seed:{1166u,31u,109u}) Survey(seed,cove);
    std::puts("PASS grade, rim, obstacle selection and legacy bypass");
}
