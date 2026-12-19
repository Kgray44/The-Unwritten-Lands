#pragma once
#include "Drift.h"

namespace Verdant::Zephyr
{
// One folded fan per slot, with the vein raised above the two sides.
// Clockwise in UE when viewed from the upper surface. The material is two-sided.
inline constexpr int Rim=16,Stride=Rim+1;
struct Vertex { V Point,Normal,RGB; };

inline double Visibility(const Flake& f,V eye)
{
    const double d2=(f.P-eye).Squared();
    const double farM=Reach(f.Type);
    return Coast::Ramp(.04,.18,d2)*(1.-Coast::Ramp(.49*farM*farM,farM*farM,d2))*
           Coast::Ramp(0.,f.ArrivedByWater ? .7 : .16,f.Age)*Coast::Ramp(0.,1.1,f.Life-f.Age);
}

struct DrawList
{
    struct Item { unsigned Slot{}; double Scale{},Score{}; };
    std::array<Item,Pool::Budget> Items{};
    unsigned Count{};

    DrawList(const Pool& pool,V eye,unsigned budget)
    {
        for (unsigned i=0;i<pool.Slots.size();++i)
        {
            const auto& f=pool.Slots[i];
            if (!f.Active()) continue;
            const double scale=Visibility(f,eye);
            if (scale<.01) continue;
            // At reduced settings keep nearby motion before resting litter.
            // Stable slot order on ties. Full budget never needs a sort.
            const double score=(f.State==Phase::Rest ? 0. : 1.)+scale/(1.+(f.P-eye).Squared());
            unsigned j=Count;
            if (budget<Pool::Budget)
            {
                while (j && score>Items[j-1].Score)
                {
                    if (j<budget) Items[j]=Items[j-1];
                    --j;
                }
            }
            if (j<budget) Items[j]={i,scale,score};
            if (Count<budget) ++Count;
        }
    }
};

inline std::array<Vertex,Stride> Blade(const Flake& f,double scale)
{
    constexpr V Maple[Rim]={
        {.55,0.},{.24,.105},{.31,.28},{.08,.224},{.14,.48},{-.09,.38},{-.14,.18},{-.29,.26},
        {-.45,0.},{-.27,-.23},{-.15,-.17},{-.08,-.37},{.16,-.46},{.086,-.21},{.32,-.27},{.25,-.09}};
    constexpr V Birch[Rim]={
        {.56,0.},{.28,.11},{.23,.18},{.13,.19},{.04,.28},{-.09,.27},{-.15,.31},{-.32,.19},
        {-.44,0.},{-.33,-.16},{-.16,-.29},{-.08,-.24},{.04,-.27},{.14,-.18},{.24,-.18},{.29,-.10}};
    constexpr V Wing[Rim]={
        {.58,0.},{.51,.103},{.32,.16},{.16,.159},{0.,.13},{-.16,.085},{-.27,.076},{-.37,.055},
        {-.42,0.},{-.4,-.058},{-.28,-.074},{-.15,-.054},{0.,-.049},{.14,-.047},{.32,-.043},{.48,-.03}};
    const bool air=f.State==Phase::Air,needle=f.Type==Kind::Needle,seed=f.Type==Kind::Samara;
    const V flat{std::cos(f.Angle),std::sin(f.Angle),0.};
    const V side=f.Up.Cross(flat).Unit();
    const V along=side.Cross(f.Up);
    const double phase=f.PhaseRad+f.Age*(5.+f.Tint*2.);
    const double bank=air ? (seed ? .42 : 1.36*std::sin(phase)+.45*std::sin(phase*2.)) : 0.;
    const double pitch=f.Type==Kind::Drop ? 1.57 : air ? (seed ? -.21 : .67*std::cos(phase*.84)) : 0.;
    const V axis=along*std::cos(pitch)+f.Up*std::sin(pitch);
    const V across=side*std::cos(bank)+axis.Cross(side)*std::sin(bank);
    const V normal=axis.Cross(across);
    const V tint=needle ? V{.15,.079,.021} : seed ? V{.47,.32,.11} :
                 f.Type==Kind::Birch ? V{.49,.35,.048} : V{.36,.129,.034};
    const V pigment=f.Type==Kind::Twig ? V{.115,.052,.018} :
                    f.Type==Kind::Drop ? V{.49,.62,.66} :
                    f.Type==Kind::Gnat ? V{.057,.037,.015} :
                    f.Type==Kind::Grit ? V{.17,.128,.087} :
                    f.Type==Kind::Tuft ? V{.74,.71,.58} :
                    f.Type>=Kind::Pollen ? V{.58,.432,.16} :
                    tint*(1.-f.Tint)+V{.16,.213,.038}*f.Tint;
    std::array<Vertex,Stride> out;
    out[0]={f.P+normal*(scale*f.Length*.042),normal,pigment*1.23};
    for (int i=0;i<Rim;++i)
    {
        V q=seed ? Wing[i] : f.Type==Kind::Maple ? Maple[i] : Birch[i];
        if (needle) q.Y*=.16;
        if (f.Type==Kind::Twig)
        {
            const double a=Tau*i/Rim;
            q={.5*std::cos(a),.032*std::sin(a)*(1.+.26*std::cos(a)),0.};
        }
        if (f.Type>=Kind::Drop)
        {
            const double a=Tau*i/Rim;
            const double width=f.Type==Kind::Tuft ? (i%2 ? .12 : .5) : .47;
            const double aspect=f.Type==Kind::Drop ? .33 : f.Type==Kind::Gnat ? .44 : 1.;
            q={width*std::cos(a),aspect*width*std::sin(a),0.};
        }
        const double curl=.21*q.Y*q.Y+.048*q.X*q.X;
        const V offset=axis*q.X+across*q.Y+normal*curl;
        const double light=seed && q.X<-.2 ? .4 : .83+.25*q.X+.18*q.Y;
        out[i+1]={f.P+offset*(scale*f.Length),(normal+across*(q.Y*.29)).Unit(),pigment*light};
    }
    return out;
}
}
