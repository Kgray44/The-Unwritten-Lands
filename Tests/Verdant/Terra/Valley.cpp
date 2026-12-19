#include "Survey.h"
#include "../../../Source/UnwrittenLands/CoastDischarge.h"
#include "../../../Source/UnwrittenLands/Verdant/Terra/ValleyTiles.h"
#include <chrono>
#include <cstdio>
#include <numbers>
#include <map>
#include <utility>
#ifdef NDEBUG
#error Keep all valley checks enabled
#endif

namespace V=Terra::Valley;
using Clock=std::chrono::steady_clock;

static void Seams(const V::World& w)
{
    assert(V::Owner(-512.)==-11 && V::Owner(-48.)==-1 && V::Owner(-.001)==-1 &&
        V::Owner(0.)==0 && V::Owner(511.999)==10 && !V::Owner(512.));
    V::PatchKey id{w.Field.Seed,w.Digest,w.Producer,8,0,0,4};
    for (int v=1;v<=7;++v)
    {
        auto stale=id; stale.Version=v;
        assert(!V::Section(w,stale).Valid());
    }
    for (int i=0;i<5;++i)
    {
        auto bad=id;
        if (i==0) ++bad.Producer;
        if (i==1) ++bad.Digest;
        if (i==2) ++bad.Seed;
        if (i==3) bad.X=V::Limit;
        if (i==4) bad.SpacingM=3;
        assert(!V::Section(w,bad).Valid());
    }
    std::map<std::pair<int,int>,V::Vertex> border;
    std::array<std::vector<double>,2> costs;
    size_t peak[2]{};
    long long area=0;
    int pairs=0;
    for (int y=-V::Limit;y<V::Limit;++y)
    for (int x=-V::Limit;x<V::Limit;++x)
    {
        const int fine=(x+y+2*V::Limit)%2;
        id.X=x; id.Y=y; id.SpacingM=fine?1:4;
        auto start=Clock::now();
        const auto m=V::Section(w,id);
        costs[fine].push_back(std::chrono::duration<double,std::milli>(Clock::now()-start).count());
        assert(m.Valid() && m.Key==id);
        peak[fine]=std::max(peak[fine],m.Bytes());
        for (const auto& p:m.Vertices)
        {
            const auto m0=w.MaterialAt(p.Xcm*.01,p.Ycm*.01);
            const auto& s=p.Fields;
            assert(m0 && m0->Hardness==s.Hardness && m0->Bedrock==s.Bedrock &&
                m0->Moisture==s.Moisture && m0->TalusM==s.TalusM && m0->SedimentM==s.SedimentM);
            if (p.Xcm%4800 && p.Ycm%4800) continue;
            auto [it,inserted]=border.emplace(std::make_pair(p.Xcm,p.Ycm),p);
            if (!inserted) {assert(it->second==p); ++pairs;}
        }
        for (size_t i=0;i<m.Faces.size();i+=3)
        {
            const auto& a=m.Vertices.at(m.Faces[i]);
            const auto& b=m.Vertices.at(m.Faces[i+1]);
            const auto& c=m.Vertices.at(m.Faces[i+2]);
            const int cross=(c.Xcm-a.Xcm)*(b.Ycm-a.Ycm)-(b.Xcm-a.Xcm)*(c.Ycm-a.Ycm);
            assert(cross>0);
            area+=cross;
            const auto p=w.At((a.Xcm+b.Xcm+c.Xcm)/300.,(a.Ycm+b.Ycm+c.Ycm)/300.);
            assert(p && std::abs(p->ElevationM-(a.Zcm+b.Zcm+c.Zcm)/300.)<1.e-9);
        }
    }
    assert(area==2LL*102400*102400 && pairs==2*21*1025+21*21);
    std::printf("shared_points=%d ",pairs);
    for (int j:{0,1})
    {
        auto& samples=costs[j];
        std::sort(samples.begin(),samples.end());
        std::printf("%dm n=%zu p50/95/worst_ms=%.4f/%.4f/%.4f peak_B=%zu ",
            j?1:4,samples.size(),samples[120],samples[229],samples.back(),peak[j]);
    }
    std::puts("");
}

