#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>

// Tree-side pigment for a detached, just-emitted A55/A56 scratch mesh.
// No height texture, no per-pixel work, no movement or change of grants.
// Discard the entire unpublished section if Prepare or Paint declines.
namespace Verdant::Aesthetica::RootCollar
{
inline constexpr unsigned Revision=1;
using Pixel=std::array<std::uint8_t,4>;
using Signal=std::array<double,4>;
using RGB=std::array<double,3>;
struct Receipt
{
    std::uint64_t Id,Model,Generation;
    unsigned Lod,Vertices,Planes;
};

inline double Ease(double a,double b,double v)
{
    const double t=std::clamp((v-a)/(b-a),0.,1.);
    return t*t*(3.-2.*t);
}

inline RGB Mix(RGB a,const RGB& b,double t)
{
    for (unsigned i=0;i<3;++i) a[i]+=t*(b[i]-a[i]);
    return a;
}

// Grid ownership is half open. Resolve the four actual, quantized neighbours
// even across a tile edge. Read(x,y) takes signed even metres, not indices.
template<class Reader>
std::optional<Signal> Read(double x,double y,const Reader& read)
{
    if (!(std::abs(x)<=1022.75 && std::abs(y)<=1022.75)) return {};
    const int u=2*int(std::floor(.5*x)),v=2*int(std::floor(.5*y));
    const double a=.5*(x-u),b=.5*(y-v);
    Signal result{};
    for (int j=0;j<2;++j) for (int i=0;i<2;++i)
    {
        const std::optional<Pixel> p=read(u+i*2,v+j*2);
        if (!p) return {};
        const double w=(i ? a : 1.-a)*(j ? b : 1.-b)/255.;
        for (unsigned c=0;c<4;++c) result[c]+=w*(*p)[c];
    }
    return result;
}

struct Palette
{
    double Support,Depth,Deposit,Moss;
    RGB Humus,Felt;
    RGB Tone(RGB rgb,double height,double east,double north) const
    {
        // Vertical separation is continuous across a slope break. The
        // buried endpoints affect the interpolated skin at the crossing.
        const double contact=Support*(1.-Ease(.012,Depth,height));
        if (!contact) return rgb;
        // Vary along the root flare in the tree's own rotated metre frame.
        const double seam=Ease(-.32,.32,1.53*east-.85*north+2.67*east*north);
        const double grain=std::clamp(.64+4.4*(.2126*rgb[0]+.7152*rgb[1]+.0722*rgb[2]),.68,1.14);
        RGB bed=Humus,mat=Felt;
        for (unsigned i=0;i<3;++i) {bed[i]*=grain;mat[i]*=grain;}
        return Mix(Mix(rgb,bed,.36*Deposit*contact),mat,(.38+.23*seam)*Moss*contact);
    }
};

// Match Mor's two organic end members, held apart from light and live
// Wetness. Existing needles/leaves/moss only. Never amplify V5 twice.
inline Palette Prepare(const Signal& s,double wet,double soil,double rock)
{
    const double load=s[0]+s[1],water=Ease(.16,.78,.70*wet+.30*s[2]);
    const double moss=Ease(.08,.76,s[2])*Ease(.20,.81,water);
    const double support=Ease(.09,.50,soil)*(1.-Ease(.13,.38,rock))*(1.-Ease(.13,.55,s[3]));
    const RGB needles=Mix({.108,.069,.033},{.038,.028,.017},water);
    const RGB leaves=Mix({.197,.104,.041},{.059,.032,.016},water);
    return {support,.135+.087*water+.062*moss,Ease(.04,.40,load),moss,
            Mix(needles,leaves,s[1]/std::max(.05/255.,load)),
            Mix({.050,.078,.024},{.026,.056,.030},water)};
}

// At most four 1 m cells per axis under the 1.15*1.06 m root disc.
// Only for a signed, unrefined canonical pad. A cut, plate or other
// non-lattice replacement inside that disc vetoes this treatment.
struct Faces
{
    struct Plane {double A,B,C;};
    std::array<Plane,32> Planes{};
    std::uint32_t Used{};
    unsigned Count{};

