#pragma once
#include "ForestSurface.h"
#include "../Arbor/SpurGrove.h"
#include "../Arbor/Brushwood.h"
#include "../Arbor/Litter.h"
#include "../Terra/ProvinceSurveyGrid.h"
#include "Vale.h"
#include "ForestPacking.h"

// One optional decorative pass AFTER the signed survey and the unchanged meadow.
// Metres in the island frame. No edits to the parent set, water, bodies or saves.
namespace Verdant::Biosphere::ForestTiles::SurveyPatches
{
namespace Grove=SurveyGrove;
namespace Draw=Arbor::SpurGrove;
using Grid=Terra::Province::Survey::Grid;
using Registered::Frame;
using Registered::Vector;
inline constexpr unsigned Edition=1, GreenLimit=48, Limit=72;
inline constexpr unsigned ShelfEdition=0x53480001u;
struct Key
{
    Draw::Key Adults{};
    std::uint64_t Signature{};
    unsigned Revision{};
    bool operator==(const Key&) const=default;
};
struct Plant
{
    std::uint64_t Id,Parent;
    unsigned Code;
    Frame Pose;
    double RadiusM,SupportM; // scaled, before the separate GuardM on each side
};
struct Counts
{
    unsigned Probes{},Open{},Tried{},Beds{},Patches{},Young{},Fern{},Litter{};
};
inline void Fold(std::uint64_t& h,std::uint64_t v){h=(h^v)*1099511628211ull;}

// Capture only existing committed meadow centres and their actual fit discs.
// The field has one possible clump per integer metre. A hole is known only
// after the unchanged writer finishes and the instance count agrees.
class Meadow
{
    struct Foot {double X,Y,R;};
    std::array<Foot,80*80> Cells{};
    const int X,Y;
    unsigned Count=0;
    std::uint64_t Token=14695981039346656037ull;
    bool Done=false,Failed=false;
public:
    const Province::Point Focus;
    static int Begin(double x){return std::abs(x)<=864. ? int(std::floor(x))-40 : 0;}
    explicit Meadow(Province::Point p):X(Begin(p.X)),Y(Begin(p.Y)),Focus(p){}
    bool Keep(double x,double y,double r)
    {
        if (Done || Failed || !(x>=X && y>=Y && x<X+80 && y<Y+80 && r>0. && r<=.59))
        {Failed=true;return false;}
        auto& f=Cells[(int(std::floor(y))-Y)*80+int(std::floor(x))-X];
        if (f.R!=0.) {Failed=true;return false;}
        f={x,y,r};++Count;
        for (double v:{x,y,r}) Fold(Token,std::bit_cast<std::uint64_t>(v));
        return true;
    }
    bool Seal(unsigned actual)
    {
        if (Done || Count!=actual) Failed=true;
        Done=true;
        return !Failed;
    }
    std::uint64_t Signature() const {return Done && !Failed ? Token : 0;}
    bool Clear(double x,double y,double root) const
    {
        if (!Signature() || !(x>=X+1 && x<X+79 && y>=Y+1 && y<Y+79 && root>0. && root<=.361)) return false;
        const int n=(int(std::floor(y))-Y)*80+int(std::floor(x))-X;
        for (int j=-1;j<=1;++j) for (int i=-1;i<=1;++i)
        {
            const auto& a=Cells[n+j*80+i];
            const double dx=a.X-x,dy=a.Y-y,r=a.R+root+2.*GuardM;
            if (a.R>0. && dx*dx+dy*dy<=r*r) return false;
        }
        return true;
    }
};
static_assert(.59+.34*1.06+2.*GuardM<1.);

namespace Patch
{
inline bool Young(unsigned code){return code==114 || code==314;}
inline bool Fern(unsigned code){return code==503 || code==504;}
struct Spec {double Sweep,Root,Grade,Relief;};
inline Spec Shape(unsigned code,double s)
{
    if (Young(code))
    {
        const auto& p=*Arbor::Brushwood::Find(code);
        return {p.RadiusM*s,p.RootM*s,p.MaxGrade,p.ReliefM*s};
    }
    if (Fern(code))
    {
        const auto& p=*Vale::Find(code);
        return {p.TiltedRadiusM*s,p.SupportM*s,.61,.18*p.BuriedM*s};
    }
    const auto& p=*Arbor::Litter::Find(code);
    // Enclose the full tilted height as well as the contact radius.
    return {std::hypot(p.RadiusM,p.HeightM)*s,p.RadiusM*s,p.MaxGrade,p.ReliefM*s};
}

struct Gap {const Row* Tree=nullptr; double Edge=3.20;};
struct Index
{
    // Each cell owns its accepted tree anchors, including those across
    // the two internal seams. No outside owner can reach the inset.
    static constexpr double Reach=4.40*1.06+GuardM;
    static_assert(Reach+3.20<8.);
    int X{},Y{};
    std::array<unsigned,16*16> Heads{};
    struct Link {const Row* Tree;unsigned Next;};
    std::array<Link,MaxRows*Grove::Tiles> Links{};
    template<class Gate>
    bool Build(const Grove::Window& w,const Gate& gate,const Grove::Receipt& r)
    {
        X=r.X*64;Y=r.Y*64;
        unsigned count=0;
        for (unsigned t=0;t<Grove::Tiles;++t)
        {
            const auto* owner=w.Tile(gate,t);
            if (!owner) return false;
            for (const auto& a:owner->Read().Rows)
            {
                const double x=a.Tree.X-X,y=a.Tree.Y-Y;
                if (!(x>=0. && y>=0. && x<128. && y<128. && a.Solid &&
                    a.SweepM()<=Reach && a.HoldM()<=a.SweepM()) || count==Links.size()) return false;
                auto& first=Heads[int(y/8.)*16+int(x/8.)];
                Links[count]={&a,first};first=++count;
            }
        }
        return count==r.Bindings[0]+r.Bindings[1]+r.Bindings[2];
    }
    Gap Find(double x,double y,double need,bool shelf=false) const
    {
        const double edge=Reach+need;
        if (x<=X+edge || x>=X+128.-edge || y<=Y+edge || y>=Y+128.-edge) return {};
        const int u=int((x-X)/8.),v=int((y-Y)/8.);
        Gap g;
        // The shelf arm searches farther for a seed neighbourhood. Every
        // crossing crown still vetoes at the identical closed distance.
        static_assert(22.+Reach<4.*8.);
        const int bins=shelf ? 4 : 1;
        if (shelf) g.Edge=22.;
        for (int j=std::max(0,v-bins);j<=std::min(15,v+bins);++j)
        for (int i=std::max(0,u-bins);i<=std::min(15,u+bins);++i)
        for (unsigned n=Heads[j*16+i];n;n=Links[n-1].Next)
        {
            const auto& a=*Links[n-1].Tree;
            const double dx=x-a.Tree.X,dy=y-a.Tree.Y,d=dx*dx+dy*dy;
            const double radius=a.SweepM(),limit=radius+need;
            if (d<=limit*limit) return {};
            if (d<=(radius+g.Edge)*(radius+g.Edge))
            {
                const double gap=std::sqrt(d)-radius;
                if (gap<g.Edge || (gap==g.Edge && g.Tree && a.Tree.Id<g.Tree->Tree.Id)) g={&a,gap};
            }
        }
        if (shelf && g.Tree && std::min({x-X,y-Y,X+128.-x,Y+128.-y})<=Reach+g.Edge)
            return {}; // an unseen owner could be nearer
        return g;
    }
};

inline Vector Cross(Vector a,Vector b)
{
    return {a.Y*b.Z-a.Z*b.Y,a.Z*b.X-a.X*b.Z,a.X*b.Y-a.Y*b.X};
}
inline Vector Mul(Vector a,double s){return {s*a.X,s*a.Y,s*a.Z};}
inline Frame Pose(Vector pivot,double east,double north,double spin,double scale)
{
    const auto z=Mul({-east,-north,1.},1./std::sqrt(1.+east*east+north*north));
    const auto u=Mul({1.,0.,east},1./std::sqrt(1.+east*east));
    const auto v=Cross(z,u);
    const double c=std::cos(spin),s=std::sin(spin);
    const Vector x{c*u.X+s*v.X,c*u.Y+s*v.Y,c*u.Z+s*v.Z};
    return {pivot,Mul(x,scale),Mul(Cross(z,x),scale),Mul(z,scale)};
}
inline double Rock(double z){return double(float(z*100.))*.01;}

// Match the actual survey frame's signed fine parent and float-cm heights.
// Test both the physical terrain and the displayed plane against the same
// pivot. Refuse any missing metre face, diagonal, corner or non-fine owner.
inline std::optional<bool> Contact(const Grove::Ground& land,const Grid& grid,double x,double y,
                                  unsigned code,double size,const Spec& a,Frame& pose,double spin)
{
    const auto pivot=land.Face(x,y);
    if (!pivot) return {};
    const auto& p=*pivot;
    const double z=p.Height(x,y);
    const double east=Young(code)?0.:(p.B-p.A)*p.Step,north=Young(code)?0.:(p.C-p.A)*p.Step;
    const auto residual=[&](int i,int j,double h){return h-z-east*(i-x)-north*(j-y);};
    double departure=0.,grade=0.;
    const double radius=a.Root+GuardM;
    if (!Terra::Contacts::UnitDisc(1024,x,y,radius,[&](int i,int j,int d,const Terra::Contacts::Clip& clip){
        const auto tri=land.Face(i+.25*d,j+.25*d);
        if (!tri || tri->X!=i || tri->Y!=j || tri->Step!=d || grid.Offset(i,j,d)<0) return false;
        const auto test=[&](double l,double m,double h){
            grade=std::max(grade,std::hypot(m-l,h-l));
            const auto r=clip.Range(residual(i,j,l),residual(i+d,j,m),residual(i,j+d,h));
            departure=std::max(departure,std::max(-r.Lo,r.Hi));
        };
        test(tri->A,tri->B,tri->C);
        test(Rock(tri->A),Rock(tri->B),Rock(tri->C));
        return true;
    })) return {};
    const double allowance=Young(code) || Fern(code) ? .004 : .0008;
    if (grade>a.Grade || departure+allowance>a.Relief ||
        (Young(code) && .52*a.Sweep+.004>=Arbor::Brushwood::Find(code)->BranchM*size)) return false;
    pose=Pose({x,y,z},east,north,spin,size);
    return true;
}

inline bool Separate(const Plant& a,const Plant& b)
{
    const auto& p=a.Pose.Pivot;const auto& q=b.Pose.Pivot;
    const double x=p.X-q.X,y=p.Y-q.Y,r=a.RadiusM+b.RadiusM+2.*GuardM;
    return x*x+y*y>r*r;
}
inline bool Home(const Province::Point& start,double x,double y,double need)
{
    return (x-start.X)*(x-start.X)+(y-start.Y)*(y-start.Y)>(8.+need)*(8.+need);
}
inline bool Corridor(const Grid& grid,double x,double y,double need)
{
    if (!grid.Fall) return true;
    const auto& a=grid.Fall->Entry;const auto& b=grid.Fall->Look;
    const double u=b.X-a.X,v=b.Y-a.Y,d=u*u+v*v;
    if (!(d>0.)) return false;
    const double t=std::clamp(((x-a.X)*u+(y-a.Y)*v)/d,0.,1.);
    return std::hypot(x-a.X-t*u,y-a.Y-t*v)>1.+need;
}

struct Offset
{
    double X,Y,Rank;
    int I,J;
};
inline unsigned Cell(int i,int j){return unsigned((j+1024)*2048+(i+1024));}
inline auto Address(std::uint32_t seed,int i,int j,unsigned slot)
{
    // Survey-local identity, no old thicket, adult, instance or body id.
    return (std::uint64_t(seed)<<32)|0x74000000ull|(std::uint64_t(slot)<<22)|Cell(i,j);
}
inline double Unit(unsigned seed,int i,int j,unsigned k){return Coast::Unit(seed,i,j,28800u+k);}

struct Scratch
{
    Index Trees{};
    std::array<Offset,14*14> Best{};
    unsigned Count=0;
    // One potential family per 4 m square. Find actual open edge space
    // cheaply before any new terrain samples. A blocked root can try the
    // opposite half of its cell, never suppressing or displacing the grass.
    template<class Gate>
    bool Offers(const Gate& gate,const Grid& grid,const Meadow& field,Counts& stats)
    {
        const int left=int(std::floor(field.Focus.X))-28,bottom=int(std::floor(field.Focus.Y))-28;
        const auto seed=gate.Layout.Seed;
        for (int y=bottom;y<bottom+56;y+=4)
        {
            if (!gate.Alive()) return false;
            for (int x=left;x<left+56;x+=4)
            {
                Offset best{};
                for (int j=y;j<y+4;++j) for (int i=x;i<x+4;++i)
                {
                    const double dx=.12+.76*Unit(seed,i,j,0),dy=.12+.76*Unit(seed,i,j,1);
                    for (unsigned flip=0;flip<2;++flip)
                    {
                        ++stats.Probes;
                        const double a=i+(flip ? 1.-dx : dx),b=j+(flip ? 1.-dy : dy);
                        if (!Home(gate.Layout.Start,a,b,.61) || !Corridor(grid,a,b,.61)) continue;
                        const auto g=Trees.Find(a,b,.61);
                        if (!g.Tree || !field.Clear(a,b,.34)) continue;
                        ++stats.Open;
                        const double rank=.1+Unit(seed,i,j,2)+.40*std::min(1.,g.Edge-.60);
                        if (rank>best.Rank) best={a,b,rank,i,j};
                        break;
                    }
                }
                if (best.Rank>0.) Best[Count++]=best;
            }
        }
        std::sort(Best.begin(),Best.begin()+Count,[](const Offset& a,const Offset& b){
            if (a.Rank!=b.Rank) return a.Rank>b.Rank;
            return Cell(a.I,a.J)<Cell(b.I,b.J);
        });
        return true;
    }
};

template<class Gate>
std::optional<bool> Fit(const Gate& gate,const Ticket& k,const Grid& grid,const Meadow& meadow,
                        const Index& canopy,Plant& row,double s,double spin,bool shelf=false)
{
    const double x=row.Pose.Pivot.X,y=row.Pose.Pivot.Y;
    const auto shape=Shape(row.Code,s);
    const double need=shape.Sweep+GuardM;
    const auto gap=canopy.Find(x,y,need,shelf);
    if (!gap.Tree || !Home(gate.Layout.Start,x,y,need) || !Corridor(grid,x,y,need) ||
        !meadow.Clear(x,y,shape.Root)) return false;
    if (row.Parent && row.Parent!=gap.Tree->Tree.Id) return {};
    row.Parent=gap.Tree->Tree.Id;
    row.SupportM=shape.Root;row.RadiusM=shape.Sweep;
    const auto src=gate.Source();
    const auto bed=src.Footprint(x,y,need);
    if (!bed || !Detail::Valid(*bed,bed->ElevationM)) return {};
    if (shelf && (bed->MinSoil<.42 || bed->MaxBedrock>=.50 || bed->MaxGrade>.52)) return false;
    if (bed->MaxGrade>shape.Grade || bed->MinSoil<.18 || bed->MaxBedrock>=.72 ||
        bed->MinCoastM<=1. || bed->MinBankM<=WaterGapM) return false;

    // Same static survey as SurveyGrove::Gate. A water triangle is drawn
    // if ANY vertex floods. Cover those vertices and all the fine parents.
    const double clear=need+WaterGapM;
    const auto dry=src.Footprint(x,y,clear);
    if (!dry || !Detail::Valid(*dry,bed->ElevationM)) return {};
    if (dry->MinBankM<=0. || dry->MinCoastM<=0. || dry->ElevationM-dry->DropM<=.15) return false;
    for (int j=int(std::floor(y-clear));j<=int(std::floor(y+clear));++j)
    for (int i=int(std::floor(x-clear));i<=int(std::floor(x+clear));++i)
        if (grid.Offset(i,j,1)<0 || grid.Offset(i+1,j+1,-1)<0) return {};
    const auto ok=Contact(gate.Land,grid,x,y,row.Code,s,shape,row.Pose,spin);
    if (!ok || !*ok) return ok;
    // Only the frozen prior predicate is shared with adults. Present the
    // entire sweep to readers using HoldM as well as those using SweepM.
    Row probe{};
    probe.Tree={row.Id,row.Code,x,y,row.Pose.Pivot.Z,s,spin*57.29577951308232};
    probe.RootM=probe.CrownM=row.RadiusM;
    probe.HeightM=2.15*s;probe.Grade=bed->MaxGrade;
    return gate.Test(k,Query{probe,clear});
}
}

class Plan
{
    friend struct Shelf; // optional post-solve pass, no effect on the control
    struct FitData {double Size,Spin;};
    std::array<Plant,Limit> Rows{};
    std::array<FitData,Limit> Fitted{};
    unsigned Used=0;
    Key Signed{};
    Counts Cost{};
    std::uint64_t Prior=0;
    Province::Point Centre{};
    bool Started=false,Ready=false;

