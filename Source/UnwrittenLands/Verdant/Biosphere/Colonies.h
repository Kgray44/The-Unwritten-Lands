#pragma once
#include "Woodland.h"
#include "Vale.h"
#include "../Arbor/Litter.h"
#include <span>

namespace Verdant::Biosphere::Woodland
{
// Optional decorative layer for a fresh stand. Local metres. Id is the
// immutable tree cell plus the original unthinned bud ordinal, scoped by
// the owner's world, recipe and layer. No transform or species in the key.
struct Bud
{
    std::uint64_t Id,Parent;
    unsigned Code;
    int StemClass;
    double X,Y,Yaw,Size,RadiusM,SupportM,MaxGrade,ReliefM;
    bool operator==(const Bud&) const=default;
};

// A snapshot token must change on every rebuild, removal, edit, or new
// footprint. The owner supplies all earlier grants including hidden plants,
// pending groups and procedural flowers. Existing grants always win.
class Colonies
{
    friend class Regeneration;
    friend class Thicket; // const access to the frozen disc index
    static constexpr int Width=256;
    struct Disk {double X,Y,R; int Next;};
    struct Bucket {int Head=-1,Count=0;};
    std::vector<Bucket> Index;
    std::vector<Disk> Held;
    std::vector<Bud> Drafts;
    std::uint64_t Token{},Snapshot{};
    unsigned Producer{},Digest{},Seed{};
    std::size_t Stems{},Expected{},Cursor{};
    bool Failed=false,Started=false;

