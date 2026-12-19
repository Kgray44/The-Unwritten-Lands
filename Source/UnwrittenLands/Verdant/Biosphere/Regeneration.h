#pragma once
#include "DryContact.h"
#include "../Arbor/Nursery.h"

namespace Verdant::Biosphere::Woodland
{
// Optional last pass for nursery-enabled fresh stands. Reserve ordinals
// 12..15 on the original parent, after every earlier proposal is frozen.
// No re-ranking or eviction. Same interface and owner as Colonies.
class Regeneration:private Colonies
{
    friend class Thicket; // read the existing immutable prefix only
    std::size_t Next{};
    bool Shoot(const World& w,const Canopy& canopy,const Stem& tree)
    {
        const auto* parent=TreeArt::Find(tree.Form);
        if (parent->Class==TreeArt::Age::Sapling) return true;
        const int u=int(tree.Id&65535u),v=int((tree.Id>>16)&65535u);
        const auto draw=[&](int k){return Coast::Unit(Seed,u,v,20600+k);};
        const double crown=parent->CrownM*tree.Scale;
        const unsigned family=tree.Form/100;
        const double hollow=w.Field.Noise(tree.X,tree.Y,14.5,20664);
        const auto ground=w.At(tree.X,tree.Y);
        if (!ground || !Usable(*ground)) return Stop();
        const double aspect=ground->AspectRad.value_or(6.283*draw(1));
        const double mossAxis=aspect+4.5*(draw(2)-.5);
        const double lightAxis=6.283*draw(3);
        const double mossDist=parent->RootM*tree.Scale+.35+.34*crown*draw(4);
        for (int k=0;k<4;++k)
        {
            const bool moss=k<2;
            const int n=8*k+8;
            // Moss hugs sheltered roots in small pairs. Recruits sample
            // two separate canopy windows, generally near the drip line.
            const double angle=moss ? mossAxis+.21*k+.11*(draw(n)-.5) :
                lightAxis+(k==2 ? 0. : 1.5+2.82*draw(n));
            const double dist=moss ? mossDist+.23*(draw(n+1)-.5) :
                crown*(.71+.46*draw(n+1))+.26;
            const double x=Snap(tree.X+dist*std::cos(angle)),y=Snap(tree.Y+dist*std::sin(angle));
            const auto f=canopy.At(w,x,y);
            const auto s=w.At(x,y);
            if (!s || !f) return Stop();
            if (s->ElevationM<=1.5 || s->ChannelM<10. || s->CoastM<2.) continue;
            const double related=family==1 ? f->Needles : family==2 ? f->Maple : f->Birch;
            double chance;
            if (moss)
            {
                const double shelter=Unit(.11+.72*f->Shade+.55*f->Duff+.16*hollow-.22*s->Exposure);
                chance=Coast::Ramp(.12,.55,f->Moss)*shelter*(1.-.48*f->Disturbance);
            }
            else
            {
                // Seed supply, species light niche, wetness and exposed
                // mineral soil all matter. Very dark stands skip seedlings.
                const double light=family==3 ? Coast::Ramp(.31,.74,f->Sun) :
                    Coast::Ramp(.08,.36,f->Sun)*(1.-.55*Coast::Ramp(.59,.88,f->Sun));
                const double moist=Coast::Ramp(family==3 ? .2 : .25,.48,s->Moisture)*
                    (1.-Coast::Ramp(.66,.88,s->Moisture));
                const double source=.51+.49*Coast::Ramp(.015,.24,related);
                const double roots=Unit(.25+.71*s->Soil-.53*s->Bedrock+.24*f->Regrowth);
                const double window=Unit(.23+.78*f->Regrowth+.43*f->Breakage+.16*hollow+
                    (family==3 ? .31*f->Disturbance : .16*f->Duff));
                chance=light*(.25+.75*moist)*source*roots*window;
                if (s->Exposure>.70 || s->Soil<.15 || s->ElevationM>=89. || f->Sun<.08) continue;
            }
            if (draw(n+2)>=chance*Coast::PathCover(x,y)) continue;
            const unsigned code=moss ? 411u : family==1 ? 414u : family==2 ? 412u : 413u;
            const auto* art=Arbor::Nursery::Find(code);
            if (!art) return Stop();
            auto bud=Start(tree,12+k,code,x,y,360.*draw(n+3),.84+.28*draw(n+4));
            if (bud.Size<art->MinScale || bud.Size>art->MaxScale) return Stop();
            bud.StemClass=art->StemClass;
            bud.SupportM=art->RootM*bud.Size;
            bud.MaxGrade=art->MaxGrade;
            bud.ReliefM=art->ReliefM*bud.Size;
            // Allow the highest flexible vertex to project downhill from
            // the tangent frame. RadiusM already includes wind.
            const double sine=art->MaxGrade/std::sqrt(1.+art->MaxGrade*art->MaxGrade);
            bud.RadiusM=(art->RadiusM+art->HeightM*sine)*bud.Size;
            if (!Place(bud)) return false;
        }
        return true;
    }

public:
    using Colonies::MaxParents;
    using Colonies::MaxPrior;
    using Colonies::Keep;
    using Colonies::Current;
    static constexpr std::size_t PerParent=16,MaxRows=MaxParents*PerParent;
    std::size_t Bytes() const {return Colonies::Bytes()+sizeof(*this)-sizeof(Colonies);}
    bool Begin(const Canopy& canopy,const World& w,std::uint64_t token,std::size_t prior)
    {
        return Initialize(canopy,w,token,prior,PerParent);
    }
    bool Ready() const {return Colonies::Ready() && Next==Stems;}
    bool Step(const Canopy& canopy,const World& w,std::uint64_t token,unsigned budget)
    {
        if (!Colonies::Ready()) return Colonies::Step(canopy,w,token,budget);
        if (!budget || !Current(canopy,w,token)) return Stop();
        while (Next<Stems && budget)
        {
            const auto tree=canopy.Parent(Next);
            if (!tree || !Shoot(w,canopy,*tree)) return Stop();
            ++Next;
            --budget;
        }
        return true;
    }
    std::optional<std::span<const Bud>> Resolve(const Canopy& canopy,const World& w,std::uint64_t token) const
    {
        if (!Ready()) return {};
        return Colonies::Resolve(canopy,w,token);
    }
};
}
