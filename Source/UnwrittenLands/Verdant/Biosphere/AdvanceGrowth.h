#pragma once
#include "Thicket.h"
#include "../Arbor/Juvenile.h"

namespace Verdant::Biosphere::Woodland
{
// Optional decorative advance regeneration in a frozen forest. A mature
// neighbour is shelter and a source of litter, not necessarily the seed tree.
// A coherent regional seed bank determines fir vs hemlock. Previous drafts,
// including their rejected sites, always keep their own space.
class AdvanceGrowth
{
public:
    static constexpr unsigned PerParent=3,MaxRows=PerParent*Regeneration::MaxParents;
private:
    static constexpr double Gap=.055;
    static constexpr int Side=64;
    const Thicket* Source=nullptr;
    std::uint64_t Token{};
    std::size_t Cursor{},Count{};
    bool Failed=false;
    std::vector<Bud> Rows;
    std::vector<Colonies::Link> Heads,Next;
    static_assert(MaxRows<2147483647);

    bool Stop(){Failed=true;return false;}
    static int Bin(double x){return int((x+512.)/16.);}
    static double Snap(double x){return .001*std::round(x*1000.);}
    bool Crowded(double x,double y,double edge) const
    {
        for (int j=Bin(y-edge-.8);j<=Bin(y+edge+.8);++j)
        for (int i=Bin(x-edge-.8);i<=Bin(x+edge+.8);++i)
        {
            if (i<0 || i>=Side || j<0 || j>=Side) continue;
            for (int k=Heads[j*Side+i];k>=0;k=Next[k])
            {
                const auto& q=Rows[k];
                const double dx=x-q.X,dy=y-q.Y,r=edge+q.RadiusM+Gap;
                if (dx*dx+dy*dy<=r*r) return true;
            }
        }
        return false;
    }

