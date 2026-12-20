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

// Diagnostic only. Project a submitted fan into a reference 1920x1080
// image. Require its centre in frame and one pixel of extent on either
// axis. No raster, occlusion, motion blur or exposure inference.
struct Framing
{
    V Eye{},Forward{},Right{},Up{};
    double HalfWidth{};

    bool Contains(const std::array<Vertex,Stride>& fan) const
    {
        if (!(HalfWidth>0.)) return false;
        double left=0.,right=0.,top=0.,bottom=0.;
        for (int i=0;i<Stride;++i)
        {
            const V d=fan[i].Point-Eye;
            const auto dot=[=](V u){return d.X*u.X+d.Y*u.Y+d.Z*u.Z;};
            const double depth=dot(Forward);
            if (depth<=.1) return false;
            const double x=dot(Right)/depth,y=dot(Up)/depth;
            if (!i)
            {
                if (std::abs(x)>HalfWidth || std::abs(y)>HalfWidth*.5625) return false;
                left=right=x;
                top=bottom=y;
            }
            else
            {
                left=std::min(left,x);
                right=std::max(right,x);
                bottom=std::min(bottom,y);
                top=std::max(top,y);
            }
        }
        return std::max(right-left,top-bottom)*960.>=HalfWidth;
    }
};

// Island-local direction toward the existing sun. The native material
// still supplies actual surface lighting and shadowing. No emissive tint.
struct Sunbeam
{
    V Toward{0.,0.,1.};
    double Strength{.6};

    double Scatter(const Flake& f) const
    {
        return std::clamp(Strength*f.SunAccess,0.,1.);
    }
};

