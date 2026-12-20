// Standalone over Core 8d261bdc, C++20, /I Source/UnwrittenLands.
// ProvinceStoss <seed> <falls|bar|stoss|spur|tide> [chainX chainY]
// Supports the combined tide-stoss and tide-spur modes and a -bar suffix.
// Exactly one requested recipe per invocation. No retry under another identity.
#include "Verdant/Terra/ProvinceTransfer.h"
#include "Verdant/Terra/ProvinceSections.h"
#include "Verdant/ProvinceTile.h"
#include "ProvinceLedger.h"
#include <bit>
#include <charconv>
#include <cstdio>
#include <string>
#include <string_view>

namespace
{
namespace T=Terra::Province;
namespace V=Verdant::Province;
using U64=unsigned long long;

bool Identical(const V::Vertex& a,const V::Vertex& b)
{
    const auto words=[](const V::Vertex& v){
        const auto& m=v.Material;
        return std::bit_cast<std::array<std::uint32_t,10>>(std::array<float,10>{
            v.HeightCm,v.East,v.North,v.Up,m.Woods,m.Meadow,
            m.Site.Hardness,m.Site.Bedrock,m.Site.Moisture,m.Site.Deposit});
    };
    return words(a)==words(b);
}

// One row of north boundaries plus the last east edge. Compare all 65
// samples including the four-way corners. No whole-world mesh retained.
bool Tiles(const T::Ground& g,const V::Chart& c)
{
    using Row=std::array<V::Vertex,V::Edge>;
    std::array<Row,T::Across> prior{};
    Row left{};
    T::Proof::Ledger ledger(g);
    unsigned pairs=0,errors=0,missing=0;
    double errorCm=0.;
    std::array<unsigned,5> bins{};
    int invalid=0;
    for (int v=-V::TileRadius;v<V::TileRadius;++v)
    for (int u=-V::TileRadius;u<V::TileRadius;++u)
    {
        const auto tile=V::MakeTile(c,ledger.Open(u,v),u,v,[]{return true;});
        if (!tile || tile->Nodes.size()!=V::Edge*V::Edge || tile->Ground!=g.Digest())
        {
            ++missing;
            std::printf("MISSING u=%d v=%d\n",u,v);
            continue;
        }
        auto& top=prior[u+V::TileRadius];
        for (int i=0;i<V::Edge;++i)
        {
            if (u> -V::TileRadius) {++pairs;errors+=!Identical(left[i],tile->At(0,i));}
            if (v> -V::TileRadius) {++pairs;errors+=!Identical(top[i],tile->At(i,0));}
            left[i]=tile->At(T::Span,i);
            top[i]=tile->At(i,T::Span);
        }
        const auto& faces=V::Topology();
        if (faces.size()!=6*T::Span*T::Span) return false;
        for (std::size_t i=0;i<faces.size();i+=3)
        {
            const int a=faces[i],b=faces[i+1],d=faces[i+2];
            const int step=(i%6==0)?1:-1;
            const int x=T::Span*u+a%V::Edge,y=T::Span*v+a/V::Edge;
            if (b!=a+step*V::Edge || d!=a+step) return false;
            const auto t=g.Face(x+.25*step,y+.25*step);
            if (!t || t->X!=x || t->Y!=y || t->Step!=step){++invalid;continue;}
            const auto gap=[&](int n,double z){return std::abs(tile->Nodes[n].HeightCm-100.*z);};
            errorCm=std::max({errorCm,gap(a,t->A),gap(b,t->C),gap(d,t->B)});
            if (std::min({t->A,t->B,t->C})<=0.) continue;
            const double grade=std::hypot(t->B-t->A,t->C-t->A);
            ++bins[(grade>.25)+(grade>.5)+(grade>.75)+(grade>1.)];
        }
    }
    std::printf("TILES missing=%u pairs=%u mismatched=%u invalid=%d maxCm=%.8f "
        "aboveSeaGrade25_50_75_100_over=%u,%u,%u,%u,%u\n",
        missing,pairs,errors,invalid,errorCm,bins[0],bins[1],bins[2],bins[3],bins[4]);
    return ledger.Finish() && !missing && !errors && !invalid && errorCm<=.001 &&
        pairs==2*T::Across*(T::Across-1)*V::Edge;
}

// The 1m square enclosing the pawn at one node is inside the four
// incident cells. Cardinal one-metre chords stay in the union of the
// two endpoint cell sets. For the climb, a 1.50m disk encloses that whole set. This
// deliberately overtests steep triangles. No live upper or stand claim.
bool Summit(const T::Ground& g,const V::Chart& c,const V::Peak& p,int index)
{
    const int m=int(std::ceil(p.RadiusM))+64,w=2*m+1;
    const int x0=int(std::round(p.Centre.X))-m,y0=int(std::round(p.Centre.Y))-m;
    const auto walk=[&](bool cap){
        std::vector<int> queue;
        std::vector<int> parent(w*w,-1);
        int exit=-1;
        double low=1000.,reach=0.,centre=0.;
        const auto add=[&](int k,int from){
            const int i=k%w,j=k/w;
            if (!i || !j || i==w-1 || j==w-1 || parent[k]!=-1) return;
            parent[k]=-2;
            if (cap && std::max(std::abs(i-m),std::abs(j-m))>=std::ceil(p.PlateauM+35.)) return;
            const auto s=g.Footprint(x0+i,y0+j,1.50);
            if (!s || s->MinBankM<=0. || s->MinCoastM<=0. || s->ElevationM-s->DropM<=2. ||
                (!cap && s->MaxGrade>.70) || (cap && s->ElevationM<p.HeightM-12.)) return;
            if (cap)
            {
                // Same four-cell summit test as the independent pre-flood panel.
                for (double u:{-.75,-.25,.25,.75})
                for (double v:{-.75,-.25,.25,.75})
                {
                    const auto t=g.Face(x0+i+u,y0+j+v);
                    if (!t || std::hypot(t->B-t->A,t->C-t->A)>.36+1.e-10) return;
                }
            }
            parent[k]=from;
            if (k==from) centre=s->ElevationM;
            queue.push_back(k);
            const auto out=c.Main.back();
            reach=std::max(reach,-((i-m)*out.X+(j-m)*out.Y)/995.);
            if (s->ElevationM<low) {exit=k;low=s->ElevationM;}
        };
        add(m*w+m,m*w+m);
        for (std::size_t i=0;i<queue.size();++i)
        {
            const int k=queue[i];
            add(k-1,k);add(k+1,k);add(k-w,k);add(k+w,k);
        }
        std::printf("SUMMIT peak=%d cap=%d centre=%d,%d connected=%zu low=%d,%d,%.3f upIce=%.2f\n",
            index,int(cap),x0+m,y0+m,queue.size(),exit<0?0:x0+exit%w,exit<0?0:y0+exit/w,
            exit<0?-1.:low,reach);
        if (cap) return !queue.empty();
        if (exit<0) return false;
        // Cardinal one-metre steps from the low endpoint back to the
        // centre. The last leg can be reversed without changing faces.
        if (p.HeightM>=166.)
        {
            std::string path;
            for (int k=exit;parent[k]!=k;k=parent[k])
            {
                const int step=parent[k]-k;
                if (path.size()>=2048 || (std::abs(step)!=1 && std::abs(step)!=w)) return false;
                path.push_back(step==1?'E':step==-1?'W':step==w?'N':'S');
            }
            std::printf("SUMMIT_PATH digest=%016llx origin=%d,%d dz=%.3f metres=%zu toCentre=%s\n",
                U64(g.Digest()),x0+exit%w,y0+exit/w,centre-low,path.size(),path.c_str());
        }
        return centre-low>=32.;
    };
    const bool pad=walk(true),descent=walk(false);
    return pad && descent;
}

bool Discharge(const T::Ground& g)
{
    const auto& stats=g.Stats();
    const auto route=T::Transfer::Route(g,[](int,int i,std::uint32_t local)->std::optional<double>{
        return .000012*local+(i==0?.35:0.);
    });
    const double wanted=.000012*stats.RiverM2+1.05;
    const double got=route?route->Line[0].back().OutM3s:-1.;
    int dry=0,grade=0,parts=0;
    for (int r=0;r<(g.Bar()?4:3);++r)
    {
        const auto line=g.Course(r);
        if (line.size()<2) return false;
        if (r<3 && (!g.Drop(r) || !g.Headwater(r))) return false;
        double lowest=1.e6;
        int at=-1;
        for (int i=1;i<int(line.size());++i)
        {
            const auto& a=line[i-1];
            const auto& b=line[i];
            grade+=int(b.StageM>a.StageM || b.AlongM<=a.AlongM || b.AreaM2<a.AreaM2);
            const auto cut=T::Sections::Trace(g,{a.X,a.Y,a.StageM},{b.X,b.Y,b.StageM});
            if (!cut || !(cut->MinimumM>0.)) ++dry;
            if (cut && cut->MinimumM<lowest) {lowest=cut->MinimumM;at=i-1;}
            if (r==3 && !T::Transfer::Catchment(g,i-1)) ++parts;
        }
        if (r==3 && !T::Transfer::Catchment(g,int(line.size())-1)) ++parts;
        std::printf("CHANNEL r=%d n=%zu minimum=%.6f after=%d area=%u\n",
            r,line.size(),lowest,at,line.back().AreaM2);
    }
    const auto& mouth=g.Estuary();
    const auto axis=g.Course(0);
    const bool ocean=g.Mouth()>g.Junction(2) && g.Mouth()+1<int(axis.size()) &&
        axis[g.Mouth()].StageM==0. && axis.back().StageM==0. && mouth.Revision>0 &&
        mouth.Left.RunM>0. && mouth.Right.RunM>0.;
    std::printf("WATER run=%.3f,%.3f expected=%.9f fixture=%.9f ocean=%d dry=%d "
        "grade=%d parts=%d fluvial=%.3f talus=%.3f fill=%.3f\n",mouth.Left.RunM,
        mouth.Right.RunM,wanted,got,int(ocean),dry,grade,parts,stats.FluvialM3,stats.TalusM3,stats.FillM3);
    return route && std::abs(got-wanted)<1.e-8 && !dry && !grade && !parts && ocean &&
        stats.RiverM2+stats.SeaOutletM2==stats.LandM2 && stats.FluvialM3>0. && stats.TalusM3>0.;
}

bool Chain(const T::Ground& g,int id,int x,int y)
{
    double last=1.e6;
    for (int j=0;j<4096;++j)
    {
        const auto s=g.At(x,y);
        if (!s || !(s->ElevationM<last)) return false;
        last=s->ElevationM;
        const auto next=g.Receiver(x,y);
        const auto end=g.Terminal(x,y);
        const auto dest=next?*next:std::array<int,2>{x,y};
        std::printf("CHAIN,%016llx,%d,%d,%d,%d,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%d,%d,%d,%d\n",
            U64(g.Digest()),id,j,x,y,s->ElevationM,s->SedimentM,s->TalusM,s->NormalX,s->NormalY,
            s->NormalZ,s->Grade,dest[0],dest[1],end?end->Reach:(next?-1:-2),end?end->Index:-1);
        if (!next) return end.has_value() || s->ElevationM<=0.;
        x=dest[0];y=dest[1];
    }
    std::puts("CHAIN_LIMIT");
    return false;
}

template<class TNumber>
bool Parse(std::string_view text,TNumber& n)
{
    const auto end=text.data()+text.size();
    const auto r=std::from_chars(text.data(),end,n);
    return r.ec==std::errc{} && r.ptr==end;
}
}

