#pragma once
#include "Regions.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "TerrainAccess.h"
#endif
#include "../../CoastCreek.h"
#include <queue>
#include <utility>

namespace Terra::Valley
{
// Candidate only. Core owns new-world admission, authority, bed carving,
// saves and recipe selection. Never substitute this grid for loaded v7.
constexpr Coast::U32 Revision=0x54530101u;
constexpr Coast::U32 CoveRevision=0x54530103u;
constexpr int Recipe=8, DrainageVersion=7, Step=4, Width=257, Half=512, Count=Width*Width;
constexpr int X(int k){return (k%Width-128)*Step;}
constexpr int Y(int k){return (k/Width-128)*Step;}
constexpr int Index(int i,int j){return i+j*Width;}

struct Site
{
    double ElevationM=0.,NormalX=0.,NormalY=0.,NormalZ=1.,SlopeRad=0.,CurvaturePerM=0.;
    std::optional<double> AspectRad;
    // Appearance and habitat proxies in [0,1]. Soil is available cover,
    // not physical bearing strength. Moisture is unrelated to live rain.
    double Moisture=0.,Exposure=0.,Bedrock=0.,Soil=0.,Hardness=0.,TemperatureC=0.;
    double SedimentM=0.,ScourM=0.,TalusM=0.,AreaM2=0.,CoastM=0.,ChannelM=0.,WaterM=0.;
    Rock Geology=Rock::Slate;
    Cover Substrate=Cover::Soil;
    bool operator==(const Site&) const=default;
};

struct MaterialSample
{
    double Hardness,Bedrock,Moisture,TalusM,SedimentM;
};

struct Node
{
    int Cm=0,Receiver=-1,AreaM2=0;
    float CoastM=0.,ChannelM=0.,Hardness=0.,SedimentM=0.,TalusM=0.,ScourM=0.;
    float Curvature=0.,Moisture=0.,Exposure=0.,Bedrock=0.,Soil=0.;
    Rock Geology=Rock::Slate;
    Cover Substrate=Cover::Soil;
    bool operator==(const Node&) const=default;
};

namespace Detail
{
inline double RouteDistance(const Coast::CreekRoute& route,double x,double y);
}

struct World
{
    Coast::Field Field{};
    Coast::U32 Digest=0;
    std::vector<Node> Nodes;
    Coast::CreekRoute Course{};
    BakeCost Cost{};
    double FillM3=0.;
    Coast::U32 Producer=Revision;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    std::shared_ptr<const Terrain::Contacts> TrialFloor;
#endif
    bool Valid() const {return Nodes.size()==Count && Digest && Course.Count>1;}
    double HeightCm(int k) const {return Nodes[k].Cm;}

private:
    struct Triangle
    {
        const Node& A;
        const Node& B;
        const Node& C;
        double Wa,Wb,Wc;
        bool Far;
    };

    // Shared diagonal and edge weights, after finite domain validation.
    Triangle Locate(double x,double y) const
    {
        const double u=(x+Half)/Step,v=(y+Half)/Step;
        const int i=std::min(int(u),Width-2),j=std::min(int(v),Width-2);
        const double s=u-i,t=v-j;
        const bool oppositeCorner=s+t>1.;
        const int k=Index(i,j);
        return {Nodes[k+(oppositeCorner?Width+1:0)],Nodes[k+1],Nodes[k+Width],
                std::abs(1.-s-t),std::min(s,1.-t),std::min(t,1.-s),oppositeCorner};
    }

public:
    // Ground material UVs need no face normals, aspect or channel search.
    std::optional<MaterialSample> MaterialAt(double x,double y) const
    {
        if (!Valid() || !(x>=-Half && x<=Half && y>=-Half && y<=Half)) return {};
        const auto [a,b,c,wa,wb,wc,oppositeCorner]=Locate(x,y);
        const auto blend=[&](auto member){return wa*(a.*member)+wb*(b.*member)+wc*(c.*member);};
        return MaterialSample{blend(&Node::Hardness),blend(&Node::Bedrock),
            blend(&Node::Moisture),blend(&Node::TalusM),blend(&Node::SedimentM)};
    }