inline std::array<Vertex,Stride> Blade(const Flake& f,double scale,Sunbeam beam={},double tumble=1.)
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
    // Draw a convex bead with a short tapered trail along the actual flight.
    // No camera-facing geometry. The two side arcs keep the outline in profile.
    if (f.Type==Kind::Drop)
    {
        const double speed=std::sqrt(f.Velocity.Squared());
        const V up=speed>.01 ? f.Velocity*(-1./speed) : V{0.,0.,1.};
        const V width=up.Cross(std::abs(up.X)<.8 ? V{1.,0.,0.} : V{0.,1.,0.}).Unit();
        const V depth=up.Cross(width);
        const double r=f.Length*.5*scale;
        const double tail=r+std::min(.035,speed*.008)*scale;
        std::array<Vertex,Stride> bead;
        bead[0]={f.P+depth*r,depth,{.88,.93,.97}};
        for (int i=0;i<Rim;++i)
        {
            const double a=Tau*i/Rim,u=std::cos(a),v=std::sin(a);
            const double vertical=u>0. ? tail : r;
            const double x=v*(1.-.55*std::max(0.,u));
            const V radial=up*u+width*x;
            const V edge=up*(vertical*u)+width*(r*x);
            const double light=.64-.24*u+.17*v;
            bead[i+1]={f.P+edge,radial.Unit(),V{.55,.73,.84}*light};
        }
        return bead;
    }
    if (f.Type==Kind::Pollen || f.Type==Kind::Dust)
    {
        // A plump irregular pollen cluster or a narrow curling flake of
        // plant fibre. Opposing folds keep a profile as it rolls edge-on.
        const bool dry=f.Type==Kind::Dust;
        const double phase=f.PhaseRad+f.Age*(dry ? 3.7 : 2.6);
        const double tilt=.71*std::sin(phase);
        const V across{-std::sin(f.Angle),std::cos(f.Angle),0.};
        const V along{across.Y*std::cos(tilt),-across.X*std::cos(tilt),std::sin(tilt)};
        const V up=along.Cross(across);
        const double caught=beam.Scatter(f);
        const double incidence=std::abs(up.X*beam.Toward.X+up.Y*beam.Toward.Y+up.Z*beam.Toward.Z);
        const double lit=caught*(.37+.63*incidence);
        const V colour=dry ? V{.42,.33,.21}+V{.54,.56,.54}*lit :
                             V{.61,.32,.055}+V{.38,.47,.28}*lit;
        const double size=f.Length*scale;
        std::array<Vertex,Stride> fleck;
        fleck[0]={f.P+up*(size*.16),up,colour};
        for (int i=0;i<Rim;++i)
        {
            const double t=Tau*i/Rim;
            const double u=std::cos(t),v=std::sin(t);
            const double r=(i%2 ? .39 : .5)*(1.+.08*std::sin(t*3.+f.PhaseRad));
            const V side=along*u+across*(v*(dry ? .53 : .94));
            const double fold=dry ? .17*u*v-.06 : -.12+.065*std::cos(3.*t);
            fleck[i+1]={f.P+(side*r+up*fold)*size,(side+up*.54).Unit(),colour*(.72+.22*u)};
        }
        return fleck;
    }
    if (f.Type==Kind::Tuft)
    {
        // A hanging achene with alternating plumes curving up to a light rim.
        const double sway=.22*std::sin(4.*f.Age+f.PhaseRad);
        const V stem=V{-.19*f.Velocity.X+sway,-.19*f.Velocity.Y,1.}.Unit();
        const V a=stem.Cross({1.,0.,0.}).Unit(),b=stem.Cross(a);
        const double length=f.Length*scale;
        const double caught=beam.Scatter(f);
        std::array<Vertex,Stride> plume;
        plume[0]={f.P-stem*(.48*length),stem,{.29,.17,.063}};
        for (int i=0;i<Rim;++i)
        {
            const double theta=Tau*i/Rim+f.Angle;
            const V ray=a*std::cos(theta)+b*std::sin(theta);
            const double spread=i%2 ? .065 : .40+.05*std::sin(3.*theta);
            const V offset=ray*spread+stem*(i%2 ? .02 : .38+.09*std::cos(2.*theta));
            const double rim=.5+.5*(beam.Toward.X*ray.X+beam.Toward.Y*ray.Y+beam.Toward.Z*ray.Z);
            const V silk=V{.64,.55,.39}+V{.36,.43,.53}*(caught*(.54+.46*rim));
            plume[i+1]={f.P+offset*length,(stem+ray*.5).Unit(),silk*(i%2 ? .56 : 1.)};
        }
        return plume;
    }
    if (f.Type==Kind::Bee)
    {
        // A short, striped body with two swept wings. Fold at the bud.
        const V front{std::cos(f.Angle),std::sin(f.Angle),0.};
        const V side{-front.Y,front.X,0.};
        const double length=f.Length*scale;
        const double beat=.34+.43*std::sin(f.Age*67.+f.PhaseRad);
        const bool perched=(f.P-f.Anchor).Squared()<.0009 && !f.Lifted;
        constexpr V rim[Rim]={{.5,0.},{.42,.17},{.19,.19},{.14,.67},{-.18,.76},{-.24,.55},{-.14,.2},{-.4,.16},
                              {-.53,0.},{-.4,-.16},{-.14,-.2},{-.24,-.55},{-.18,-.76},{.14,-.67},{.19,-.19},{.42,-.17}};
        std::array<Vertex,Stride> body;
        body[0]={f.P+f.Up*(.16*length),f.Up,{.54,.27,.033}};
        for (int i=0;i<Rim;++i)
        {
            auto q=rim[i];
            const bool wing=std::abs(q.Y)>.4;
            if (wing)
            {
                q.Z=std::abs(q.Y)*(perched ? .28 : beat);
                if (perched) {q.Y*=.42;q.X-=.24;}
            }
            const V ink=wing ? V{.57,.53,.39} : i==7 || i==9 ? V{.78,.39,.045} : V{.04,.026,.013};
            body[i+1]={f.P+(front*q.X+side*q.Y+f.Up*q.Z)*length,(f.Up+side*q.Y).Unit(),ink};
        }
        return body;
    }
    const bool air=f.State==Phase::Air,needle=f.Type==Kind::Needle,seed=f.Type==Kind::Samara;
    const V flat{std::cos(f.Angle),std::sin(f.Angle),0.};
    const V side=f.Up.Cross(flat).Unit();
    const V along=side.Cross(f.Up);
    const double phase=f.PhaseRad+f.Age*(5.+f.Tint*2.);
    const double bank=air ? tumble*(seed ? .42 : 1.36*std::sin(phase)+.45*std::sin(phase*2.)) : 0.;
    const double pitch=air ? tumble*(seed ? -.21 : .67*std::cos(phase*.84)) : 0.;
    const V axis=along*std::cos(pitch)+f.Up*std::sin(pitch);
    const V across=side*std::cos(bank)+axis.Cross(side)*std::sin(bank);
    const V normal=axis.Cross(across);
    const V tint=needle ? V{.15,.079,.021} : seed ? V{.47,.32,.11} :
                 f.Type==Kind::Birch ? V{.49,.35,.048} : V{.36,.129,.034};
    const V pigment=f.Type==Kind::Twig ? V{.115,.052,.018} :
                    f.Type==Kind::Gnat ? V{.057,.037,.015} :
                    f.Type==Kind::Grit ? V{.17,.128,.087} :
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
            const double width=.47;
            const double aspect=f.Type==Kind::Gnat ? .44 : 1.;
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
