#pragma once
#include "Copse.h"
#include "Regeneration.h"

namespace Verdant::Biosphere::Woodland
{
// Optional last layer of a new Wildwood stand. Each mature parent has two
// distinct canopy windows with three potential siblings per window.
// The owner keeps the preceding plan frozen and alive through resolution.
class Thicket
{
    friend class ForestDetail; // read-only query of completed exclusions
    friend class AdvanceGrowth;
    friend class Sprays;
    friend class CanopyLayer;
    friend class FirstShelter;
public:
    static constexpr std::size_t PerParent=6,MaxRows=Regeneration::MaxParents*PerParent;
    static constexpr double GapM=.075;
private:
    static constexpr int Side=128;
    static_assert(MaxRows<2147483647);
    std::vector<Colonies::Link> Head,Next;
    std::vector<Bud> Rows;
    const Regeneration* Source=nullptr; // identity only, never dereferenced
    std::uint64_t Token{},Snapshot{};
    unsigned Producer{},Digest{};
    std::size_t Cursor{},Count{};
    bool Failed=false;

    bool Stop(){Failed=true;return false;}
    static int Bin(double x){return int((x+512.)*.125);}
    static double Square(double x){return x*x;}
    static bool Corridor(double x,double y,double r)
    {
        return x*x+y*y<Square(std::sqrt(45.)+r) ||
            (x>=-r && x<=68.+r && std::abs(y)<=3.55+r) ||
            (x>=43.-r && x<=61.+r && y>=-r && y<=7.+r);
    }
    // Old queries assume r<=.75. A tilted shrub can reach across two
    // 4 m buckets, including the halo of a 3 m prior on a tile boundary.
    static bool CompletePrefix(const Regeneration& prior)
    {
        return !prior.Started && prior.Held.size()==prior.Expected;
    }
    static const auto& PrefixRows(const Regeneration& prior){return prior.Held;}
    template<class Permitted>
    static bool PriorFree(const Regeneration& prior,double x,double y,double r,const Permitted& allow)
    {
        constexpr int end=Colonies::Width-1;
        const int left=std::max(0,Colonies::Bin(x-r-3.));
        const int right=std::min(end,Colonies::Bin(x+r+3.));
        const int low=std::max(0,Colonies::Bin(y-r-3.));
        const int high=std::min(end,Colonies::Bin(y+r+3.));
        for (int j=low;j<=high;++j)
        for (int i=left;i<=right;++i)
        for (int k=prior.Index[j*Colonies::Width+i].Head;k>=0;k=prior.Held[k].Next)
        {
            const auto& p=prior.Held[k];
            if (Square(p.X-x)+Square(p.Y-y)<=Square(p.R+r) && !allow(std::size_t(k))) return false;
        }
        return true;
    }
    static bool PriorFree(const Regeneration& prior,double x,double y,double r)
    {
        return PriorFree(prior,x,y,r,[](std::size_t){return false;});
    }
    bool Open(const Regeneration& prior,double x,double y,double r) const
    {
        if (!PriorFree(prior,x,y,r)) return false;
        const int u=Bin(x),v=Bin(y);
        for (int j=std::max(v-1,0);j<=std::min(v+1,Side-1);++j)
        for (int i=std::max(u-1,0);i<=std::min(u+1,Side-1);++i)
        for (int k=Head[j*Side+i];k>=0;k=Next[k])
        {
            const auto& p=Rows[k];
            if (Square(p.X-x)+Square(p.Y-y)<=Square(p.RadiusM+GapM+r)) return false;
        }
        return true;
    }