    template<class Gate>
    bool Match(const Grove::Window& w,const Gate& gate,const Grid& grid,const Meadow& field) const
    {
        const auto* r=w.Read(gate);
        if (!r || grid.Fine<=0 || !Prior || Prior!=field.Signature() || field.Focus!=Centre ||
            !(std::abs(Centre.X)<=864. && std::abs(Centre.Y)<=864.) ||
            (Signed.Adults.Revision!=Draw::Art::Full && Signed.Adults.Revision!=Draw::Art::River) ||
            Draw::Bind(w,gate,Signed.Adults.Revision)!=Signed.Adults ||
            Grove::First(Centre.X)!=r->X || Grove::First(Centre.Y)!=r->Y) return false;
        const auto& fall=grid.Fall;
        if (fall && (fall->Layout!=r->Key.Layout || fall->Terrain!=r->Key.Terrain)) return false;
        const auto mask=fall ? 0x535652590200ull+2*fall->Reach+(fall->Hand>0) : 0x434c45415201ull;
        return mask==r->Key.Occupancy && (Centre==gate.Layout.Start ||
            (fall && Centre.X==fall->Look.X && Centre.Y==fall->Look.Y));
    }
    void Sign()
    {
        auto& h=Signed.Signature;h=Prior;
        Fold(h,Signed.Adults.Signature);Fold(h,Edition);Fold(h,Used);
        for (double d:{Centre.X,Centre.Y}) Fold(h,std::bit_cast<std::uint64_t>(d));
        for (unsigned i=0;i<Used;++i)
        {
            const auto& p=Rows[i];
            Fold(h,p.Id);Fold(h,p.Parent);Fold(h,p.Code);
            for (auto a:{p.Pose.Pivot,p.Pose.X,p.Pose.Y,p.Pose.Z})
                for (double d:{a.X,a.Y,a.Z}) Fold(h,std::bit_cast<std::uint64_t>(d));
            for (double d:{p.RadiusM,p.SupportM}) Fold(h,std::bit_cast<std::uint64_t>(d));
        }
    }
public:
    Plan()=default;
    Plan(const Plan&)=delete;
    Plan& operator=(const Plan&)=delete;
    const Key& Stamp() const {return Signed;}
    bool Current(const Key& k) const {return Ready && k==Signed;}
    std::span<const Plant> Read() const {return {Rows.data(),Ready ? Used : 0u};}
    const Counts& Stats() const {return Cost;}

