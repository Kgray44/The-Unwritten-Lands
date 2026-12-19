#pragma once
#include "Uplands.h"

namespace Terra::Valley::Ravines
{
// A fresh 205 study, never a replacement for Uplands. Local physical
// heights, rock and drainage all enter the same 4 m world before carving.
constexpr Coast::U32 Producer=0x54530105u;
constexpr Coast::U32 Signature=0x2d098083u;

inline constexpr bool Accepts(const Coast::Field& f,int version)
{
    return f.Seed==205 && f.Radius==Half && f.Relief==84. && version==Recipe;
}
inline constexpr bool Matches(const Coast::Field& f,int version,Coast::U32 producer,Coast::U32 digest)
{
    return Accepts(f,version) && producer==Producer && digest==Signature;
}

namespace Wall
{
constexpr int West=8,East=140,South=16,North=56;
constexpr int Columns=(East-West)/Step+1,Rows=(North-South)/Step+1;
constexpr bool Inside(int k)
{
    return k>=0 && X(k)>=West && X(k)<=East && Y(k)>=South && Y(k)<=North;
}
// Temporary routing labels and transport limits for the 34 x 11 samples.
struct Draw
{
    int Outlet;
    double BudgetCm,StorageM;
};
struct Face
{
    std::array<Draw,Columns*Rows> Cells{};
    Draw& At(int k) { return Cells[((Y(k)-South)/Step)*Columns+(X(k)-West)/Step]; }
    Erosion::Grid Window=Erosion::Grid(25);
};

template<class Visit>
inline void Each(const Visit& visit)
{
    for (int y=South;y<=North;y+=Step)
    for (int x=West;x<=East;x+=Step) visit(Index(128+x/Step,128+y/Step));
}

// Reuse the actual receiver test on the nine stencils that read this
// vertex. In particular the far diagonal depends on the two intervening
// corners. Exterior edges and each exit's contributing area are fixed.
// Interior flow may converge differently within the same small basin.
inline bool RetainsOutlets(const World& w,const Erosion::Grid& g,int at,Face& face)
{
    auto& window=face.Window;
    for (int j=-2;j<=2;++j)
    for (int i=-2;i<=2;++i) window[12+j*5+i].Z=g[at+j*Width+i].Z;
    Erosion::Route<5,true>(window);
    for (int j=-1;j<=1;++j)
    for (int i=-1;i<=1;++i)
    {
        const int k=at+j*Width+i;
        const int d=window[12+j*5+i].To;
        const int row=d>1?1:d< -1?-1:0;
        const int next=k+d+row*(Width-5);
        if (!d) return false;
        if (!Inside(k))
        {
            if (next!=w.Nodes[k].Receiver) return false;
        }
        else if (face.At(k).Outlet!=(Inside(next)?face.At(next).Outlet:next)) return false;
    }
    return true;
}

// The bench is the exposed lip of a resistant bed. Joint corridors
// remove more of it where a converging draw cuts across the section.
// Dip and oblique strike are shared with the rock material, in metres.
inline void Weather(const World& w,const Erosion::Cell& c,int k,Draw& draw)
{
    using Coast::Ramp;
    const auto& f=w.Field;
    const double x=X(k),y=Y(k),z=.01*c.Z;
    const double joint=x+.32*y-.17*z;
    const double warp=f.Noise(x,y,26.,8601);
    const double weakness=std::abs(f.Noise(joint+4.5*warp,y*.26,19.,8602)-.34);
    const double rift=1.-Ramp(.01,.19,weakness);
    const double dip=z-.118*y+.09*x+1.6*warp;
    const double bed=(dip-.8)/18.;
    const double t=bed-std::floor(bed);
    const double lip=Ramp(.12,.36,t)*(1.-Ramp(.47,.92,t));
    const double power=Ramp(16.,208.,w.Nodes[k].AreaM2);
    const double erodible=1.-.55*c.Shape.Hardness;
    const double flank=Ramp(4.,36.,x)*(1.-Ramp(108.,144.,x))*Ramp(12.,24.,y)*
        (1.-Ramp(40.,60.,y))*Ramp(11.,22.,z);
    const int to=w.Nodes[k].Receiver;
    const double grade=(z-.01*w.HeightCm(to))/std::hypot(x-X(to),y-Y(to));
    const double strength=flank*Ramp(.36,1.2,grade);
    draw.StorageM=(1.35+2.35*strength)*(.06+.94*(1.-rift)*(.38+.62*(1.-lip)));
    draw.BudgetCm=std::round(100.*strength*erodible*(.12+6.5*lip+7.*rift*(.35+.65*power)));
}

// Check the full line across each crossed triangle. A fan can spill
// onto the adjacent apron only if each intervening edge is lower. For
// a one-column run of up to three rows the intersections are the lattice rows and the
// diagonals x+y=integer, ordered along the segment.
inline bool Falls(const Erosion::Grid& g,int k,int dest)
{
    const int dx=(X(dest)-X(k))/Step,dy=(Y(dest)-Y(k))/Step;
    if (std::abs(dx)>1 || std::abs(dy)>3) return false;
    // 12 is divisible by each possible denominator |dx|, |dy|, |dx+dy|.
    // Interpolate in exact twelfths to avoid a rounding tie on an edge.
    double last=12.*g[k].Z;
    for (int step=1;step<=12;++step)
    {
        const int u=step*dx,v=step*dy;
        if (step<12 && u%12 && v%12 && (u+v)%12) continue;
        const int i=(12+u)/12-1,j=(36+v)/12-3;
        const int a=u-i*12,b=v-j*12;
        const int p=k+i+j*Width;
        const double z=std::abs(12-a-b)*g[p+(a+b>12?Width+1:0)].Z+
            std::min(a,12-b)*g[p+1].Z+std::min(b,12-a)*g[p+Width].Z;
        if (z>=last) return false;
        last=z;
    }
    return true;
}

// After conditioning, Z and the remaining removal budget are integral
// centimetres. Transport a parcel down the original draw. A failed
// trial leaves both endpoints alone. Count the rock broken after loose
// sediment has gone, and retain the coarse fraction as actual talus.
inline bool Transfer(World& w,Erosion::Grid& g,int k,int dest,Face& face)
{
    auto& a=g[k];
    auto& b=g[dest];
    const double run=std::hypot(X(dest)-X(k),Y(dest)-Y(k));
    const double drop=a.Z-b.Z;
    if (drop<=0.) return false;
    const bool slide=drop>100.*Profile{}.Repose*run;
    const double capacity=slide?.19*(drop-100.*Profile{}.Repose*run):.07*drop;
    const double limit=std::floor(100.*(face.At(dest).StorageM-b.Mobile));
    const double request=std::floor(std::min({face.At(k).BudgetCm,capacity,limit,55.}));
    if (request<3. || !Falls(g,k,dest)) return false;
    for (double cm=request;cm>=3.;cm=std::floor(cm*.5))
    {
        a.Z-=cm;
        b.Z+=cm;
        if (Falls(g,k,dest) && RetainsOutlets(w,g,k,face) && RetainsOutlets(w,g,dest,face))
        {
            const double moved=.01*cm,loose=std::min(moved,a.Mobile);
            a.Mobile-=loose;
            a.Talus-=std::min(a.Talus,loose);
            a.Scour+=moved-loose;
            face.At(k).BudgetCm-=cm;
            b.Mobile+=moved;
            if (slide) b.Talus+=moved;
            (slide?w.Cost.ThermalM3:w.Cost.HydraulicM3)+=moved*Step*Step;
            return true;
        }
        a.Z+=cm;
        b.Z-=cm;
    }
    return false;
}

inline bool Erode(World& w,Erosion::Grid& g)
{
    Face face;
    Each([&](int k){
        int gate=k;
        while (Inside(gate)) gate=w.Nodes[gate].Receiver;
        face.At(k).Outlet=gate;
        Weather(w,g[k],k,face.At(k));
    });
    // Retain the original fall lines as provenance, even if a later
    // parcel finds a shorter path to the same outlet. Alternate the
    // short and long runs so shelves trap part of the debris.
    for (int step=0;step<10;++step)
        Each([&](int k){
            if (face.At(k).BudgetCm<3.) return;
            int dest=w.Nodes[k].Receiver;
            for (int hop=1;hop<=3 && Inside(dest);++hop)
            {
                const int next=w.Nodes[dest].Receiver;
                if (hop>=1+step%2 || !Inside(next))
                {
                    if (Transfer(w,g,k,dest,face)) break;
                    if (std::abs(Y(k)-Y(dest))>=Step)
                    {
                        const int side=(step%4<2?1:-1);
                        if (Inside(dest+side) && Transfer(w,g,k,dest+side,face)) break;
                    }
                }
                dest=next;
            }
        });
    bool ok=true;
    Each([&](int k){
        ok&=RetainsOutlets(w,g,k,face);
        if (g[k].Z!=w.Nodes[k].Cm)
        {
            auto surface=g[k].Base;
            surface.FloorM=.01*g[k].Z;
            g[k].Shape=Region(w.Field,X(k),Y(k),surface);
        }
    });
    return ok;
}
}

inline World Generate(const Coast::Field& field)
{
    if (!Accepts(field,Recipe)) return {};
    const auto plan=Uplands::Describe(field.Seed);
    Erosion::Grid grid(Count);
    for (int k=0;k<Count;++k) Uplands::Shape::Sample(grid[k],plan,field,X(k),Y(k));
    World w;
    w.Field=field;
    w.Producer=Producer;
    for (int phase=0;phase<2;++phase)
    {
        Erosion::Drain<Width>(grid);
        for (int i=0;i<2;++i) Erosion::Move<Width,Step>(grid,Profile{},false,w.Cost);
        for (int i=0;i<2;++i) Erosion::Move<Width,Step>(grid,Profile{},true,w.Cost);
    }
    w.Nodes.resize(Count);
    w.Cost.ScratchBytes=Count*(sizeof(Erosion::Cell)+sizeof(int)*3+1);
    w.Cost.TileBytes=w.Nodes.capacity()*sizeof(Node);
    // Connect returns conditioned integral centimetres. Keep that unit
    // until every accepted transfer has been accounted for.
    if (!Detail::Connect(w,grid)) return {};
    auto digest=[&](){
        auto d=Coast::Scramble(field.Seed^Recipe);
        for (const auto& n:w.Nodes) d=Coast::Scramble(d^Coast::U32(n.Cm));
        return d;
    };
    if (digest()!=0x1d843395u || !Wall::Erode(w,grid)) return {};
    for (auto& c:grid)
    {
        c.Z*=.01;
        w.Cost.BalanceErrorM3+=(c.Mobile-c.Scour)*Step*Step;
    }
    const double fill=w.FillM3;
    std::fill(w.Nodes.begin(),w.Nodes.end(),Node{});
    if (!Detail::Connect(w,grid) || w.FillM3!=fill) return {};
    w.Digest=digest();
    if (w.Digest!=Signature) return {};
    w.Course=Coast::TraceCreek(field,DrainageVersion,true,[&](int k){return w.HeightCm(k);});
    if (w.Course.Count<2) return {};
    Detail::Fields(w,grid);
    return w;
}
}