    // Correlated patch choice. Fruit needs light. Mineral benches favour
    // narrow leaves and sheltered, humic, shaded pockets favour broad fans.
    static unsigned FormAt(const Site& s,const Floor& f,unsigned family,double pick)
    {
        using Coast::Ramp;
        const double sun=Ramp(.31,.76,f.Sun);
        const double wet=Ramp(.31,.63,s.Moisture);
        const double open=Ramp(.14,.4,f.Sun)*(1.-.86*Ramp(.71,.94,f.Sun));
        const double conifer=Unit(.54*(family==1)+.68*f.Needles);
        const double leaf=Unit(.45*(family==2)+.33*(family==3)+.71*f.Leaves);
        const double blue=sun*(1.-.94*wet)*(.2+conifer+.38*f.Drainage);
        const double red=Ramp(.28,.62,f.Sun)*(.08+.92*wet)*(.16+leaf+.41*f.Duff);
        const double willow=wet*sun*(.31+.57*s.Bedrock+.37*f.Disturbance+.32*(family==3));
        const double hazel=open*(1.-s.Exposure)*(.12+.91*leaf+.36*f.Duff);
        const double sum=blue+red+willow+hazel;
        if (!(sum>0.)) return 0;
        const double q=pick*sum;
        return q<blue ? 521u : q<blue+red ? 522u : q<blue+red+willow ? 523u : 524u;
    }

