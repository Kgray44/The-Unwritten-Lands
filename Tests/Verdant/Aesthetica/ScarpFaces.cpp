// Bounded structural replay. Stock scene exclusions, accepted slot order,
// final bank lattice, mask ownership and the 1200 cap remain live checks.
#ifdef SPURS_SCARPS
#include <Verdant/Aesthetica/ScarpPlan.h>
#include <Verdant/Terra/Spurs.h>
#else
#include "../../../Source/UnwrittenLands/Verdant/Aesthetica/ScarpFaces.h"
#endif
#include <Landscape/Scarp.h>
#include <Landscape/ArrivalGrid.h>
#include <Verdant/Terra/Ravines.h>
#ifdef DRUMLINS_SCARPS
#include <Verdant/Terra/Crags.h>
#endif
#include <array>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <limits>
#include <vector>
#ifdef NDEBUG
#error Assertions required
#endif

using namespace Verdant::Aesthetica::Scarps;

int main()
{
    const Mosaic::Parting flat{0.,1.,1.,1.};
    auto plane=[](double,double Y){ return 12.+Y; };
    const auto valid=Select(7,0,0,0.,0.,12.,flat,true,plane);
    assert(valid!=Face::Stock && valid==Shape(7,0,0));
    assert(Select(7,0,0,0.,0.,12.,flat,false,plane)==Face::Stock);
    assert(Select(7,0,0,0.,0.,12.10,flat,true,plane)==Face::Stock);
    assert(Select(7,0,0,0.,0.,11.96,flat,true,plane)==Face::Stock);
    assert(Select(7,0,0,0.,0.,12.,Mosaic::Parting{},true,plane)==Face::Stock);
    assert(Select(7,0,0,0.,0.,12.,flat,true,[](double,double){
        return std::numeric_limits<double>::quiet_NaN(); })==Face::Stock);
    // A lifted floor corner can break contact even with a valid centre.
    assert(Select(7,0,0,0.,0.,12.,flat,true,[](double X,double Y){
        return 12.+Y+(X==4. && Y==0. ? .30 : 0.); })==Face::Stock);

    Display<2> pair;
    pair.Record(0,-.01,0.,12.,flat,Face::Spall);
    pair.Record(1,.01,.01,12.01,flat,Face::Splinters);
    int seen=0;
    auto emit=[&](int k,Face f){assert(k==seen++ && f==Face::Stock);return true;};
    assert(!pair.Partition(2,false,emit) && !pair.Partition(1,true,emit) && !seen);
    assert(pair.Partition(2,true,emit) && seen==2);
    assert(!pair.Partition(2,true,[](int k,Face){return k==0;}));
    pair.Record(2,10.,0.,12.,flat,Face::SlipBed);
    assert(!pair.Partition(2,true,emit));
    Display<2> missing;
    missing.Record(1,0.,0.,12.,flat,Face::Spall);
    assert(!missing.Partition(1,true,emit) && seen==2);

    // Close, coplanar pair with one clear oblique cut. A third neighbour
    // or one unreliable support must put the whole cluster back to stock.
    Display<3> paired;
    paired.Record(0,0.,0.,12.,flat,Face::Spall);
    paired.Record(1,.8,-.5,11.5,flat,Face::Spall);
    assert(paired.Partition(2,true,[](int k,Face f){return f==(k ? Face::SlipBed : Face::Splinters);}));
    paired.Record(2,1.,-.5,11.5,flat,Face::Spall);
    assert(paired.Partition(3,true,[](int,Face f){return f==Face::Stock;}));
    Display<2> original;
    original.Record(0,0.,0.,12.,flat,Face::Stock);
    original.Record(1,.8,-.5,11.5,flat,Face::Spall);
    assert(original.Partition(2,true,[](int,Face f){return f==Face::Stock;}));

    using namespace Terra::Valley;
    struct Trial { Coast::U32 Seed,Digest; int Profile; };
#ifdef SPURS_SCARPS
    constexpr Trial trials[]={{204,0xe5254341,9}};
#elif defined(DRUMLINS_SCARPS)
    constexpr Trial trials[]={{204,0x845b1ddb,7},{204,0x3f4774a5,8}};
#else
    constexpr Trial trials[]={{109,0x0aeba0a3,3},{1166,0x13780f7c,3},{31,0xd18624af,3},
                              {205,0x1d843395,4},{207,0xbf9257ba,4},{222,0x88e632a1,4},
                              {205,0x2d098083,5}};
#endif
    std::fprintf(stderr,"display %zu bytes\n",sizeof(Display<>));
    for (const auto& [seed,digest,profile]:trials)
    {
        const Coast::Field field{seed,512.,84.};
#ifdef SPURS_SCARPS
        const auto w=Spurs::Generate(field);
#elif defined(DRUMLINS_SCARPS)
        const auto w=profile==7 ? Drumlins::Generate(field) : Crags::Generate(field);
#else
        const auto w=profile==5 ? Ravines::Generate(field) :
                     profile==4 ? Uplands::Generate(field) : GenerateCove(field);
#endif
        assert(w.Valid() && w.Digest==digest && w.Producer==0x54530100u+profile);
        const auto ground=[&](double x,double y)
        {
            const auto p=w.At(x,y);
            return p ? p->ElevationM : -100.;
        };
        const auto node=[&](double x,double y)
        {
            return .01*w.HeightCm((int(y)/4+128)*257+int(x)/4+128);
        };
        const Mosaic::ArrivalGrid order{72};
        struct Site { int i,j; double u,v,z; Mosaic::Parting b; Face face; };
        std::vector<Site> sites;
        for (int k=0;k<order.All();++k) for (int pass=0;pass<4;++pass)
        {
            const auto cell=order.Island(k);
            const int i=cell.X*2+pass%2,j=cell.Y*2+pass/2;
            assert(Shape(seed,i,j)!=Shape(seed,i+1,j) && Shape(seed,i,j)!=Shape(seed,i,j+1));
            const double u=(i+Coast::Unit(seed,i,j,985))*(512./144.);
            const double v=(j+Coast::Unit(seed,i,j,986))*(512./144.);
            const auto b=Mosaic::Bedding(field,i,j,u,v,ground);
            if (!b.Width || w.At(u,v)->ChannelM<=26.) continue;
            const double z=ground(u,v);
            const auto face=Select(seed,i,j,u,v,z,b,true,node);
            sites.push_back({i,j,u,v,z,b,face});
        }
        // Overload the test with every dry site even beyond the live cap.
        // Reverse replay must give identical results at every signed cell.
        std::vector<Face> result(sites.size());
        const int size=int(sites.size());
        assert(size>0 && size<=4096);
#ifdef SPURS_SCARPS
        // Apply the submit-time inverse in the adapter to a capped trial list.
        // Dry candidate order only. Native masks remain with the host.
        const int limit=std::min(1200,size);
        Display<> slots;
        for (int k=0;k<limit;++k)
        {
            const auto& s=sites[k];
            const auto& b=s.b;
            const double nz=1./std::hypot(1.,b.RiseX,b.RiseY),nx=-b.RiseX*nz,ny=-b.RiseY*nz;
            const auto pivot=[](double x,double n){return ((100.*x-n*1.2)+n*1.2)*.01;};
            const double x=pivot(s.u,nx),y=pivot(s.v,ny),z=pivot(s.z,nz);
            const int i=int(std::floor(x/(512./144.)+1.e-10)),j=int(std::floor(y/(512./144.)+1.e-10));
            const Mosaic::Parting bed{-nx/nz,-ny/nz,b.Width,b.Height};
            const auto choice=Select(seed,i,j,x,y,z,bed,true,node);
            assert(s.face==choice && i==s.i && j==s.j);
            slots.Record(k,x,y,z,bed,choice);
        }
        assert(!Plan::Build(slots,limit,false) && !Plan::Build(slots,limit-1,true));
        const auto plan=Plan::Build(slots,limit,true);
        assert(plan);
        std::array<int,1200> represented{};
        for (int i=1;i<=3;++i)
        {
            int previous=-1;
            for (auto k:plan->Group(Face(i)))
            {
                assert(k>previous && k<limit && !represented[k] && sites[k].face!=Face::Stock);
                represented[k]=i;
                previous=k;
            }
        }
        for (auto k:plan->Group(Face::Stock)) assert(k<limit && !represented[k]);
        int total=0;
        assert(slots.Partition(limit,true,[&](int k,Face f){
            assert(int(f)==represented[k]);
            if (f!=Face::Stock) ++total;
            return true;
        }));
        assert(total+int(plan->Group(Face::Stock).size())==limit);
        std::fprintf(stderr,"Dry course split %d visible of %d, excluding masks and final cut\n",total,limit);
#endif
        if (profile<7) assert(size>=1200);
        Display<4096> all;
        for (int k=0;k<size;++k)
        {
            const auto& s=sites[k];
            all.Record(k,s.u,s.v,s.z,s.b,s.face);
        }
        int out=0;
        assert(all.Partition(size,true,[&](int k,Face f){assert(k==out++); result[k]=f;return true;}));
        assert(out==size);
        std::array<int,4> counts{};
        Display<4096> reverse;
        int calls=0;
        auto fetch=[&](double x,double y){ ++calls; return node(x,y); };
        const auto start=std::chrono::steady_clock::now();
        for (int k=0;k<size;++k)
        {
            const auto& s=sites[size-1-k];
            const auto face=Select(seed,s.i,s.j,s.u,s.v,s.z,s.b,true,fetch);
            assert(face==s.face);
            reverse.Record(k,s.u,s.v,s.z,s.b,face);
        }
        assert(reverse.Partition(size,true,[&](int k,Face f){
            assert(f==result[size-1-k]);
            ++counts[int(f)];
            return true;
        }));
        const auto elapsed=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start);
        int floorStock=0;
        std::printf("%u %08x %d\n",seed,digest,size);
        for (int k=0;k<Count;++k) std::printf("%d%c",int(w.HeightCm(k)),k%Width==Width-1 ? '\n' : ' ');
        for (int k=0;k<size;++k)
        {
            const auto& s=sites[k];
            floorStock+=s.face==Face::Stock;
            assert(result[k]==Face::Stock || s.face!=Face::Stock);
            std::printf("%d %d %d %d %.12f %.12f %.12f %.12f %.12f %.12f %.12f\n",
                s.i,s.j,int(s.face),int(result[k]),s.u,s.v,s.z,s.b.RiseX,s.b.RiseY,s.b.Width,s.b.Height);
        }
        std::fprintf(stderr,"%u %08x dry %d, floor %d, stock %d, variants %d %d %d, reads %d, %.2f us\n",
                     seed,digest,size,floorStock,counts[0],counts[1],counts[2],counts[3],calls,elapsed.count());
    }
    return std::fflush(stdout)!=0;
}
