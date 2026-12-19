// Supplemental GROUND camera candidates only. Retain Core's held Grove,
// Margin and original exclusions for the matched walk. Game collision and
// rendered visibility still require validation by the owner of that camera.
#include <CorriesFixture.h>
#include <Verdant/Terra/Drumlins.h>
#include <cmath>

static void Find(const W::World& world)
{
    assert(world.Valid());
    WoodlandFixture site(world);
    W::Canopy canopy;
    for (const auto& p:site.Parents) assert(canopy.Add(p));
    assert(canopy.Freeze(world));
    if (world.Digest==0x845b1ddbu)
        assert(site.Identity==0x6911f098e9386a2bull && canopy.Snapshot()==0xf369b846551a948aull);
    else assert(world.Digest==0x996ef6ceu && site.Identity==0xb87cdc07da1d1bcbull &&
                canopy.Snapshot()==0x620447cf45bbd9c4ull);

    for (bool conifer:{true,false})
    {
        int count=0;
        for (Coast::U32 i=0;i<65536 && count<2;++i)
        {
            const Coast::U32 key=(i*27581u+world.Digest)&65535u;
            const double x=4.*(int(key%256)-128),y=4.*(int(key/256)-128);
            if (std::abs(x)>438. || std::abs(y)>438. || x*x+y*y<140.*140.) continue;
            const auto s=world.At(x,y);
            if (!s || s->ElevationM<7. || s->ChannelM<26. || s->Bedrock>.18) continue;
            const double grade=std::tan(s->SlopeRad);
            if (!(grade>.001 && grade<.20)) continue;
            auto h=Verdant::Wildwood::Habitat(world.Field,x,y,s->ElevationM,grade,s->Moisture);
            if (h.Woods<=.84) continue;
            auto floor=canopy.At(world,x,y);
            if (!floor || (conifer ? floor->Needles : floor->Leaves)<.47 ||
                floor->Disturbance>.22) continue;
            const double q=1.23/std::hypot(s->NormalX,s->NormalY);
            const double ex=x+s->NormalX*q,ey=y+s->NormalY*q;
            if (!site.Clear(x,y,1.1) || !site.Clear(ex,ey,1.1)) continue;
            const auto bed=world.At(ex,ey);
            if (!bed || bed->ElevationM+.84>s->ElevationM+1.68) continue;
            double nearest=1.e6;
            int trees=0;
            for (const auto& tree:site.Parents)
            {
                const double d=std::hypot(ex-tree.X,ey-tree.Y);
                nearest=std::min({nearest,d,std::hypot(x-tree.X,y-tree.Y)});
                trees+=d<=12.;
            }
            if (nearest<1.45 || trees<4) continue;
            std::printf("%08x %s key=%u target=%.2f,%.2f,%.2f eye=%.3f,%.3f,%.3f "
                "near=%.2f trees=%d N/L/M=%.3f/%.3f/%.3f\n",
                world.Digest,conifer ? "spruce" : "broad",key,x,y,s->ElevationM,ex,ey,s->ElevationM+1.68,
                nearest,trees,floor->Needles,floor->Leaves,floor->Moss);
            ++count;
        }
        assert(count==2);
    }
}

int main()
{
    Find(V::Drumlins::Generate({204,512.,84.}));
    Find(V::Corries::Generate({232,512.,84.}));
}