    bool Family(const World& w,const Canopy& canopy,const Regeneration& prior,const Stem& tree,int window)
    {
        using Coast::Ramp;
        const auto* plant=TreeArt::Find(tree.Form);
        if (!plant) return Stop();
        if (plant->Class==TreeArt::Age::Sapling) return true;
        const int u=int(tree.Id&65535u),v=int((tree.Id>>16)&65535u);
        const auto draw=[&](int n){return Coast::Unit(w.Field.Seed,u,v,21400+window*100+n);};
        const auto base=w.At(tree.X,tree.Y);
        if (!base || !Usable(*base)) return Stop();
        const double bank=w.Field.Noise(tree.X,tree.Y,21.,21461);
        const double patch=w.Field.Noise(tree.X,tree.Y,7.4,21462);
        const double shelter=Unit(.59+.45*bank+.25*patch-.35*base->Exposure+.12*(tree.Form==103)
            +(window ? .15*(tree.Form/100!=1)-.22 : 0.));
        if (draw(1)>=shelter) return true;
        const double aspect=base->AspectRad.value_or(6.283185307*Coast::Unit(w.Field.Seed,u,v,21402));
        const double lee=aspect+5.45*(Coast::Unit(w.Field.Seed,u,v,21403)-.5)+.8*bank;
        const double angle=window ? lee+2.41+1.46*draw(3) : lee;
        const double r=std::max(2.25,plant->CrownM*tree.Scale*(.73+.58*draw(4))+.41);
        const double a=std::cos(angle),b=std::sin(angle);
        const double choice=draw(5),vigor=draw(6);
        for (int slot=0;slot<int(PerParent/2);++slot)
        {
            const int n=8+slot*9;
            const double along=slot==0 ? 0. : (slot==1 ? 1. : -1.)*(1.31+1.27*draw(n));
            const double out=r+(draw(n+1)-.5)*(slot ? 2.16 : .42)-.13*along*along;
            const double x=Colonies::Snap(tree.X+a*out-b*along);
            const double y=Colonies::Snap(tree.Y+b*out+a*along);
            if (Corridor(x,y,0.)) continue;
            const auto s=w.At(x,y);
            const auto f=canopy.At(w,x,y);
            if (!s || !Usable(*s) || !f) return Stop();
            if (s->ElevationM<2.4 || s->ElevationM>80. || s->Soil<.18 || s->Exposure>.75 ||
                s->Moisture<.14 || s->Moisture>.88 || f->Sun<.16 || s->Bedrock>.79 ||
                s->Substrate==Terra::Cover::Strand || s->Substrate==Terra::Cover::Scree) continue;
            const double wood=Unit(.19+.84*s->Soil+.24*f->Duff-.42*s->Bedrock-.21*f->Disturbance);
            const double fringe=Unit(3.4*f->Shade*(1.-f->Shade)+.55*f->Regrowth+.28*f->Breakage);
            const double chance=wood*(.39+.61*fringe)*Ramp(.16,.34,f->Sun)*
                (1.-Ramp(58.,80.,s->ElevationM))*(slot ? .76 : 1.);
            if (draw(n+2)>=chance) continue;
            const unsigned code=FormAt(*s,*f,tree.Form/100,.88*choice+.12*draw(n+3));
            const auto* art=Copse::Find(code);
            if (!art) continue;
            const double size=Colonies::Snap(Copse::MinScale+(Copse::MaxScale-Copse::MinScale)*
                (.53*vigor+.33*draw(n+4)+.14*fringe));
            const double edge=art->TiltedM*size+GapM;
            if (!(size>=Copse::MinScale && size<=Copse::MaxScale && edge>0. && edge<1.5)) return Stop();
            if (Corridor(x,y,edge) || s->ChannelM<=13.+edge || s->CoastM<=3.+edge ||
                !Open(prior,x,y,edge)) continue;
            // Reserve a separate slot domain. The actual form, quality,
            // terrain height and the set of surviving siblings never key it.
            const std::uint64_t cell=std::uint64_t(v)*512u+unsigned(u);
            const auto id=(tree.Id&0xffffffff00000000ull)|0xb3000000ull|(cell<<3)|unsigned(window*3+slot);
            const Bud bud{id,tree.Id,code,art->StemClass,x,y,Colonies::Snap(360.*draw(n+5)),size,
                          art->TiltedM*size,art->SupportM*size,Copse::MaxGrade,Copse::ReliefM*size};
            if (!DryContact(w,bud,s->ElevationM,true)) continue; // coarse preflight only
            auto& head=Head[Bin(y)*Side+Bin(x)];
            Next.push_back(head);
            head=Colonies::Link(Rows.size());
            Rows.push_back(bud);
        }
        return true;
    }

public:
    // The token binds every prior, exclusion and saved edit. Work includes
    // rejected drafts on purpose, so their holes are never rerolled.
    bool Begin(const Canopy& canopy,const World& w,std::uint64_t token,const Regeneration& work)
    {
        if (Source || Failed || !work.Resolve(canopy,w,token)) return Stop();
        Source=&work;
        Token=token;
        Snapshot=canopy.Snapshot();
        Producer=w.Producer;
        Digest=w.Digest;
        Count=canopy.Count();
        Head.assign(Side*Side,-1);
        Next.reserve(PerParent*Count);
        Rows.reserve(PerParent*Count);
        return true;
    }
    bool Current(const Canopy& canopy,const World& w,std::uint64_t token,const Regeneration& work) const
    {
        return !Failed && Source==&work && token==Token && Snapshot==canopy.Snapshot() &&
            Producer==w.Producer && Digest==w.Digest && Count==canopy.Count() &&
            work.Ready() && work.Current(canopy,w,token);
    }
    bool Ready() const {return Source && !Failed && Cursor==Count;}
    // The owner checks the same frozen prior and all live vetoes again.
    bool ClearMargin(const Regeneration& prior,double x,double y,double r) const
    {
        return Ready() && &prior==Source && std::abs(x)<511. && std::abs(y)<511. &&
            r>0. && r<1. && Open(prior,x,y,r);
    }
    bool Step(const Canopy& canopy,const World& w,std::uint64_t token,const Regeneration& work,unsigned budget)
    {
        if (!budget || !Current(canopy,w,token,work)) return Stop();
        while (Cursor<Count && budget)
        {
            const auto t=canopy.Parent(Cursor);
            if (!t || !Family(w,canopy,work,*t,0) || !Family(w,canopy,work,*t,1)) return Stop();
            ++Cursor;
            --budget;
        }
        return true;
    }
    // Borrow synchronously. Apply the owner's large masks, saved edits,
    // stone, water, floodplain and live support checks before any display.
    std::optional<std::span<const Bud>> Resolve(const Canopy& canopy,const World& w,std::uint64_t token,
                                                const Regeneration& work) const
    {
        if (!Ready() || !Current(canopy,w,token,work)) return {};
        return std::span<const Bud>(Rows);
    }
    std::size_t Bytes() const
    {
        return sizeof(*this)+(Head.capacity()+Next.capacity())*sizeof(Colonies::Link)+Rows.capacity()*sizeof(Bud);
    }
};
}
