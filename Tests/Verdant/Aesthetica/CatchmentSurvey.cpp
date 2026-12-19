// Compile against Core's source root. Output is the uncarved Wildwood
// control lattice for CatchmentScale.py, never a save or a placement map.
#include <Verdant/Terra/Drumlins.h>
#if defined(VERDANT_CUESTA_SURVEY)
#include <Verdant/Terra/Cuesta.h>
#elif defined(VERDANT_ARETES_SURVEY)
#include <Verdant/Terra/Aretes.h>
#elif defined(VERDANT_STORM_SURVEY)
#include <Verdant/Terra/Storm.h>
#elif defined(VERDANT_TILL_SURVEY)
#include <Verdant/Terra/Till.h>
#elif defined(VERDANT_CORRIES_SURVEY)
#include <Verdant/Terra/Corries.h>
#endif
#include <Verdant/Wildwood.h>
#include "../../../Source/UnwrittenLands/Verdant/Aesthetica/Catchment.h"
#include "../../../Source/UnwrittenLands/Verdant/Aesthetica/Watershed.h"
#include <chrono>
#include <cstdio>
#include <limits>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

struct Point
{
    double X,Y;
    bool operator==(const Point&) const=default;
};

struct Points : std::vector<Point>
{
    int Num() const { return static_cast<int>(size()); }
    void Reserve(int N) { reserve(N); }
    void Reset() { clear(); }
    void Emplace(double A, double B) { push_back({A,B}); }
};

int main()
{
    using namespace Terra::Valley;
    using namespace Verdant::Aesthetica;
    using Verdant::Wildwood::Habitat;
#if defined(VERDANT_CUESTA_SURVEY)
    const auto W=Cuesta::Generate({204,512.,84.});
    if (!W.Valid() || W.Producer!=0x54530119u || W.Digest!=0x974c7610u) return 1;
#elif defined(VERDANT_ARETES_SURVEY)
    const auto W=Aretes::Generate({204,512.,84.});
    if (!W.Valid() || W.Producer!=0x54530116u || W.Digest!=0xcdc194a5u) return 1;
#elif defined(VERDANT_STORM_SURVEY)
    Storm::Survey Layers;
    const auto W=Storm::Generate({204,512.,84.},&Layers);
    if (!W.Valid() || W.Producer!=0x5453010eu || W.Digest!=0x4a250c54u || Layers.Laid.size()!=Count) return 1;
#elif defined(VERDANT_TILL_SURVEY)
    const auto W=Till::Generate({204,512.,84.});
    if (!W.Valid() || W.Producer!=0x5453010bu || W.Digest!=0x9d70615fu) return 1;
#elif defined(VERDANT_CORRIES_SURVEY)
    const auto W=Corries::Generate({232,512.,84.});
    if (!W.Valid() || W.Producer!=0x54530110u || W.Digest!=0x996ef6ceu) return 1;
#else
    const auto W=Drumlins::Generate({204,512.,84.});
    if (!W.Valid() || W.Producer!=0x54530107u || W.Digest!=0x845b1ddbu) return 1;
#endif
    Points grid,uv;
    for (int k=0;k<Count;++k) grid.Emplace(X(k)*100.,Y(k)*100.);
    const auto start=std::chrono::steady_clock::now();
    if (!FillCatchment(W,grid,uv,Habitat) || uv.Num()!=Count) return 2;
    std::fprintf(stderr,"UV0 %d vertices %.3f ms %zu bytes\n",Count,
        std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count(),
        uv.size()*sizeof(Point));

    Points cut,extra;
    if (FillCatchment(W,cut,extra,Habitat)) return 3;
    cut.Emplace(-3427.25,339.5);
    cut.Emplace(8801.5,-578.75);
    cut.push_back(cut[0]);
    if (FillCatchment(World{},cut,extra,Habitat) || !FillCatchment(W,cut,extra,Habitat) ||
        extra.Num()!=3 || extra[0]!=extra[2] || FillCatchment(W,cut,uv,Habitat) || uv.Num()!=Count) return 4;
    extra.Reset();
    if (FillCatchment(W,cut,extra,[](auto&&...) {return Coast::Habitat{
            std::numeric_limits<double>::quiet_NaN(),0.,0.,0.};}) || extra.Num()) return 5;
    for (double bad : {51201.,std::numeric_limits<double>::infinity()})
    {
        cut.Emplace(bad,0.);
        if (FillCatchment(W,cut,extra,Habitat) || extra.Num()) return 6;
        cut.pop_back();
    }
#ifdef _WIN32
    if (_setmode(_fileno(stdout),_O_BINARY)==-1) return 7;
#endif
    for (int k=0;k<Count;++k)
    {
        const double x=X(k),y=Y(k),z=.01*W.HeightCm(k);
        const auto s=W.At(x,y);
        const auto m=W.MaterialAt(x,y);
        if (!s || !m) return 8;
        const auto h=Habitat(W.Field,x,y,s->ElevationM,std::tan(s->SlopeRad),s->Moisture);
        if (uv[k]!=Point{h.Woods,h.Meadow}) return 9;
        const auto v=Watershed(*m);
        double nz=1.,sand=0.,delta=0.,red=0.;
        if (z>0. && std::abs(x)<Half && std::abs(y)<Half)
        {
            const double dx=.00125*(W.HeightCm(k+1)-W.HeightCm(k-1));
            const double dy=.00125*(W.HeightCm(k+Width)-W.HeightCm(k-Width));
            nz=1./std::sqrt(1.+dx*dx+dy*dy);
            const auto shore=Coast::LandformAt(W.Field,x,y,z);
            const double rock=std::max(Coast::Ramp(.06,.23,1.-nz),shore.Rock);
            const double moisture=W.Field.Noise(x,y,52.,12)*.5+.5;
            const auto pack=[](double a){return std::round(255.*a)/255.;};
            const auto color=[&](double beach,double dry,double wet,double stone)
            {
                const double grass=dry+(wet-dry)*moisture;
                const double land=beach+(grass-beach)*Coast::Ramp(1.,4.,z);
                return pack(land+(stone-land)*rock);
            };
            delta=color(.29,.185,.106,.115)-color(.165,.066,.038,.1);
            red=color(.39,.22,.044,.13);
            sand=pack(shore.Sand*(1.-rock));
        }
        const float row[]={float(z),float(s->ChannelM),v.Hardness,v.Bedrock,v.Moisture,v.Deposit,
                           float(nz),float(sand),float(delta),float(uv[k].X),float(uv[k].Y),float(red)};
        if (std::fwrite(row,sizeof(row),1,stdout)!=1) return 10;
#if defined(VERDANT_STORM_SURVEY)
        // Independent measured targets. The material still consumes only
        // existing fields, with no access to the survey or its ordinal.
        const auto& bed=Layers.Laid[k];
        const float cm[]={float(bed.Cobble),float(bed.Shingle),float(bed.Sand)};
        if (std::fwrite(cm,sizeof(cm),1,stdout)!=1) return 11;
#endif
    }
    return std::fflush(stdout)!=0;
}
