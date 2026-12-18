#include "Boundary.h"
#include "Probe.h"
#include <cstdio>
#ifdef NDEBUG
#error Field checks require assertions
#endif

namespace
{
using namespace TerraTest;
using namespace Terra;

// Same split as BedAt, with a dry weather snapshot of the joined Rill.
// Real UE queries also include the estuary, tide and live rock fit.
Probe Contact(const Landscape& land,double x,double y)
{
    const auto& river=land.River;
    const double pitch=river.Pitch;
    auto t=Coast::RillFace(x/pitch,y/pitch);
    auto node=[&](int a,int b)
    {
        return river.Vertex(land.Field,a*pitch,b*pitch,land.Ground(a*pitch,b*pitch));
    };
    auto a=node(t.X,t.Y),b=node(t.X+t.Step,t.Y),c=node(t.X,t.Y+t.Step);
    const double z=t.At(a.Bed,b.Bed,c.Bed);
    const double depth=t.At(a.Depth,b.Depth,c.Depth);
    const double nx=(a.Bed-b.Bed)*t.Step,ny=(a.Bed-c.Bed)*t.Step;
    const double len=std::hypot(nx,ny,pitch);
    const auto seed=land.Field.Seed;
    Guid w{1,2,3,seed};
    Probe p{};
    p.RegionKey={w,7,land.Digest,seed,1,512.f,84.f};
    p.Water={w,depth>0.?Probe::Kind::Channel:Probe::Kind::Dry,std::max(0.,depth),z,.37};
    p.LocalM={x,y,z};
    p.GroundNormal={nx/len,ny/len,pitch/len};
    return p;
}

void CheckFields(const Probe& p,const Probe& q)
{
    assert(q.LocalM.X==p.LocalM.X && q.LocalM.Y==p.LocalM.Y && q.LocalM.Z==p.LocalM.Z);
    assert(q.GroundNormal.X==p.GroundNormal.X && q.GroundNormal.Y==p.GroundNormal.Y &&
           q.GroundNormal.Z==p.GroundNormal.Z);
    assert(q.Water.BedM==p.Water.BedM && q.Water.Wetness==p.Water.Wetness);
    assert(q.Drainage.Number>0. && q.Drainage.Source==Probe::Origin::Derived);
    assert(q.SoilMoisture.Number>=0. && q.SoilMoisture.Number<=1. && q.SoilMoisture.Revision==RegionalVersion);
    assert(q.Exposure.Number>=0. && q.Exposure.Number<=1. && q.Exposure.Source==Probe::Origin::ArtisticProxy);
    assert(q.Sediment.Source==Probe::Origin::Missing);
}
}

int main()
{
    for (auto seed:{1166u,31u,109u})
    {
        Landscape land(seed);
        std::array<Tile,4> tiles;
        for (int i=0;i<4;++i)
        {
            auto key=land.Id(i%2-1,i/2-1);
            key.Settings={0.,0.,0.,.68};
            BakeCost cost;
            tiles[i]=RegionalTile(key,land,cost);
            assert(tiles[i].Valid());
        }
        int roots=0,wet=0,seams=0,disagree=0;
        double difference=0.;
        for (int k=2;k<land.River.Count-3;++k)
        {
            const auto& p=land.River.Path[k];
            if (p.Z<1.5) continue;
            const auto& a=land.River.Path[k-1];
            const double dx=p.X-a.X,dy=p.Y-a.Y,len=std::hypot(dx,dy);
            for (int i=-8;i<=8;++i)
            {
                const double x=p.X-.51*i*dy/len,y=p.Y+.51*i*dx/len;
                if (std::abs(x)>126. || std::abs(y)>126.) continue;
                const auto& tile=tiles[int(x>=0.)+2*int(y>=0.)];
                const auto site=Contact(land,x,y);
                auto q=EnrichDrySite(tile,site);
                if (site.Water.Body==Probe::Kind::Channel) { assert(!q); ++wet; continue; }
                assert(q);
                CheckFields(site,*q);
                const double delta=std::abs(*tile.Height(x,y)-q->LocalM.Z);
                difference=std::max(delta,difference);
                disagree+=delta>.01;
                ++roots;
            }
        }
        for (int i=0;i<126;++i)
        for (int axis:{0,1})
        {
            // Deliberately non-dyadic positions on both shared axes.
            auto s=Contact(land,axis?i+.173:0.,axis?0.:i+.173);
            if (s.Water.Body!=Probe::Kind::Dry) continue;
            auto a=EnrichDrySite(tiles[axis?1:2],s),b=EnrichDrySite(tiles[3],s);
            assert(a && b && a->Drainage.Number==b->Drainage.Number &&
                   a->Exposure.Number==b->Exposure.Number &&
                   a->SoilMoisture.Number==b->SoilMoisture.Number);
            ++seams;
        }
        auto& tile=tiles[2];
        auto p=Contact(land,-26.75,49.375);
        auto q=EnrichDrySite(tile,p);
        assert(q && !OriginalSite(tile,p));
        const double expected=.375*tile.At(99,49).Moisture+.25*tile.At(100,49).Moisture+
                              .375*tile.At(99,50).Moisture;
        assert(std::abs(expected-q->SoilMoisture.Number)<1.e-12);
        p.Exposure={.94,Probe::Origin::Derived,12};
        assert(EnrichDrySite(tile,p)->Exposure.Number==.94);
        ++p.RegionKey.AuthoredRevision; assert(!EnrichDrySite(tile,p)); --p.RegionKey.AuthoredRevision;
        p.Water.DepthM=.17; assert(!EnrichDrySite(tile,p)); p.Water.DepthM=0.;
        p.GroundNormal.Z=NAN; assert(!EnrichDrySite(tile,p));
        p=Contact(land,-26.75,49.375);
        tile.Sites[99+49*Side].Moisture=NAN; assert(!EnrichDrySite(tile,p));
        tile.Id.X=2147483647; assert(!EnrichDrySite(tile,p));
        assert(roots && wet && disagree && seams);
        std::printf("PASS seed=%u dry=%d wet_rejected=%d shared=%d height_differences_over_cm=%d "
                    "max_preview_error_m=%.6f\n",seed,roots,wet,seams,disagree,difference);
    }
}