static void Flow(const V::World& w,const Coast::Rill& river,const Coast::Discharge& q)
{
    assert(q.End>0 && q.Spring>0. && q.Rate>q.Spring && !q.Supply.empty());
    assert(std::is_sorted(q.Supply.begin(),q.Supply.end()));
    const auto& course=w.Course;
    const auto outlet=course.Points[course.Count-1].Index;
    assert(w.HeightCm(outlet)<=0. && Coast::CreekOutlet(outlet,[&](int k){return w.HeightCm(k);}));
    for (int i=1;i<course.Count;++i)
    {
        const auto& a=course.Points[i-1];
        assert(w.Nodes[a.Index].Receiver==course.Points[i].Index);
        assert(w.At(V::X(a.Index),V::Y(a.Index))->ChannelM==0.);
    }
    const auto bed=[&](double x,double y){return w.At(x,y)->ElevationM;};
    double worst=0.;
    for (int i=0;i<q.End;++i)
    for (int j=0;j<q.Subdivisions;++j)
    {
        const int k=i*q.Subdivisions+j;
        const auto section=Coast::Discharge::Sample(w.Field,river,bed,i,double(j)/q.Subdivisions);
        const double fitted=section.Flow(q.Gains[k])*q.VelocityUnit;
        worst=std::max(worst,std::abs(fitted-q.Supply[k]));
    }
    std::printf("flow_sections=%d max_signed_error=%.9g m3/s\n",q.End*q.Subdivisions,worst);
    assert(worst<.0001);
}

static void Cove(const V::World& w)
{
    const auto control=V::Generate(w.Field);
    assert(control.Producer==V::Revision && w.Producer==V::CoveRevision &&
        w.Digest!=control.Digest && w.Course.Count==control.Course.Count);
    V::PatchKey bad{w.Field.Seed,w.Digest,V::Revision,8,1,1,1};
    assert(!V::Section(w,bad).Valid());
    for (int i=0;i<w.Course.Count;++i)
    {
        const auto& a=control.Course.Points[i];
        const auto& b=w.Course.Points[i];
        assert(a.Index==b.Index && a.Fraction==b.Fraction && a.DistanceM==b.DistanceM);
    }
    int changed=0,removed=0,shore=0,river=0;
    for (int k=0;k<V::Count;++k)
    {
        const int x=V::X(k),y=V::Y(k);
        const auto& a=control.Nodes[k];
        const auto& b=w.Nodes[k];
        const bool protectedSite=x<=-84 || x>=224 || y<=12 || y>=108 ||
            a.Cm<=300 || a.CoastM<=8. || a.ChannelM<=32.;
        if (protectedSite) assert(a.Cm==b.Cm);
        shore+=a.CoastM<=8.;
        river+=a.ChannelM<=32.;
        if (a.Cm==b.Cm) continue;
        ++changed;
        removed=std::max(removed,a.Cm-b.Cm);
    }
    assert(changed>1000 && shore && river && removed>1500);
    std::printf("cove changed=%d cut_cm=%d coast8=%d channel32=%d\n",changed,removed,shore,river);
    // Interior of BOTH halves of each cell seen on the +X walk. The
    // slope is constant inside a face, different across the diagonal.
    for (const auto* world:{&control,&w})
    {
        int steep=0,total=0;
        double peak=0.;
        for (int y=12;y<=76;y+=4)
        for (int x=-20;x<=160;x+=4)
        for (int d:{1,3})
        {
            const double angle=world->At(x+d,y+d)->SlopeRad*180./std::numbers::pi;
            steep+=angle>68.;
            peak=std::max(peak,angle);
            ++total;
        }
        std::printf("producer=%08x %d/%d above 68 deg, max=%.2f\n",world->Producer,steep,total,peak);
        assert(total==1564);
    }
}