    // Called once, on the worker, with the same completed 80 m meadow.
    template<class Gate>
    bool Prepare(const Grove::Window& w,const Gate& gate,const Draw::Key& key,
                 const Grid& grid,const Meadow& field)
    {
        if (Started) return false;
        Started=true;
        Prior=field.Signature();Centre=field.Focus;
        Signed={key,0,Edition};
        if (!Match(w,gate,grid,field)) return false;
        const auto* receipt=w.Read(gate);
        auto scratch=std::make_unique<Patch::Scratch>();
        if (!receipt || !scratch->Trees.Build(w,gate,*receipt) ||
            !scratch->Offers(gate,grid,field,Cost)) return false;
        const auto& k=key.Population;
        const unsigned count=std::min(64u,scratch->Count);
        const auto attempt=[&](const Patch::Offset& p,unsigned slot,unsigned code,double x,double y,double size)
            ->std::optional<bool>{
            const double s=std::floor(1024.*size+.5)/1024.;
            const auto spec=Patch::Shape(code,s);
            const double spin=Patch::Unit(k.Seed,p.I,p.J,100+slot)*6.283185307179586;
            Plant item{Patch::Address(k.Seed,p.I,p.J,slot),0,code,{},spec.Sweep,spec.Root};
            item.Pose.Pivot={x,y,0.};
            for (unsigned i=0;i<Used;++i) if (!Patch::Separate(item,Rows[i])) return false;
            ++Cost.Beds;
            const auto admitted=Patch::Fit(gate,k,grid,field,scratch->Trees,item,s,spin);
            if (!admitted || !*admitted) return admitted;
            if (Used>=Limit) return {};
            Rows[Used]=item;Fitted[Used]={s,spin};++Used;
            return true;
        };

        for (unsigned n=0;n<count && Used+2<=GreenLimit;++n)
        {
            if (!gate.Alive()) return false;
            const auto& p=scratch->Best[n];
            bool clear=true;
            for (unsigned j=0;j<Used;++j)
            {
                const auto& q=Rows[j].Pose.Pivot;
                if (std::hypot(p.X-q.X,p.Y-q.Y)<3.4) {clear=false;break;}
            }
            if (!clear) continue;
            ++Cost.Tried;
            const auto site=gate.Source().Sample(p.X,p.Y);
            if (!site || !Detail::Valid(*site)) return false;
            const auto& v=*site;
            if (v.Open>=.85 || v.Density<=.01 || v.Moisture>=.94 || v.Soil<.25 || v.Rock>.61 ||
                v.Z>=v.TreelineM || v.Grade>.52) continue;
            const auto unit=[&](unsigned t){return Patch::Unit(k.Seed,p.I,p.J,4+t);};
            const double shelter=Detail::Unit(.41*v.Enclosure+.34*v.Lee+.25*v.Density);
            const double damp=Detail::Unit(.75*v.Moisture+.25*v.Drainage);
            if (unit(0)>=Detail::Unit(.63+.48*shelter+.19*v.Pioneer-.72*v.Open)) continue;
            const double pine=Detail::Unit(.24+.59*v.Evergreen+.35*v.Solar-.37*damp-.20*v.Pioneer);
            const unsigned leader=unit(1)<pine ? 114u : 314u;
            const unsigned start=Used;
            const auto lead=attempt(p,0,leader,p.X,p.Y,.954+.103*unit(2));
            if (!lead) return false;
            if (!*lead) continue;
            // A second staggered sapling, then the lower fern skirt. Each
            // shoot tests its own support, neighbours and full route hold.
            const double bearing=unit(3)*6.283185307179586;
            unsigned young=1;
            // Prefer an already clear neighbouring root across a plot
            // edge. Throwing rays alone often misses long narrow openings.
            const Patch::Offset* peer=nullptr;
            double distance=2.45;
            for (unsigned i=0;i<count;++i)
            {
                const auto& other=scratch->Best[i];
                const double d=std::hypot(p.X-other.X,p.Y-other.Y);
                if (d>=1.36 && d<distance) {distance=d;peer=&other;}
            }
            if (peer)
            {
                const auto ok=attempt(p,13,leader,peer->X,peer->Y,.903+.103*unit(38));
                if (!ok) return false;
                if (*ok) ++young;
            }
            for (unsigned j=1;j<=9 && Used<GreenLimit && Used<start+4;++j)
            {
                if (j<=4 && young==2) continue;
                const bool tree=j<=4;
                const unsigned code=tree ? (unit(4)<.77 ? leader : (leader==114 ? 314u : 114u)) :
                    (unit(5+j)<damp ? 504u : 503u);
                const double size=tree ? .903+.103*unit(15+j) : .92+.46*unit(15+j);
                const double a=bearing+2.399963229728653*j;
                const double d=(tree ? 1.40 : 1.13)+.72*unit(25+j);
                const auto ok=attempt(p,j,code,p.X+d*std::cos(a),p.Y+d*std::sin(a),size);
                if (!ok) return false;
                if (tree && *ok) ++young;
            }
            if (Used==start+1) {Used=start;continue;}
            ++Cost.Patches;Cost.Young+=young;Cost.Fern+=Used-start-young;
        }
        // A separate low-cost tail. Fallen material follows the nearest
        // accepted parent at the final contact, including across seams.
        for (unsigned n=0;n<count && Cost.Litter<Limit-GreenLimit;++n)
        {
            if (!gate.Alive()) return false;
            const auto& p=scratch->Best[n];
            for (unsigned j=0;j<3 && Cost.Litter<Limit-GreenLimit;++j)
            {
                const double a=Patch::Unit(k.Seed,p.I,p.J,50+j)*6.283185307179586;
                const double d=.84+1.2*Patch::Unit(k.Seed,p.I,p.J,54+j);
                const double x=p.X+d*std::cos(a),y=p.Y+d*std::sin(a);
                const auto g=scratch->Trees.Find(x,y,.08);
                if (!g.Tree || g.Edge>1.25) continue;
                const auto form=g.Tree->Tree.Form;
                const unsigned code=form==101 ? 405u : form==302 ? 403u : 401u;
                const auto ok=attempt(p,10+j,code,x,y,.86+.25*Patch::Unit(k.Seed,p.I,p.J,58+j));
                if (!ok) return false;
                if (*ok) ++Cost.Litter;
            }
        }
        if (!Match(w,gate,grid,field) || Cost.Young+Cost.Fern+Cost.Litter!=Used) return false;
        Sign();
        Ready=Signed.Signature!=0;
        return Ready;
    }

