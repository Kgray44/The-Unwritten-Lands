#pragma once
#include "Outcrop.h"

namespace Terra::Crest
{
// Presentation only. The south edge of the first Windward shelf is
// the toe of this window. The two skirts meet entirely below ground.
constexpr int X0=48,Y0=-112,Columns=6,Rows=5,Steps=24;
constexpr int W=Columns*Steps+1,H=Rows*Steps+1;
constexpr double Pitch=4./Steps,Margin=.25,Taper=.90;
static_assert(Margin*Margin>2.*Pitch*Pitch && Y0+4*Rows==Outcrop::Y0);

struct Masks
{
    std::array<Outcrop::Disk,Outcrop::MaxExclusions> Items{};
    int Count=0;
    bool Valid=true;
    void Add(double x,double y,double radius)
    {
        if (!Valid) return;
        if (Count<0 || Count>Outcrop::MaxExclusions || !std::isfinite(x) || !std::isfinite(y) ||
            !std::isfinite(radius) || radius<=0.)
        {
            Valid=false;
            return;
        }
        const double dx=x-std::clamp(x,double(X0),double(X0+4*Columns));
        const double dy=y-std::clamp(y,double(Y0),double(Y0+4*Rows));
        const double limit=radius+Margin+Taper;
        if (dx*dx+dy*dy>limit*limit) return;
        if (Count==Outcrop::MaxExclusions) { Valid=false; return; }
        Items[Count++]={x,y,radius};
    }
};

// The 1 m bake supplies mineral and weathering weights only. The 4 m
// stock support and all masks come from the current island at install.
inline constexpr Coast::U32 FieldMap[]={
#include "CrestField.inl"
};
constexpr int Width=4*Columns+1;
static_assert(std::size(FieldMap)==Width*(4*Rows+1));
using Supports=std::array<double,(Columns+1)*(Rows+1)>;
using FallLines=std::array<double,std::size(FieldMap)>;

// Track the X intercept at the middle contour in metres. Moving one
// metre at a time, backtrace across the actual v7 triangles to the
// preceding row. Extend the last face at a lateral boundary instead
// of collapsing the width of a rib. No flow or bed is changed here.
inline FallLines Trace(const Supports& floor)
{
    constexpr int stride=Columns+1,centre=Rows*2;
    FallLines lines{};
    for (int i=0;i<Width;++i) lines[i+centre*Width]=i;
    for (int dir:{-1,1})
    for (int n=1;n<=centre;++n)
    {
        const int j=centre+dir*n;
        const int prev=(j-dir)*Width;
        for (int i=0;i<Width;++i)
        {
            const double y=(j-.5*dir)*.25;
            const int col=std::min(i/4,Columns-1),row=int(y);
            const int k=col+row*stride;
            const bool upper=i*.25-col+y-row>1.;
            const double dx=upper ? floor[k+stride+1]-floor[k+stride] : floor[k+1]-floor[k];
            const double dy=upper ? floor[k+stride+1]-floor[k+1] : floor[k+stride]-floor[k];
            const double source=i-dir*dx/dy;
            const int a=std::clamp(int(std::floor(source)),0,Width-2);
            lines[i+j*Width]=Coast::Mix(lines[prev+a],lines[prev+a+1],source-a);
        }
    }
    return lines;
}

struct Stratum { double Quartz=0.,Scour=0.,Talus=0.,Area=0.,AcrossM=0.; };
inline Stratum At(int i,int j,const FallLines& lines)
{
    const int a=std::min(i/(Steps/4),Columns*4-1),b=std::min(j/(Steps/4),Rows*4-1);
    const double u=i*Pitch-a,v=j*Pitch-b;
    const int k=a+b*Width;
    Stratum s;
    auto add=[&](int index,double w)
    {
        const auto m=FieldMap[index];
        s.Quartz+=w*double((m>>24)==0);
        s.Scour+=w*((m>>16)&255u);
        s.Talus+=w*((m>>8)&255u);
        s.Area+=w*(m&255u);
        s.AcrossM+=w*lines[index];
    };
    if (u+v<=1.) add(k,1.-u-v);
    else add(k+Width+1,u+v-1.);
    add(k+1,std::min(u,1.-v));
    add(k+Width,std::min(v,1.-u));
    return s;
}

inline Outcrop::Point Rib(const Coast::Field& f,double x,double y,double z,const Stratum& rock,
                          double clearance)
{
    using Coast::Ramp;
    using Coast::Mix;
    const double fold=f.Noise(x,y,4.8,7241);
    const double flaw=f.Noise(x,y,1.25,7242);
    const double grit=f.Noise(x,y,.37,7243);
    const double hard=Ramp(.1,.9,rock.Quartz);
    const double scour=Ramp(20.,154.,rock.Scour);
    const double debris=Ramp(30.,155.,rock.Talus);
    const double run=Ramp(5.,18.,rock.Area);
    // Three staggered spurs follow the dip. A resistant quartzite cap
    // extends past the eroded slate. Two gulches separate the spurs.
    const double d=y+102.,u=rock.AcrossM-12.+1.03*fold+.57*flaw;
    const double left=std::max(std::abs(u+6.4)-2.55,std::abs(d-2.1)*.51-3.55);
    const double spine=std::max(std::abs(u-.55)-3.2+.62*std::sin(.52*d),std::abs(d+.4)*.55-4.8);
    const double right=std::max(std::abs(u-7.6)-2.38,std::abs(d+2.5)*.58-3.73);
    // Sweep the eastern spur back to the foot through the opening
    // between a scarp and the two existing boulders.
    const double toe=std::max(std::abs(x-64.55+.89*(y+96.)+.58*fold)-2.26,
                              std::abs(y+96.)*.77-3.34);
    const double edge=std::min({left,spine,right,toe})+.57*run+.39*debris-.46*hard-.40*scour;
    const double chip=.51*flaw+.31*grit;
    const double limit=std::min({x-X0,X0+4*Columns-x,y-Y0,Y0+4*Rows-y});
    const double skirt=Ramp(0.,1.45,limit)*Ramp(0.,Taper,clearance);
    const double shape=skirt*(1.-Ramp(-1.12,.66,edge+chip));
    // Buried neighbours still supply normals at the live edges. Keep
    // their exact height and tint without evaluating invisible joints.
    const double dust=.121+.021*grit+.024*debris;
    if (shape==0.) return {x,y,z-.032,-.032,float(dust),float(.97*dust),float(.90*dust),0.f};
    // Same tilted strata as the lower shelf, offset short joints at
    // each parting. Concentrated runoff cuts into the softer faces.
    const double p=z-.118*y+.13*fold+.048*flaw;
    const double line=p+.29*std::sin(1.16*p)+.09*std::sin(2.6*p);
    const int layer=int(std::floor(line));
    const double t=line-layer;
    const double tone=Coast::Unit(f.Seed,layer,0,7244);
    const double shear=(x+.32*y-.17*z+.25*flaw)/3.74+.23*tone;
    const double split=std::abs(shear-std::round(shear));
    const double joint=Ramp(.005,.074,split);
    const double cleft=Ramp(.008,.21,t)*(1.-Ramp(.71,1.,t))*joint;
    const double strength=std::clamp(.68+.20*hard+.16*tone-.24*run-.20*debris+.10*grit,.13,1.);
    const double lift=Mix(-.032,.003+strength*(.044*cleft+.002*scour),
                          shape*(.65+.35*joint));
    const double alpha=Ramp(0.,.013,lift)*Ramp(.35,.93,shape);
    const double mineral=hard*(.68+.32*tone);
    const double vein=Ramp(.76,.98,tone)*Ramp(.08,.21,t)*(1.-Ramp(.21,.42,t));
    const double patina=(.59+.41*cleft)*(.88+.21*tone+.14*grit-.22*run+.14*scour);
    return {x,y,z+lift,lift,float(Mix(dust,patina*(.122+.102*mineral+.045*debris)+.118*vein,alpha)),
        float(Mix(.97*dust,patina*(.119+.076*mineral+.018*debris)+.109*vein,alpha)),
        float(Mix(.90*dust,patina*(.111+.049*mineral)+.098*vein,alpha)),float(alpha)};
}

template<class ReadDry>
Outcrop::Skin Build(const Coast::Field& f,int recipe,Coast::U32 digest,int authored,bool cleared,
                    const Masks& masks,const ReadDry& readDry)
{
    if (!cleared || authored!=1 || recipe!=7 || digest!=Outcrop::Windward || f.Seed!=1166 ||
        f.Radius!=512. || f.Relief!=84. || !masks.Valid || masks.Count<0 ||
        masks.Count>Outcrop::MaxExclusions) return {};
    for (int i=0;i<masks.Count;++i)
    {
        const auto& d=masks.Items[i];
        if (!std::isfinite(d.X) || !std::isfinite(d.Y) || !(d.Radius>0.) || !std::isfinite(d.Radius))
            return {};
    }
    constexpr int stride=Columns+1;
    Supports floor{};
    for (int j=0;j<=Rows;++j)
    for (int i=0;i<=Columns;++i)
    {
        const double x=X0+i*4,y=Y0+j*4;
        auto& z=floor[i+j*stride];
        if (!readDry(x,y,z) || !(z>18.) || std::abs(z-Coast::TerrainHeight(f,recipe,x,y))>.0001)
            return {};
    }
    // Check a live interior sample on each original face as well as
    // the vertices. Refuse a changed split, refined bed or wet support.
    for (int j=0;j<Rows;++j)
    for (int i=0;i<Columns;++i)
    for (int q:{1,3})
    {
        const int k=i+j*stride;
        const double expected=.5*floor[k+(q==3?stride+1:0)]+.25*(floor[k+1]+floor[k+stride]);
        double z=0.;
        if (!readDry(X0+4*i+q,Y0+4*j+q,z) || !(std::abs(z-expected)<=.0001)) return {};
    }
    for (int k=0;k<Rows*stride;++k)
        if (!(floor[k]-floor[k+stride]>2.)) return {};
    const auto lines=Trace(floor);
    Outcrop::Skin skin;
    skin.Points.reserve(W*H);
    skin.Faces.reserve((W-1)*(H-1)*6);
    const auto emit=[&](int a,int b,int c)
    {
        if (std::max({skin.Points[a].Offset,skin.Points[b].Offset,skin.Points[c].Offset})>0.)
            skin.Faces.insert(skin.Faces.end(),{a,b,c});
    };
    for (int j=0;j<H;++j)
    for (int i=0;i<W;++i)
    {
        const int a=std::min(i/Steps,Columns-1),b=std::min(j/Steps,Rows-1),k=a+b*stride;
        const double u=double(i)/Steps-a,v=double(j)/Steps-b;
        const double z=u+v<=1.
            ? floor[k]*(1.-u-v)+floor[k+1]*u+floor[k+stride]*v
            : floor[k+stride+1]*(u+v-1.)+floor[k+1]*(1.-v)+floor[k+stride]*(1.-u);
        const double x=X0+i*Pitch,y=Y0+j*Pitch;
        double gap=Taper;
        for (int n=0;n<masks.Count;++n)
        {
            const auto& disk=masks.Items[n];
            const double dx=x-disk.X,dy=y-disk.Y,r=disk.Radius+Margin;
            if (dx*dx+dy*dy<(gap+r)*(gap+r)) gap=std::min(gap,std::sqrt(dx*dx+dy*dy)-r);
            if (gap<=0.) break;
        }
        if (gap<=0.) skin.Points.push_back({x,y,z-.032,-.032,.12f,.116f,.108f,0.f});
        else skin.Points.push_back(Rib(f,x,y,z,At(i,j,lines),gap));
        if (!i || !j) continue;
        const int n=j*W+i;
        emit(n-W-1,n-1,n-W);
        emit(n-W,n-1,n);
    }
    return skin;
}
}