    // Appearance only. Reuse the canonical triangle without searching the
    // entire creek for a distance neither ground material consumes. Detailed
    // trial floors have their own adjustments and must use the full query.
    struct PaintSample { MaterialSample Ground; double ElevationM,SlopeRad; };
    std::optional<PaintSample> PaintAt(double x,double y) const
    {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (TrialFloor) return {};
#endif
        if (!Valid() || !(x>=-Half && x<=Half && y>=-Half && y<=Half)) return {};
        const auto [a,b,c,wa,wb,wc,oppositeCorner]=Locate(x,y);
        const auto blend=[&](auto member){return wa*(a.*member)+wb*(b.*member)+wc*(c.*member);};
        const double east=.01*(oppositeCorner?a.Cm-c.Cm:b.Cm-a.Cm)/Step;
        const double north=.01*(oppositeCorner?a.Cm-b.Cm:c.Cm-a.Cm)/Step;
        return PaintSample{{blend(&Node::Hardness),blend(&Node::Bedrock),blend(&Node::Moisture),
            blend(&Node::TalusM),blend(&Node::SedimentM)},.01*blend(&Node::Cm),std::atan(std::hypot(east,north))};
    }

    // Single canonical cell also at shared vertices. Interpolate continuous
    // fields on Island's actual diagonal. The dominant corner owns classes.
    std::optional<Site> At(double x,double y) const
    {
        if (!Valid() || !(x>=-Half && x<=Half && y>=-Half && y<=Half)) return {};
        const auto [a,b,c,wa,wb,wc,oppositeCorner]=Locate(x,y);
        const auto& dominant=wa>=wb && wa>=wc?a:wb>=wc?b:c;
        auto blend=[&](auto member){return wa*(a.*member)+wb*(b.*member)+wc*(c.*member);};
        Site p;
        p.ElevationM=.01*blend(&Node::Cm);
        const double east=.01*(oppositeCorner?a.Cm-c.Cm:b.Cm-a.Cm)/Step;
        const double north=.01*(oppositeCorner?a.Cm-b.Cm:c.Cm-a.Cm)/Step;
        const double grade=std::hypot(east,north);
        p.NormalZ=1./std::sqrt(1.+grade*grade);
        p.NormalX=-east*p.NormalZ; p.NormalY=-north*p.NormalZ;
        p.SlopeRad=std::atan(grade);
        if (grade>1.e-10) p.AspectRad=std::atan2(-north,-east);
        p.CurvaturePerM=blend(&Node::Curvature);
        p.AreaM2=blend(&Node::AreaM2);
        p.Geology=dominant.Geology;
        p.Substrate=dominant.Substrate;
        p.Moisture=blend(&Node::Moisture);
        p.Exposure=blend(&Node::Exposure);
        p.Hardness=blend(&Node::Hardness);
        p.Bedrock=blend(&Node::Bedrock);
        p.Soil=blend(&Node::Soil);
        p.TemperatureC=13.-.0065*p.ElevationM+.9*p.NormalY;
        p.TalusM=blend(&Node::TalusM); p.ScourM=blend(&Node::ScourM);
        p.SedimentM=blend(&Node::SedimentM);
        p.CoastM=p.ElevationM<=0.?0.:blend(&Node::CoastM);
        p.ChannelM=blend(&Node::ChannelM);
        if (p.ChannelM<32.) p.ChannelM=Detail::RouteDistance(Course,x,y);
        p.WaterM=std::min(p.CoastM,p.ChannelM);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (TrialFloor && !TrialFloor->Adjust(x,y,p)) return {};
#endif
        return p;
    }
};

namespace Detail
{
using namespace Coast;
// The +Y headland seen from the arrival walk. Cut back the abrupt
// shoulder in oblique spurs, then weather that new exposure with the
// same transport rules. Stay off the shore, arrival and creek controls.
inline void Headland(Erosion::Grid& grid,const Field& f,BakeCost& cost)
{
    const double mouth=101.+19.*f.Noise(0.,0.,119.,7864);
    for (int k=0;k<Count;++k)
    {
        auto& c=grid[k];
        c.Pass=0.;
        const double x=X(k),y=Y(k),z=c.Z;
        if (x<=-84. || x>=224. || y<=12. || y>=108. || z<=3. || *c.Base.ChannelM<=32.) continue;
        const double sea=*c.Base.CoastM;
        // Protect the two complete lattice rings around a sea sample.
        // Gates use only the sign of conditioned heights. This cut
        // cannot change that sign, so scan order has no effect.
        int coast=6;
        for (int j=-5;j<=5;++j)
        for (int i=-5;i<=5;++i)
            if (grid[k+j*Width+i].Z<=0.)
                coast=std::min(coast,std::max(std::abs(i),std::abs(j)));
        const double weight=Ramp(2.,6.,coast)*Ramp(-84.,-12.,x)*(1.-Ramp(154.,224.,x))*
            (1.-Ramp(78.,108.,y))*Ramp(3.,9.,z)*Ramp(12.,34.,sea);
        if (!weight) continue;
        const double warp=f.Noise(x,y,41.,7941);
        const double along=x+.32*y+5.3*warp;
        const double spine=f.Noise(along,y*.32,39.,7942);
        const double joints=std::abs(f.Noise(along,y*.24,25.,7943));
        const double gully=1.-Ramp(.05,.62,joints);
        const double run=y-12.;
        const double start=5.+8.*spine+5.*gully;
        const double riser=Ramp(start,start+57.+6.*warp,run);
        const double toe=std::max(.65,9.*(1.-x/mouth))+run*(.43+.08*warp-.09*gully);
        const double crown=z*(.96+.05*spine-.08*gully);
        const double face=Mix(toe,crown,riser);
        const double dip=face-.118*y+.09*x;
        const double bed=dip/13.5;
        const double rib=Ramp(.13,.45,bed-std::floor(bed))-(bed-std::floor(bed));
        const double fracture=(2.7*rib+.8*warp-2.2*gully)*Ramp(.04,.46,riser);
        c.Z=Mix(z,std::min(z,std::max(1.,face+fracture)),weight);
        c.Pass=weight*Ramp(0.,3.,z-c.Z);
        if (c.Pass>0.)
        {
            auto surface=c.Base;
            surface.FloorM=c.Z;
            c.Shape=Region(f,X(k),Y(k),surface);
        }
    }
    Erosion::Drain<Width>(grid);
    for (int i=0;i<2;++i) Erosion::Move<Width,Step>(grid,Profile{},false,cost);
    for (int i=0;i<2;++i) Erosion::Move<Width,Step>(grid,Profile{},true,cost);
}

// A curving glacial trough backed by two asymmetric folded ranges.
// Near the spring leave a gentle continuous fall into the east cove.
// Farther west the headwall closes and the ridge continues to the coast.
inline void Shape(Erosion::Cell& c,const Field& f,int x,int y)
{
    const double a=f.Noise(x,y,94.,7861),b=f.Noise(x,y,38.,7862);
    // Hold the cove bearing past the outlet. TraceCreek requires the
    // entire submerged row east of the mouth to remain open sea.
    const double course=Mix(x,64.,Ramp(28.,76.,x));
    const double bend=f.Noise(course,0.,124.,7863)-f.Noise(-80.,0.,124.,7863);
    const double axis=-48.+16.*bend-.17*std::max(0.,-110.-x);
    const double d=std::abs(y-axis);
    const double mountain=Ramp(22.,138.,d);
    const double mouth=101.+19.*f.Noise(0.,0.,119.,7864);
    const double bay=mouth-x+Ramp(15.,184.,d)*(208.+23.*a+9.*b);
    const double sea=std::min(bay,427.+28.*a+11.*b-std::hypot(x,y));
    const double head=Ramp(111.,279.,-x);
    const double valley=.084*(mouth-x)+.19*(std::hypot(d,5.)-5.);
    const double floor=valley+head*(35.+13.*a)+Ramp(8.,34.,d)*(.8*b+1.2*a);
    const double spur=x+25.*a+7.*b;
    const double across=y-axis+.25*spur+29.*f.Noise(x,y,114.,7865);
    const double ridge=1.-std::abs(f.Noise(spur,across,147.,7866));
    const double shoulder=1.-Ramp(0.,68.,std::abs(d-108.-36.*a));
    const double trough=1.-Ramp(.025,.22,std::abs(f.Noise(spur,across,146.,7867)));
    const double peak=f.Relief*(.47+.49*ridge*ridge+.31*shoulder+.19*a-.24*trough)+3.3*b;
    const double ramp=Ramp(5.,128.-53.*LandformV3::ExposureAt(f,x,y).Cliff,sea);
    const double high=Mix(floor,peak+.025*std::max(0.,-double(x)),mountain);
    const double delta=Ramp(18.,49.,d);
    const double shore=sea*Mix(.084,.20,delta);
    const double base=Mix(shore,high,ramp);
    const double arrival=(1.-Ramp(9.,33.,std::abs(y)))*Ramp(-49.,-15.,x);
    const double path=9.*(1.-x/mouth);
    const double z=Mix(base,path,arrival);
    c.Base={z,true,true,std::max(0.,sea),d,{}};
    c.Shape=Region(f,x,y,c.Base);
    const double pass=(1.-arrival)*Ramp(9.,42.,d)*Ramp(1.,16.,sea);
    c.Pass=pass;
    c.Z=std::max(-24.,z+.72*pass*c.Shape.OffsetM);
}

// A priority flood on the six actual mesh edges, including the ocean
// shelf. Every newly drained node has a lower predecessor by at least
// one centimetre after quantization. Record fill separately from erosion.
inline bool Connect(World& world,Erosion::Grid& grid,bool conditionOnly=false)
{
    using Pair=std::pair<int,int>;
    std::vector<Pair> work;
    work.reserve(Count);
    std::priority_queue<Pair,std::vector<Pair>,std::greater<Pair>> open(std::greater<Pair>{},std::move(work));
    std::vector<unsigned char> seen(Count);
    std::vector<int> order;
    order.reserve(Count);
    for (int k=0;k<Count;++k)
    {
        auto& node=world.Nodes[k];
        node.Cm=int(std::round(100.*grid[k].Z));
        if (std::abs(X(k))==Half || std::abs(Y(k))==Half)
        {
            if (node.Cm>=0) return false;
            open.emplace(node.Cm,k);
            seen[k]=1;
        }
    }
    while (!open.empty())
    {
        const auto [z,k]=open.top();
        open.pop();
        if (!conditionOnly) order.push_back(k);
        for (int d:{-1,1,-Width,Width,1-Width,Width-1})
        {
            const int n=k+d;
            if (n<0 || n>=Count || seen[n] || std::abs(n%Width-k%Width)>1) continue;
            seen[n]=1;
            auto& h=world.Nodes[n].Cm;
            if (z>0 && h<=z)
            {
                world.FillM3+=(z+1-h)*.01*Step*Step;
                h=z+1;
            }
            open.emplace(h,n);
        }
    }
    for (int k=0;k<Count;++k) grid[k].Z=conditionOnly?.01*world.Nodes[k].Cm:world.Nodes[k].Cm;
    if (conditionOnly) return true;
    Erosion::Route<Width,true>(grid);
    for (auto it=order.rbegin();it!=order.rend();++it)
    {
        const int k=*it;
        auto& n=world.Nodes[k];
        if (n.Cm<=0) continue;
        n.Receiver=k+grid[k].To;
        if (world.Nodes[n.Receiver].Cm>=n.Cm) return false;
        n.AreaM2+=Step*Step;
        world.Nodes[n.Receiver].AreaM2+=n.AreaM2;
    }
    return true;
}

inline double RouteDistance(const CreekRoute& route,double x,double y)
{
    double best=1.e9;
    for (int r=1;r<route.Count;++r)
    {
        const int a=route.Points[r-1].Index,b=route.Points[r].Index;
        const double u=X(b)-X(a),v=Y(b)-Y(a);
        const double s=x-X(a),t=y-Y(a);
        const double f=std::clamp((s*u+t*v)/(u*u+v*v),0.,route.Points[r].Fraction);
        best=std::min(best,(s-f*u)*(s-f*u)+(t-f*v)*(t-f*v));
    }
    return std::sqrt(best);
}

// Reuse distance only within a solve whose original route is retained.
// The sea, geology and all drainage-dependent fields are still recomputed.
template<class Distance>
inline void FieldsForRoute(World& world,const Erosion::Grid& grid,const Distance& distance)
{
    auto& nodes=world.Nodes;
    for (auto& n:nodes) n.CoastM=n.Cm<=0?0.f:2048.f;
    // Eight-connected chamfer distance to the connected sea.
    for (int sign:{1,-1})
    for (int j=1;j<Width-1;++j)
    for (int i=1;i<Width-1;++i)
    {
        const int index=Index(i,j);
        const int k=sign>0?index:Count-1-index;
        auto& d=nodes[k].CoastM;
        d=std::min({d,nodes[k-sign].CoastM+Step,nodes[k-Width*sign].CoastM+Step,
            nodes[k-(Width-1)*sign].CoastM+Step*std::sqrt(2.f),
            nodes[k-(Width+1)*sign].CoastM+Step*std::sqrt(2.f)});
    }
    for (int k=0;k<Count;++k)
    {
        auto& n=nodes[k];
        const auto& c=grid[k];
        n.ChannelM=distance(k);
        n.Geology=c.Shape.Bed; n.Hardness=float(c.Shape.Hardness);
        n.SedimentM=float(c.Mobile); n.ScourM=float(c.Scour); n.TalusM=float(c.Talus);
        if (n.Cm<=0)
        {
            n.Substrate=Cover::Strand; n.Moisture=1.f; continue;
        }
        const double dx=.005*(nodes[k+1].Cm-nodes[k-1].Cm)/Step;
        const double dy=.005*(nodes[k+Width].Cm-nodes[k-Width].Cm)/Step;
        const double grade=std::hypot(dx,dy);
        const double curve=.01*(nodes[k+1].Cm+nodes[k-1].Cm+nodes[k+Width].Cm+
            nodes[k-Width].Cm-4*n.Cm)/(Step*Step);
        const double shore=1.-Ramp(1.,17.,n.CoastM),channel=1.-Ramp(2.,22.,n.ChannelM);
        const double draw=Ramp(4.,11.,std::log2(double(n.AreaM2)));
        const double deposit=Ramp(.012,.19,c.Mobile);
        const double loss=Ramp(.01,.22,c.Scour);
        const double stone=Ramp(.26,.90,grade);
        auto fraction=[](double t){return float(std::clamp(t,0.,1.));};
        n.Curvature=float(curve);
        n.Exposure=fraction(.2+.41*Ramp(12.,103.,n.Cm*.01)-.15*dx-.21*std::clamp(curve*6.,-1.,1.)+.18*shore);
        n.Moisture=fraction(.27+.34*draw+.41*channel+.24*shore+.2*deposit-.23*n.Exposure);
        n.Bedrock=fraction(.07+.74*stone+.34*loss+.21*(n.Hardness-.45)-.31*deposit);
        n.Soil=fraction((1.-n.Bedrock)*(.78+.22*deposit-.58*shore-.43*stone));
        n.Substrate=n.CoastM<8. && n.Cm<300 ? Cover::Strand :
            c.Talus>.022 && c.Mobile>c.Scour+.008 && grade>.18 ? Cover::Scree :
            (channel>.35 || c.Mobile>c.Scour+.006) && draw>.28 && grade<.25 ? Cover::Alluvium :
            n.Bedrock>.55 ? Cover::Bedrock : Cover::Soil;
    }
}

inline void Fields(World& world,const Erosion::Grid& grid)
{
    FieldsForRoute(world,grid,[&](int k){return float(RouteDistance(world.Course,X(k),Y(k)));});
}
}

namespace Detail
{
inline World BuildWorld(const Coast::Field& field,bool headland)
{
    if (field.Radius!=Half || field.Relief!=84.) return {};
    World world;
    world.Field=field;
    if (headland) world.Producer=CoveRevision;
    Erosion::Grid grid(Count);
    for (int k=0;k<Count;++k) Detail::Shape(grid[k],field,X(k),Y(k));
    Erosion::Drain<Width>(grid);
    const Profile profile{};
    for (int i=0;i<Erosion::WaterSteps;++i) Erosion::Move<Width,Step>(grid,profile,false,world.Cost);
    for (int i=0;i<Erosion::SlideSteps;++i) Erosion::Move<Width,Step>(grid,profile,true,world.Cost);
    world.Nodes.resize(Count);
    if (headland)
    {
        // Settle the original drainage divides before cutting. Otherwise
        // dropping a spill point can lower a remote basin on another slope.
        if (!Detail::Connect(world,grid,true)) return {};
        Detail::Headland(grid,field,world.Cost);
    }
    for (const auto& c:grid) world.Cost.BalanceErrorM3+=(c.Mobile-c.Scour)*Step*Step;
    world.Cost.ScratchBytes=Count*(sizeof(Erosion::Cell)+sizeof(int)*3+1);
    world.Cost.TileBytes=world.Nodes.capacity()*sizeof(Node);
    if (!Detail::Connect(world,grid)) return {};
    const auto cm=[&](int k){return world.HeightCm(k);};
    // The currently admitted drainage algorithm runs on candidate
    // centimetres. This does not register recipe 8 with Coast.
    world.Course=Coast::TraceCreek(field,DrainageVersion,true,cm);
    if (world.Course.Count<2) return {};
    Detail::Fields(world,grid);
    auto digest=Coast::Scramble(field.Seed^Recipe);
    for (const auto& n:world.Nodes) digest=Coast::Scramble(digest^Coast::U32(n.Cm));
    world.Digest=digest;
    return world;
}
}
inline World Generate(const Coast::Field& field) { return Detail::BuildWorld(field,false); }
// Explicit alternative producer. Never regenerate an existing trial from
// a recipe number alone. Retain the producer and full terrain digest.
inline World GenerateCove(const Coast::Field& field) { return Detail::BuildWorld(field,true); }
}