    static int Bin(double x){return int((x+512.)*.25);}
    bool Stop(){Failed=true;return false;}
    bool Store(double x,double y,double r)
    {
        if (!(x>=-512. && x<512. && y>=-512. && y<512. && r>0. && r<=3.)) return Stop();
        auto& cell=Index[Width*Bin(y)+Bin(x)];
        if (cell.Count>=128) return Stop();
        Held.push_back({x,y,r,cell.Head});
        cell.Head=int(Held.size())-1;
        ++cell.Count;
        return true;
    }
    bool Free(double x,double y,double r) const
    {
        // All incoming radii <= .75 m, all held <= 3 m. One 4 m halo
        // covers both sides even across the negative coordinate origin.
        const int u=Bin(x),v=Bin(y);
        for (int j=std::max(v-1,0);j<=std::min(v+1,Width-1);++j)
        for (int i=std::max(u-1,0);i<=std::min(u+1,Width-1);++i)
        for (int k=Index[Width*j+i].Head;k>=0;k=Held[k].Next)
        {
            const auto& p=Held[k];
            if ((p.X-x)*(p.X-x)+(p.Y-y)*(p.Y-y)<(r+p.R)*(r+p.R)) return false;
        }
        return true;
    }
    static double Snap(double v){return .001*std::round(1000.*v);}
    static Bud Start(const Stem& tree,int ordinal,unsigned code,double x,double y,double yaw,double scale)
    {
        const auto cell=((tree.Id>>16)&65535u)*512u+(tree.Id&65535u);
        const auto id=(tree.Id&0xffffffff00000000ull)|0xb0000000ull|(cell<<4)|unsigned(ordinal);
        return {id,tree.Id,code,0,x,y,Snap(yaw),Snap(scale),0.,0.,0.,0.};
    }
    bool Offer(const Stem& tree,int ordinal,unsigned code,double x,double y,double yaw,double scale)
    {
        auto b=Start(tree,ordinal,code,x,y,yaw,scale);
        if (const auto* a=Arbor::Litter::Find(code))
        {
            if (b.Size<a->MinScale || b.Size>a->MaxScale) return Stop();
            b.RadiusM=b.SupportM=b.Size*a->RadiusM;
            b.MaxGrade=a->MaxGrade;
            b.ReliefM=b.Size*a->ReliefM;
        }
        else if (const auto* herb=Vale::Find(code))
        {
            if (b.Size<.54 || b.Size>1.) return Stop();
            b.StemClass=herb->StemClass;
            b.RadiusM=b.Size*herb->TiltedRadiusM;
            b.SupportM=b.Size*herb->SupportM;
            b.MaxGrade=.61;
            b.ReliefM=.18*b.Size*herb->BuriedM;
        }
        else return Stop();
        return Place(b);
    }
    bool Place(const Bud& b)
    {
        const double x=b.X,y=b.Y;
        if (!(b.RadiusM>0. && b.RadiusM<=.725 && b.SupportM>0. && b.SupportM<=b.RadiusM)) return Stop();
        const double edge=b.RadiusM+.025;
        if (x*x+y*y<(3.+edge)*(3.+edge) || (x> -edge && x<68.+edge && std::abs(y)<1.06+edge) ||
            !Free(x,y,edge)) return true;
        if (!Store(x,y,edge)) return false;
        Drafts.push_back(b);
        return true;
    }
    bool Cluster(const World& w,const Canopy& canopy,const Stem& tree)
    {
        using Coast::Ramp;
        const int u=int(tree.Id&65535u),v=int((tree.Id>>16)&65535u);
        const auto draw=[&](unsigned k){return Coast::Unit(Seed,u,v,20110+k);};
        const auto base=w.At(tree.X,tree.Y);
        if (!base || !Usable(*base)) return Stop();
        const auto& art=*TreeArt::Find(tree.Form);
        const bool infant=art.Class==TreeArt::Age::Sapling;
        const bool broken=tree.Form==103;
        const unsigned family=tree.Form/100;
        const double crown=art.CrownM*tree.Scale;
        const double age=w.Field.Noise(tree.X,tree.Y,31.,14149);
        const double swirl=w.Field.Noise(tree.X,tree.Y,17.,20100);
        // Discontinuous drifts on the downslope lee, followed by two
        // separate colonies across the canopy penumbra. No circular ring.
        const double lee=std::atan2(.47*swirl+base->NormalY,.4+base->NormalX);
        const double bearing=lee+(draw(1)-.5)*3.6;
        const double spring=draw(2)*6.283185307179586;
        const double wear=draw(3);
        for (int group=0;group<4;++group)
        {
            const bool litter=group<=1;
            if (infant && (litter || group==3)) continue;
            const int first=group==0 ? 0 : group==1 ? 4 : group==2 ? 6 : 9;
            const int count=group==0 ? 4 : group==1 ? 2 : 3;
            const int key=10+group*8;
            const double angle=group==0 ? bearing : group==1 ? lee+4.9*(draw(key)-.5) :
                group==2 ? spring : spring+1.15+2.78*draw(key);
            const double range=group==0 ? .38+.36*draw(key+1) : group==1 ? .46+.43*draw(key+1) :
                group==2 ? .46+.41*draw(key+1) : .79+.46*draw(key+1);
            const double r=std::max(.92,crown*range);
            const double a=std::cos(angle),b=std::sin(angle);
            const double cx=tree.X+r*a,cy=tree.Y+r*b;
            const double patch=w.Field.Noise(cx,cy,3.1,20101);
            // Leave whole pockets bare. Storm fragments cluster locally
            // after damage. Sparse nurse cover survives in young gaps.
            if (draw(key+2)>Unit(group==0 ? .89+.21*patch : group==1 ?
                .36+.52*broken+.18*age+.19*patch : .68+.27*patch+.12*swirl)) continue;
            const double scale=draw(key+3);
            for (int k=0;k<count;++k)
            {
                const int slot=first+k;
                const int n=60+slot*10;
                const double along=(k+.8*draw(n)+.1-.5*count)*(litter ? .33 : .54);
                const double across=(draw(n+1)-.5)*(litter ? .59 : .89)+.18*along*along;
                const double x=Snap(cx+a*across-b*along),y=Snap(cy+b*across+a*along);
                const auto s=w.At(x,y);
                const auto f=canopy.At(w,x,y);
                if (!s || !f) return Stop();
                if (s->ElevationM<1.5 || s->NormalZ<.86 || s->CoastM<2. || s->ChannelM<10.) continue;
                const double local=family==1 ? f->Needles : family==2 ? f->Maple : f->Birch;
                const double vitality=.67*scale+.33*draw(n+2);
                unsigned code{};
                double size{};
                if (litter)
                {
                    const double hold=Ramp(.018,.25,local)*(1.-.64*f->Disturbance);
                    if (draw(n+3)>=hold*(group==0 ? 1. : .66+.6*f->Breakage)) continue;
                    const double decay=Unit(.21+.38*s->Moisture+.28*f->Shade-.24*f->Drainage+
                                            .13*age+.22*(wear-.5));
                    const bool weathered=draw(n+4)<decay;
                    if (group==1) code=family==1 ? 408u : family==3 ? 409u :
                        weathered && s->Moisture>.34 ? 410u : 407u;
                    else code=family==1 ? (draw(n+4)<.23 ? 406u : 405u) :
                        family==2 ? (weathered ? 402u : 401u) : (weathered ? 404u : 403u);
                    size=.84+.28*vitality;
                }
                else
                {
                    const double cool=Ramp(0.,.65,13.-s->TemperatureC);
                    const double stone=s->Substrate==Terra::Cover::Scree ? .62 : s->Bedrock;
                    const double soil=Unit(.29+.73*s->Soil+.28*f->Duff-.52*stone-.3*f->Disturbance);
                    const double wet=Ramp(.2,.54,s->Moisture);
                    const double light=Ramp(.045,.49,f->Sun);
                    const double edge=Unit(2.7*f->Shade*(1.-f->Shade)+.5*f->Regrowth);
                    const double nurse=Unit(.62*f->Moss+.45*wet+.29*edge+.19*cool-.16*s->Exposure);
                    const double chance=soil*Unit(.17+.59*edge+.31*light+.26*nurse+.11*patch);
                    if (draw(n+3)>=chance*Coast::PathCover(x,y)) continue;
                    const double pick=.67*draw(key+4)+.33*draw(n+4);
                    if (pick<nurse && f->Shade>.13)
                        code=wet>.54 && f->Drainage<.42 && pick<.32 ? 504u : 503u;
                    else if (light>.25 && s->Soil>.23) code=518u;
                    else continue;
                    size=.56+.4*vitality;
                }
                const double yaw=group==1 ? 180.+lee*57.29577951308232+92.*(draw(n+5)-.5) : 360.*draw(n+5);
                if (!Offer(tree,slot,code,x,y,yaw,size)) return false;
            }
        }
        return true;
    }

public:
    // Capacity only. Allocate against the actual frozen canopy below.
    // Dense stand plans have more than 32767 potential child slots.
    static constexpr std::size_t MaxParents=12288,MaxPrior=32768,PerParent=12;
    using Link=std::int32_t;
    static constexpr std::size_t MaxRows=PerParent*MaxParents;
    bool Begin(const Canopy& canopy,const World& w,std::uint64_t token,std::size_t prior)
    {
        return Initialize(canopy,w,token,prior,PerParent);
    }
private:
    bool Initialize(const Canopy& canopy,const World& w,std::uint64_t token,std::size_t prior,std::size_t slots)
    {
        if (Token || Failed || !token || !canopy.Current(w) || canopy.Count()>MaxParents ||
            prior>MaxPrior) return Stop();
        Token=token;
        Producer=w.Producer;
        Digest=w.Digest;
        Seed=w.Field.Seed;
        Stems=canopy.Count();
        Snapshot=canopy.Snapshot();
        Expected=prior;
        Index.resize(Width*Width);
        Held.reserve(prior+(1+slots)*Stems);
        Drafts.reserve(slots*Stems);
        return true;
    }
public:
    // Feed actual swept discs from the owner in any order before Step.
    bool Keep(double x,double y,double radius)
    {
        if (!Token || Failed || Started || Held.size()>=Expected) return Stop();
        return Store(x,y,radius);
    }
    bool Current(const Canopy& canopy,const World& w,std::uint64_t token) const
    {
        return !Failed && Token && token==Token && w.Digest==Digest && w.Producer==Producer &&
            w.Field.Seed==Seed && canopy.Current(w) && canopy.Count()==Stems && canopy.Snapshot()==Snapshot;
    }
    bool Ready() const {return !Failed && Started && Cursor==2*Stems;}
    // Work units are one held root, then one family's complete set of
    // original ordinals. A pause cannot reorder parents or expose a prefix.
    bool Step(const Canopy& canopy,const World& w,std::uint64_t token,unsigned budget)
    {
        if (!budget || !Current(canopy,w,token) || (!Started && Held.size()!=Expected))
            return Stop();
        Started=true;
        while (Cursor<2*Stems && budget)
        {
            const auto p=canopy.Parent(Cursor%Stems);
            if (!p) return Stop();
            if (Cursor<Stems)
            {
                const auto* a=TreeArt::Find(p->Form);
                if (!Store(p->X,p->Y,std::max(.32,a->RootM*p->Scale))) return false;
            }
            else if (!Cluster(w,canopy,*p)) return false;
            ++Cursor;
            --budget;
        }
        return true;
    }
    // Borrow for synchronous use only. The owner must still reject disallowed
    // water, floodplain, route, stone, saved edit and seat contacts. Rejection
    // leaves a gap. It never rerolls a replacement or moves a prior grant.
    std::optional<std::span<const Bud>> Resolve(const Canopy& canopy,const World& w,std::uint64_t token) const
    {
        if (!Ready() || !Current(canopy,w,token)) return {};
        return std::span<const Bud>(Drafts);
    }
    std::size_t Bytes() const
    {
        return sizeof(*this)+Index.capacity()*sizeof(Bucket)+Held.capacity()*sizeof(Disk)+Drafts.capacity()*sizeof(Bud);
    }
};
}