    template<class Ground>
    std::optional<double> Floor(const Ground& land,double centreX,double centreY,double x,double y)
    {
        const int u=int(std::floor(x)),v=int(std::floor(y));
        const int a=u-int(std::floor(centreX-1.22)),b=v-int(std::floor(centreY-1.22));
        if (a<0 || a>=4 || b<0 || b>=4) return {};
        const int flip=(x-u)+(y-v)>1. ? 1 : 0;
        const int i=u+flip,j=v+flip,step=1-2*flip;
        const unsigned k=unsigned(2*(b*4+a)+flip);
        const std::uint32_t bit=std::uint32_t{1}<<k;
        auto& p=Planes[k];
        if (!(Used&bit))
        {
            const auto f=land.Face(x,y);
            if (!f || f->X!=i || f->Y!=j || f->Step!=step ||
                !(std::hypot(f->B-f->A,f->C-f->A)<=.520000001)) return {};
            p={f->A,f->B,f->C};
            Used|=bit;
            ++Count;
        }
        return p.A+step*((x-i)*(p.B-p.A)+(y-j)*(p.C-p.A));
    }
};

// Never reuse a painted mesh as input. Call only once, after successful
// Certified::Emit, material/LOD check and Page.AcceptMesh, before Append.
// The caller must retain all owners across the operation and publication.
// Current(key,generation,row) must verify the admitted sheet, signed raw
// or retained canopy revision and final unrefined root pad. A stale or
// missing dependency invalidates this candidate, never the previous front.
template<class Source,class Batch,class Mesh,class Reader,class Validate>
std::optional<Receipt> Paint(const Source& src,const Batch& batch,unsigned index,unsigned level,
    Mesh& mesh,std::uint64_t generation,const Reader& read,const Validate& current)
{
    if (!generation || level>3 || mesh.Lod!=level ||
        !batch.Matches(batch.Key,index,mesh.Id,mesh.Key)) return {};
    const auto& row=batch.Rows[index];
    const auto& t=row.Tree;
    const auto valid=[&](){return src.Current(batch.Key)==true && current(batch.Key,generation,row)==true;};
    if (!valid() || !(t.Form==101 || t.Form==202 || t.Form==203) || !row.Solid ||
        !(row.Grade>=0. && row.Grade<=.52 && t.Scale>=.90 && t.Scale<=1.06 &&
          t.Yaw>=0. && t.Yaw<360. && std::abs(t.X)<=1022.75 && std::abs(t.Y)<=1022.75)) return {};
    Receipt receipt{mesh.Id,mesh.Key,generation,level,0,0};
    const auto s=src.Land.Sample(t.X,t.Y);
    if (!s || !(std::abs(s->ElevationM-t.Z)<=.0001 && s->Moisture>=0. && s->Moisture<=1.
        && s->Soil>=0. && s->Soil<=1. && s->Bedrock>=0. && s->Bedrock<=1.
        && s->BankM>0. && s->CoastM>0.)) return {};
    // Stay clear of fitted banks and tide. Untreated rows still use the
    // original section, material, draw and body.
    if (s->BankM<=2.4+row.RootM || s->CoastM<=5.+row.RootM || s->ElevationM<=2.5)
    {
        if (!valid()) return {};
        return receipt;
    }
    const auto signal=Read(t.X,t.Y,[&](int x,int y){return read(batch.Key,generation,x,y);});
    if (!signal) return {};
    const auto palette=Prepare(*signal,s->Moisture,s->Soil,s->Bedrock);
    if (palette.Support>0. && (palette.Deposit>0. || palette.Moss>0.))
    {
        const double rad=t.Yaw*.017453292519943295,cs=std::cos(rad),sn=std::sin(rad);
        const double radius=t.Form==101 ? 1.15 : 1.;
        // Axis[20], optional snapped end, relay Axis[20], seven roots
        // with five rings at 9/7/5 points. L3 has only the shaft foot.
        constexpr unsigned limit[]{916,606,436,181},expected[]{399,289,207,20};
        Faces cache;
        for (unsigned j=0;j<limit[level] && j<mesh.Vertices.size();++j)
        {
            auto& v=mesh.Vertices[j];
            if (v.Z>=56.f) continue; // includes every grip
            const double x=.01*v.X,y=.01*v.Y;
            if (!(v.U>=0.f && v.U<=1.f && v.A==0.f && x*x+y*y<=radius*radius &&
                  v.R>=0.f && v.R<=1.f && v.G>=0.f && v.G<=1.f && v.B>=0.f && v.B<=1.f)) return {};
            const double east=x*t.Scale,north=y*t.Scale;
            const auto h=cache.Floor(src.Land,t.X,t.Y,t.X+east*cs-north*sn,t.Y+east*sn+north*cs);
            if (!h || !(std::abs(*h-t.Z)<=.52*radius*t.Scale+.0001)) return {};
            const double gap=t.Z+.01*v.Z*t.Scale-*h;
            if (!std::isfinite(gap)) return {};
            const RGB c=palette.Tone({v.R,v.G,v.B},gap,east,north);
            v.R=float(c[0]);v.G=float(c[1]);v.B=float(c[2]);
            ++receipt.Vertices;
        }
        if (receipt.Vertices!=expected[level]) return {};
        receipt.Planes=cache.Count;
    }
    if (!valid()) return {};
    return receipt;
}
}