    // Local seal and measured, scaled basis. The caller must separately
    // hold a live world, matching mesh, material and instance mapping.
    bool Aligned(const Key& k,unsigned row,std::uint64_t id,unsigned code,const Frame& f) const
    {
        if (!Current(k) || row>=Used) return false;
        const auto& r=Rows[row];
        if (r.Id!=id || r.Code!=code) return false;
        const auto& p=r.Pose;
        const bool leaf=!Patch::Young(code) && !Patch::Fern(code);
        const double horizontal=r.RadiusM/Fitted[row].Size;
        // For tilted herbs also cover the local axial extent, not just
        // the horizontal clearance. 2.15 m encloses the complete Vale fan.
        const double vertical=leaf ? Arbor::Litter::Find(code)->HeightM : 2.15;
        const auto error=Registered::Distance(f.Pivot,p.Pivot)+
            (Registered::Distance(f.X,p.X)+Registered::Distance(f.Y,p.Y))*horizontal+
            Registered::Distance(f.Z,p.Z)*vertical;
        return error<=(leaf ? .0004 : .002);
    }
    bool Validate(const Key& k,unsigned row,std::uint64_t id,unsigned code,const Frame& native,
                  const Frame& packed) const
    {
        return Aligned(k,row,id,code,native) && Aligned(k,row,id,code,packed);
    }
    template<class Gate>
    bool Recheck(const Grove::Window& w,const Gate& gate,const Grid& grid,const Meadow& field) const
    {
        if (!Ready || !Match(w,gate,grid,field)) return false;
        auto canopy=std::make_unique<Patch::Index>();
        const auto* r=w.Read(gate);
        if (!r || !canopy->Build(w,gate,*r)) return false;
        for (unsigned i=0;i<Used;++i)
        {
            if (!gate.Alive()) return false;
            auto q=Rows[i];
            const auto& fit=Fitted[i];
            const bool shelf=Signed.Revision==ShelfEdition && ((q.Id>>22)&15u)>=14;
            const auto ok=Patch::Fit(gate,r->Key,grid,field,*canopy,q,fit.Size,fit.Spin,shelf);
            if (!ok || !*ok || !Aligned(Signed,i,q.Id,q.Code,q.Pose)) return false;
        }
        return Match(w,gate,grid,field);
    }
};
static_assert(sizeof(Meadow)<=152*1024 && sizeof(Plan)<=16*1024 && sizeof(Patch::Scratch)<=36*1024);
}
