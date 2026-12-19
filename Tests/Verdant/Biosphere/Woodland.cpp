#include "WoodlandFixture.h"

static void Check(W::World w)
{
    WoodlandFixture s(w);
    const auto bodies=std::count_if(s.Parents.begin(),s.Parents.end(),[](const auto& p){
        return Art::Find(p.Form)->Intent==Art::Collision::ExistingProxy;
    });
    std::printf("world=%08x trees=%zu bodies=%d ids=%016llx rocks=%d shingle=%d\n",
        w.Digest,s.Parents.size(),int(bodies),s.Identity,s.Boulders,int(s.Stones.size())-s.Boulders);
    if (w.Producer==V::Drumlins::Producer)
    {
        // 117-WildwoodWalkA, including the crown variant in the identity.
        assert(s.Identity==0x6911f098e9386a2bull && s.Parents.size()==1608 && bodies==1541);
    }
    W::Canopy canopy,shuffled,cleared,invalid;
    assert(!canopy.At(w,0.,0.) && cleared.Freeze(w));
    const auto start=Clock::now();
    for (const auto& p:s.Parents) assert(canopy.Add(p));
    assert(canopy.Freeze(w));
    const double prep=Milliseconds(start);
    assert(!canopy.Add(s.Parents[0]) && !canopy.Freeze(w));
    std::shuffle(s.Parents.begin(),s.Parents.end(),std::mt19937(32));
    for (const auto& p:s.Parents) assert(shuffled.Add(p));
    assert(shuffled.Freeze(w));
    assert(invalid.Add(s.Parents[0]) && invalid.Add(s.Parents[0]) && !invalid.Freeze(w));
    assert(!invalid.At(w,2.,2.) && !canopy.At(w,512.01,0.) && !canopy.At(w,0.,NAN));
    W::Canopy moved;
    auto bad=s.Parents[0];
    bad.Y+=.02;
    assert(moved.Add(bad) && !moved.Freeze(w));
    ++w.Digest;
    assert(!canopy.At(w,0.,0.));
    --w.Digest;
    ++w.Producer;
    assert(!canopy.At(w,0.,0.));
    --w.Producer;
    constexpr int n=W::TextureSide;
    std::vector<std::array<std::uint8_t,4>> pixels(n*n);
    std::array<double,n> elapsed{};
    const auto raster=Clock::now();
    for (int j=0;j<n;++j)
    {
        const auto row=Clock::now();
        for (int i=0;i<n;++i)
        {
            const auto f=canopy.At(w,2.*i-512.,2.*j-512.);
            assert(f);
            pixels[j*n+i]=W::Channels(*f);
        }
        elapsed[j]=Milliseconds(row);
    }
    const double ms=Milliseconds(raster);
    std::sort(elapsed.begin(),elapsed.end());
    std::uint64_t hash=14695981039346656037ull;
    int shaded=0,open=0,conifer=0,leaf=0,damp=0,exposed=0;
    double darkMoss=0.,lightMoss=0.;
    for (int k=n*n-1;k>=0;--k)
    {
        const double x=2.*(k%n)-512.,y=2.*(k/n)-512.;
        const auto f=shuffled.At(w,x,y);
        assert(f && *f==*canopy.At(w,x,y) && W::Channels(*f)==pixels[k]);
        for (const auto byte:pixels[k]) hash=(hash^byte)*1099511628211ull;
        for (double v:{f->Shade,f->Needles,f->Leaves,f->Moss,f->Duff,f->Disturbance,
                       f->Maple,f->Birch,f->Breakage,f->Regrowth,f->Sun,f->Drainage,f->Lichen})
            assert(v>=0. && v<=1.);
        const auto p=w.At(x,y);
        if (p->ElevationM<2.5) continue;
        if (f->Needles+f->Leaves>0.)
        {
            const auto bare=cleared.At(w,x,y);
            assert(bare && bare->Needles+bare->Leaves+bare->Shade==0.);
        }
        conifer+=f->Needles>.15;
        leaf+=f->Leaves>.15;
        if (f->Shade>.45)
        {
            ++shaded;
            if (p->Moisture>.35){++damp;darkMoss+=f->Moss;}
        }
        if (f->Shade<.05)
        {
            ++open;
            if (p->Moisture>.35){++exposed;lightMoss+=f->Moss;}
        }
    }
    assert(shaded>0 && open>0 && conifer>0 && leaf>0 && damp && exposed && darkMoss/damp>lightMoss/exposed);
    std::printf("rgba=%016llx shaded=%d open=%d needles=%d leaves=%d wet_moss=%.4f/%.4f "
                "prep=%.3fms raster=%.3fms row_p95=%.3fms peak=%.3fms bytes=%zu+%zu\n",
        hash,shaded,open,conifer,leaf,darkMoss/damp,lightMoss/exposed,
        prep,ms,elapsed[n*95/100],elapsed.back(),canopy.Bytes(),pixels.size()*4);
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const Coast::Field f{204,512.,84.};
    Check(V::Drumlins::Generate(f));
    Check(V::Crags::Generate(f));
}