    bool Family(const Canopy& canopy,const World& w,const Regeneration& prior,
                const Thicket& brush,const Stem& tree)
    {
        using Coast::Ramp;
        const auto* parent=TreeArt::Find(tree.Form);
        if (!parent) return Stop();
        if (parent->Class==TreeArt::Age::Sapling) return true;
        const unsigned u=unsigned(tree.Id&65535u),v=unsigned((tree.Id>>16)&65535u);
        const auto draw=[&](int k){return Coast::Unit(w.Field.Seed,int(u),int(v),22400+k);};
        const auto site=w.At(tree.X,tree.Y);
        if (!site || !Usable(*site)) return Stop();
        const double seed=w.Field.Noise(tree.X,tree.Y,37.,22480);
        const double pocket=w.Field.Noise(tree.X,tree.Y,8.6,22481);
        const double supply=Unit(.36+.56*seed+.31*pocket+.14*(tree.Form/100==1)+.13*(tree.Form==103));
        if (draw(0)>=supply) return true;
        const double aspect=site->AspectRad.value_or(draw(1)*6.283185307);
        const double angle=aspect+4.35*(draw(2)-.5)+.64*pocket;
        const double a=std::cos(angle),b=std::sin(angle);
        const double reach=std::max(1.85,parent->CrownM*tree.Scale*(.38+.58*draw(3)));
        const double history=w.Field.Noise(tree.X,tree.Y,53.,22482);
        const double height=draw(4);
        for (unsigned k=0;k<PerParent;++k)
        {
            const int n=8+int(k)*8;
            const double shift=k==0 ? 0. : (k==1 ? 1. : -1.)*(1.16+1.13*draw(n));
            const double d=reach+.8*(draw(n+1)-.5)-.14*shift*shift;
            const double x=Snap(tree.X+a*d-b*shift),y=Snap(tree.Y+b*d+a*shift);
            if (Thicket::Corridor(x,y,0.) || std::abs(x)>510. || std::abs(y)>510.) continue;
            const auto p=w.At(x,y);
            const auto f=canopy.At(w,x,y);
            if (!p || !Usable(*p) || !f) return Stop();
            if (p->ElevationM<3. || p->ElevationM>85. || p->CoastM<5. || p->ChannelM<14. ||
                p->Bedrock>.71 || p->Soil<.21 || p->Moisture<.2 || p->Moisture>.81 ||
                p->Exposure>.67 || f->Sun<.06 || f->Sun>.81 || f->Shade<.09 ||
                p->Substrate==Terra::Cover::Strand || p->Substrate==Terra::Cover::Scree) continue;
            const double damp=Ramp(.20,.58,p->Moisture);
            const double shelter=Unit(.24+.64*f->Duff+.39*f->Moss+.28*f->Regrowth-.22*p->Exposure);
            const double root=Unit(.31+.93*p->Soil-.61*p->Bedrock-.39*f->Disturbance+.19*f->Drainage);
            const double light=Ramp(.06,.22,f->Sun)*(1.-Ramp(.57,.81,f->Sun));
            const double cool=1.-Ramp(9.,15.,p->TemperatureC);
            const double fir=Unit(.3+.44*cool+.43*f->Needles+.27*f->Sun-.32*damp+.4*history);
            const double chance=root*shelter*light*(.61+.39*damp)*(1.-Ramp(61.,85.,p->ElevationM));
            if (draw(n+2)>=chance*(k ? .78 : 1.)) continue;
            const bool hemlock=.84*draw(5)+.16*draw(n+3)>=fir;
            const bool suppressed=f->Sun<.19+.24*draw(n+4);
            const unsigned code=(hemlock ? 443u : 441u)+unsigned(suppressed);
            const auto* form=Arbor::Juvenile::Find(code);
            if (!form) return Stop();
            const double size=Snap(.84+.28*(.52*height+.31*draw(n+5)+.17*light));
            const double radius=size*form->TiltedRadiusM;
            if (size<form->MinScale || size>form->MaxScale || !(radius>0. && radius<=.725)) return Stop();
            const double edge=radius+Gap;
            if (Thicket::Corridor(x,y,edge) || !brush.Open(prior,x,y,edge) || Crowded(x,y,edge)) continue;
            const std::uint64_t cell=std::uint64_t(v)*512u+u;
            const auto id=(tree.Id&0xffffffff00000000ull)|0xb5000000ull|(cell<<2)|k;
            const Bud row{id,tree.Id,code,form->StemClass,x,y,Snap(360.*draw(n+6)),size,radius,
                          size*form->RootM,form->MaxGrade,size*form->ReliefM};
            if (!DryContact(w,row,p->ElevationM,true)) continue;
            auto& head=Heads[Bin(y)*Side+Bin(x)];
            Next.push_back(head);
            head=Colonies::Link(Rows.size());
            Rows.push_back(row);
        }
        return true;
    }

public:
    bool Begin(const Canopy& c,const World& w,std::uint64_t token,const Regeneration& prior,const Thicket& brush)
    {
        if (Source || Failed || !brush.Resolve(c,w,token,prior)) return Stop();
        Token=token;
        Source=&brush;
        Count=c.Count();
        Heads.assign(Side*Side,-1);
        Rows.reserve(Count*PerParent);
        Next.reserve(Count*PerParent);
        return true;
    }
    bool Current(const Canopy& c,const World& w,std::uint64_t token,const Regeneration& prior,const Thicket& brush) const
    {
        return !Failed && Source==&brush && Token==token && Count==c.Count() &&
            brush.Ready() && brush.Current(c,w,token,prior);
    }
    bool Ready() const {return !Failed && Source && Cursor==Count;}
    bool Step(const Canopy& c,const World& w,std::uint64_t token,const Regeneration& prior,
              const Thicket& brush,unsigned budget)
    {
        if (!budget || !Current(c,w,token,prior,brush)) return Stop();
        while (budget && Cursor<Count)
        {
            const auto tree=c.Parent(Cursor);
            if (!tree || !Family(c,w,prior,brush,*tree)) return Stop();
            ++Cursor;
            --budget;
        }
        return true;
    }
    std::optional<std::span<const Bud>> Resolve(const Canopy& c,const World& w,std::uint64_t token,
                                               const Regeneration& prior,const Thicket& brush) const
    {
        if (!Ready() || !Current(c,w,token,prior,brush)) return {};
        return std::span<const Bud>(Rows);
    }
private:
    friend class DryShade;
    // Query only after Resolve with the same live ticket. Retain all
    // proposed juvenile footprints, including later vetoes by the owner.
    // Tilted shrubs and upright gap saplings use the complete radius
    // query in Thicket::Open, including the second 4 m bucket.
    // Crowded expands by the query plus .8 m for held juvenile discs.
    bool ClearFloor(const Regeneration& prior,const Thicket& brush,double x,double y,double r) const
    {
        return Ready() && Source==&brush && std::abs(x)<511. && std::abs(y)<511. &&
            r>0. && r<2.05 && !Thicket::Corridor(x,y,r) && brush.Open(prior,x,y,r) && !Crowded(x,y,r);
    }
public:
    std::size_t Bytes() const
    {
        return sizeof(*this)+Rows.capacity()*sizeof(Bud)+(Heads.capacity()+Next.capacity())*sizeof(Colonies::Link);
    }
};
}
