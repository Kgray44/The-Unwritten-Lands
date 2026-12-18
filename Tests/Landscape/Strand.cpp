#include "Strand.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <cstdlib>
#include <vector>

static void Survey(const Coast::Field& f)
{
    const double pitch=f.Radius/128.;
    std::vector<double> z(257*257);
    for (int y=0;y<=256;++y)
    for (int x=0;x<=256;++x)
        z[x+y*257]=Coast::TerrainHeight(f,7,(x-128)*pitch,(y-128)*pitch);
    unsigned hash=Coast::Scramble(f.Seed^7u);
    for (double h:z)
        hash=Coast::Scramble(hash^unsigned(int(std::lround(h*100.))));
    int calls=0;
    auto bed=[&](double x,double y)
    {
        ++calls;
        x=x/pitch+128.; y=y/pitch+128.;
        if (!(x>=0 && y>=0 && x<256 && y<256)) return -100.;
        const int k=int(x)+int(y)*257;
        const double u=x-int(x),v=y-int(y);
        return u+v<=1. ? z[k]*(1.-u-v)+z[k+1]*u+z[k+257]*v :
            z[k+258]*(u+v-1.)+z[k+1]*(1.-v)+z[k+257]*(1.-u);
    };
    int wood=0,stones=0,near=0,pairs=0,flank=0;
    int forms[2][4]{};
    double spacing=100.;
    std::vector<Mosaic::Deposit> collected;
    std::array<std::array<Mosaic::Deposit,4>,384> sampled{};
    for (int i=0;i<384;++i)
    {
        const auto group=Mosaic::Drift(f,i,bed);
        sampled[i]=group;
        bool wrack=false,shale=false;
        unsigned fan=0;
        for (const auto& p:group)
        {
            if (!p.Scale) continue;
            const int slot=int(&p-group.data());
            const auto form=Mosaic::Form(f.Seed,i,slot);
            assert(form==Mosaic::Form(f.Seed,i,slot));
            assert(form.LongScale>=.62 && form.LongScale<=1. && form.WideScale>=.72 && form.WideScale<=1.);
            assert(form.Variant>=0 && form.Variant<4 && !(fan&(1u<<form.Variant)));
            fan|=1u<<form.Variant;
            ++forms[int(p.Wood)][form.Variant];
            assert(p.Scale>=.61 && p.Scale<=1.26);
            assert(Coast::PathCover(p.X,p.Y)>=.87);
            assert(p.Z>.12 && p.Z<1.76);
            if (p.Wood)
            {
                assert(!wrack && p.Z>=.56 && Coast::LandformAt(f,p.X,p.Y,p.Z).Sand>=.51);
                ++wood; wrack=true;
            }
            else
            {
                assert(p.Z<=1.13);
                ++stones;
                shale=true;
                if (p.X>0. && std::abs(p.Y)<6.) ++flank;
                for (const auto& q:collected)
                    spacing=std::min(spacing,std::hypot(p.X-q.X,p.Y-q.Y));
                collected.push_back(p);
            }
            if (p.X>0. && std::abs(p.Y)<14.) ++near;
        }
        if (wrack && shale) ++pairs;
    }
    std::printf("pebble clusters near approach=%d min separation=%.3f m\n",flank,spacing);
    assert(spacing>.54);
    if (hash==0x84a44bd3u)
    {
        assert(flank>=2);
        for (const auto& row:forms)
        {
            for (auto n:row) assert(n>0);
            std::printf("Windward forms before exclusions %d %d %d %d\n",row[0],row[1],row[2],row[3]);
        }
    }
    assert(wood>0 && wood<=384 && stones>0 && stones<=1152 && calls<=135000);
    std::printf("grid=%08x radius=%.0f wood=%d shingle=%d near=%d pairs=%d queries=%d\n",
        hash,f.Radius,wood,stones,near,pairs,calls);
    for (int k=0;k<384;++k)
    {
        const int i=(k*149)%384;
        assert(Mosaic::Drift(f,i,bed)==sampled[i]);
    }
}

int main(int argc,char** argv)
{
    if (argc==2)
    {
        Survey(Coast::Field{unsigned(std::strtoul(argv[1],nullptr,10)),512.,84.});
        return 0;
    }
    Coast::Field f{31u,512.,84.};
    const auto plane=[](double x,double){return 1.-.09*(x-100.);};
    const auto step=[](double x,double y){return 1.-.09*(x-100.)+(y>10.46 ? .09 : 0.);};
    const auto invalid=[](double,double){return std::numeric_limits<double>::quiet_NaN();};
    assert(Mosaic::Rest(f,1,0,100.,10.,true,plane).Scale);
    assert(!Mosaic::Rest(f,1,0,100.,10.,true,step).Scale);
    assert(!Mosaic::Rest(f,1,0,100.,10.,true,invalid).Scale);
    assert(!Mosaic::Rest(f,1,0,100.,.1,true,plane).Scale);
    for (const auto& site:Mosaic::Drift(f,1,invalid)) assert(!site.Scale);
    for (const auto& site:Mosaic::Drift(f,384,plane)) assert(!site.Scale);
    for (const auto& field:{f,Coast::Field{451u,512.,84.},Coast::Field{992u,256.,65.},
            Coast::Field{1901u,1024.,110.},Coast::Field{71u,512.,84.}})
        Survey(field);
}