int main()
{
    assert(!V::Generate({1166,256.,84.}).Valid() && !V::Generate({1166,512.,NAN}).Valid());
    for (bool cove:{false,true})
    for (unsigned seed:{1166u,31u,109u})
    {
        const Coast::Field field{seed,512.,84.};
        const auto build=cove?V::GenerateCove:V::Generate;
        auto t0=std::chrono::steady_clock::now();
        const auto w=build(field);
        const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();
        std::printf("seed=%u valid=%d gen_ms=%.3f digest=%08x\n",seed,w.Valid(),ms,w.Digest);
        assert(w.Valid() && !w.At(-512.001,0.) && !w.At(0.,NAN));
        assert(!w.MaterialAt(NAN,12.) && !w.MaterialAt(.5,512.01));
        if (cove) Cove(w);
        else assert(w.Digest==(seed==1166?0xed5ba057u:seed==31?0x03ce88fau:0x29f974d6u));
        const auto replay=build(field);
        assert(w.Digest==replay.Digest && w.Nodes==replay.Nodes);
        const auto old=TerraTest::Survey(seed);
        assert(old.Digest==(seed==1166?0x84a44bd3u:seed==31?0x4cd81ce2u:0x9ca87814u));
        assert(w.Digest!=old.Digest);
        assert(std::abs(w.Cost.BalanceErrorM3)<1.e-8 && w.Cost.HydraulicM3>0. && w.Cost.ThermalM3>0.);
        auto cm=[&](int k){return w.HeightCm(k);};
        auto floor=[&](double x,double y){return w.At(x,y)->ElevationM;};
        auto route=Coast::TraceCreek(field,V::DrainageVersion,true,cm);
        Coast::Catchment basin;
        basin.Gather(route,cm);
        Coast::Rill river;
        river.Build(field,route,cm,true,true,true);
        river.FocusRapids();
        Coast::Discharge q;
        q.Build(field,river,floor,true,&route,&basin);
        std::printf("route=%d length=%.3f m river=%d catch=%d area=%.0f m2 rate=%.6f..%.6f end=%d\n",
            route.Count,route.Points[route.Count-1].DistanceM,river.Count,basin.Total,q.AreaM2,q.Spring,q.Rate,q.End);
        Flow(w,river,q);
        assert(w.Nodes[route.Points[route.Count-2].Index].AreaM2==basin.Total*16);
        std::vector<double> z,slope;
        double sediment=0.,talus=0.,lo=1.,hi=0.,maxSlope=0.;
        int dry=0,out=0,bed[3]={},cover[5]={};
        for (int k=0;k<V::Count;++k)
        {
            const auto& n=w.Nodes[k];
            if (n.Cm<=0){out+=n.AreaM2; continue;}
            ++dry;
            ++bed[int(n.Geology)]; ++cover[int(n.Substrate)];
            const auto p=*w.At(V::X(k),V::Y(k));
            assert(n.Receiver>=0 && w.HeightCm(n.Receiver)<n.Cm && n.AreaM2>=16);
            assert(w.Nodes[n.Receiver].AreaM2>=n.AreaM2);
            assert(std::abs(p.ElevationM-.01*n.Cm)<1.e-10);
            for (auto t:{p.Moisture,p.Exposure,p.Bedrock,p.Soil,p.Hardness}) assert(t>=0. && t<=1.);
            assert(p.TalusM<=p.SedimentM+1.e-6 && p.TalusM>=0. && p.ScourM>=0.);
            z.push_back(p.ElevationM);
            slope.push_back(p.SlopeRad*180./std::numbers::pi);
            sediment=std::max(sediment,p.SedimentM); talus=std::max(talus,p.TalusM);
            lo=std::min(lo,p.Moisture); hi=std::max(hi,p.Moisture);
            if (std::abs(V::Y(k))<=4 && V::X(k)>=0) maxSlope=std::max(maxSlope,slope.back());
        }
        assert(out==dry*16 && maxSlope<8. && floor(0.,0.)>8.);
        for (int n:bed) assert(n>0);
        for (int n:cover) assert(n>0);
        std::sort(z.begin(),z.end());std::sort(slope.begin(),slope.end());
        std::printf("dry=%d area=%d seaward=%d peak=%.2f p50=%.2f slope_deg=%.2f/%.2f/%.2f arrival=%.2f\n",
            dry,dry*16,out,z.back(),z[z.size()/2],slope[slope.size()/2],slope[slope.size()*95/100],slope.back(),maxSlope);
        std::printf("bed %d %d %d cover %d %d %d %d %d sed=%.4f talus=%.4f moisture=%.4f..%.4f\n",
            bed[0],bed[1],bed[2],cover[0],cover[1],cover[2],cover[3],cover[4],sediment,talus,lo,hi);
        std::printf("hydraulic=%.3f thermal=%.3f error=%.9g fill=%.2f work=%zu ready=%zu\n",
            w.Cost.HydraulicM3,w.Cost.ThermalM3,w.Cost.BalanceErrorM3,w.FillM3,w.Cost.ScratchBytes,w.Cost.TileBytes);
        Seams(w);
    }
    std::puts("PASS paired worlds, full drainage, fitted flow, original v7 and mixed tile seams");
}