int main(int argc,char** argv)
{
    std::uint32_t seed=0;
    int x=0,y=0;
    if ((argc!=3 && argc!=5) || !Parse(argv[1],seed) ||
        (argc==5 && (!Parse(argv[3],x) || !Parse(argv[4],y) ||
                    x< -T::Half || x>=T::Half || y< -T::Half || y>T::Half))) return 64;
    const std::string_view mode=argv[2];
    const bool spur=mode=="spur" || mode=="spur-bar" || mode=="tide-spur" || mode=="tide-spur-bar";
    const bool tide=mode=="tide" || mode=="tide-bar" || mode=="tide-stoss" || mode=="tide-stoss-bar" ||
        mode=="tide-spur" || mode=="tide-spur-bar";
    const bool stoss=mode=="stoss" || mode=="stoss-bar" || mode=="tide-stoss" || mode=="tide-stoss-bar";
    const bool bar=mode=="bar" || mode=="stoss-bar" || mode=="tide-bar" || mode=="tide-stoss-bar" ||
        mode=="spur-bar" || mode=="tide-spur-bar";
    if (!tide && !stoss && !bar && !spur && mode!="falls") return 64;
    const auto c=V::Make(seed);
    const auto g=spur?T::Ground::BuildSpur(seed,c,bar,tide):tide?T::Ground::BuildTide(seed,c,bar,stoss):
        stoss?T::Ground::BuildStoss(seed,c,bar):
        bar?T::Ground::BuildBar(seed,c):T::Ground::BuildFalls(seed,c);
    std::printf("STO1 seed=%u mode=%s layout=%016llx ground=%016llx\n",
        seed,argv[2],U64(c.Signature()),U64(g.Digest()));
    if (!g.Valid() || g.Bar().has_value()!=bar) return 2;
    int failures=0;
    if (!Discharge(g)) failures|=4;
    if (argc==5)
    {
        const bool first=Chain(g,0,x,y),second=Chain(g,1,x+1,y);
        if (!first || !second) failures|=8;
    }
    if (!Tiles(g,c)) failures|=16;
    int connected=0;
    for (int i=0;i<int(c.Peaks.size());++i)
    {
        const bool ok=Summit(g,c,c.Peaks[i],i);
        connected+=int(ok);
        if (!ok && c.Peaks[i].HeightM>=166.) failures|=32;
    }
    const auto start=g.Footprint(c.Start.X,c.Start.Y,8.);
    if (!start || start->MaxGrade>.25 || start->ElevationM-start->DropM<2. ||
        start->MinBankM<=0. || start->MinCoastM<=0.) failures|=128;
    std::printf("STO1 connected=%d failures=%d\n",connected,failures);
    return failures;
}
