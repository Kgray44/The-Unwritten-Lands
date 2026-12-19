#pragma once
#include "TerrainAccess.h"
#include "TerrainCoverage.h"

namespace Terra::Valley::Terrain
{
// Clip an affine gap on a triangle to the projected support. In root
// coordinates the last four half planes cut the corners of SM_Marram's
// hull (CoastRoots.h). A fan need not have X, Y or X+Y edges.
namespace Support
{
struct Point {double U,V,Gap;};
inline bool Clip(std::array<Point,12>& poly,double& gap,bool grass)
{
    constexpr Point cuts[]={{1,0,74},{-1,0,73},{0,1,58},{0,-1,75},
        {1,1,104},{-1,-1,85},{1,-1,119},{-1,1,90}};
    int n=3;
    for(int i=0;i<(grass?8:4);++i)
    {
        const auto edge=cuts[i];
        auto inside=[&](Point a){return (grass?edge.Gap:1.)-edge.U*a.U-edge.V*a.V;};
        std::array<Point,12> next;
        int count=0;
        Point a=poly[n-1];
        double u=inside(a);
        for(int k=0;k<n;++k)
        {
            const auto b=poly[k];
            const double v=inside(b);
            if ((u<0.)!=(v<0.))
            {
                const double t=u/(u-v);
                next[count++]={a.U+t*(b.U-a.U),a.V+t*(b.V-a.V),a.Gap+t*(b.Gap-a.Gap)};
            }
            if (v>=0.) next[count++]=b;
            u=v;a=b;
        }
        if (!count) return false;
        n=count;
        std::copy_n(next.begin(),n,poly.begin());
    }
    for(int k=0;k<n;++k) gap=std::max(gap,poly[k].Gap);
    return true;
}
}

template<class Position>
class CorriesFloor final:public Contacts
{
    Stock::Candidate<Position> Data;
    Stock::Ticket Live;
    Stamp Selected;

    // Publication must still see the entire captured source topology.
    // Unchanged ranges are already in the final array. Each removed pair
    // is uniquely determined by its canonical 4 m cell. No second copy.
    bool SameFaces(std::span<const int> source) const
    {
        const auto f=Data.Floor.Indices();
        const auto offsets=Data.Floor.CellOffsets();
        const auto edits=Data.Floor.Replacements();
        if (edits.size()%2) return false;
        int from=0,next=0;
        for (size_t i=0;i<edits.size();i+=2)
        {
            const auto& a=edits[i];
            const auto& b=edits[i+1];
            if (a.Slot<from || size_t(a.Slot+6)>source.size() || b.Slot!=a.Slot+3 ||
                a.First-next!=a.Slot-from || !std::equal(f.begin()+next,f.begin()+a.First,source.begin()+from))
                return false;
            const auto it=std::lower_bound(offsets.begin(),offsets.end(),a.First);
            if (it==offsets.end() || *it!=a.First) return false;
            const int cell=int(it-offsets.begin()),k=cell+cell/(Width-1);
            const int pair[]={k,k+Width,k+1,k+1,k+Width,k+Width+1};
            if (!std::equal(pair,pair+6,source.begin()+a.Slot)) return false;
            from=a.Slot+6;
            next=b.First+b.Count;
        }
        return std::equal(f.begin()+next,f.end(),source.begin()+from,source.end());
    }

    template<class Check>
    bool Visit(double x,double y,double r,const Check& accept) const
    {
        using namespace Stock::Cover;
        if (!(r>0. && r<=4. && std::abs(x)+r<480. && std::abs(y)+r<480.)) return false;
        const auto index=Data.Floor.CellOffsets();
        const auto f=Data.Floor.Indices();
        const auto p=Data.Floor.Positions();
        for(int j=First(y-r);j<=Last(y+r);++j)
        for(int i=First(x-r);i<=Last(x+r);++i)
        {
            const int cell=(Width-1)*j+i;
            for(int k=index[cell];k<index[cell+1];k+=3)
                if (!accept(p[f[k]],p[f[k+1]],p[f[k+2]])) return false;
        }
        return true;
    }

public:
    CorriesFloor(Stock::Candidate<Position>&& built,const Stock::Ticket& live,const Stamp& selected)
        :Data(std::move(built)),Live(live),Selected(selected){}
    bool Valid() const
    {
        const bool north=Live.Base.Seed==232 && Live.Base.Producer==Corries::Producer &&
            Live.Base.Digest==Corries::Signature;
        const bool tors=Live.Base.Version==TorRevision && Live.Base.Seed==204 &&
            Live.Base.Producer==Tors::Producer && Live.Base.Digest==Tors::Signature;
        const bool arete=Live.Base.Version==AreteRevision && Live.Base.Seed==204 &&
            Live.Base.Producer==Aretes::Producer && Live.Base.Digest==Aretes::Signature;
        return (north || tors || arete) && Data.Current(Live,Selected);
    }

    // For immutable dry ground only. Leave BedAt, coastal swash and all
    // original cells on their current authority. X,Y in cm here only.
    size_t Bytes() const {return Data.Floor.Bytes();}
    const Counts& Stats() const {return Data.Floor.Stats();}
    auto SampleCm(double x,double y) const {return Data.Floor.SampleCm(Selected,x,y);}
    bool Adjust(double x,double y,Site& site) const override
    {
        if (!Valid()) return false;
        if (x< -480. || x>=480. || y< -480. || y>=480.) return true;
        const auto hit=SampleCm(x*100.,y*100.);
        if (!hit) return false;
        if (!hit->Refined) return true;
        site.ElevationM=hit->HeightCm*.01;
        site.NormalX=hit->NX;site.NormalY=hit->NY;site.NormalZ=hit->NZ;
        const double grade=std::hypot(hit->NX,hit->NY)/hit->NZ;
        site.SlopeRad=std::atan(grade);
        site.AspectRad.reset();
        if (grade>1.e-10) site.AspectRad=std::atan2(hit->NY,hit->NX);
        site.TemperatureC=13.-.0065*site.ElevationM+.9*site.NormalY;
        return true;
    }
    bool Preserved(double x,double y,double r) const override
    {
        return r>=0. && Data.Preserved(Live,Selected,{x-r,y-r,x+r,y+r});
    }
    bool Roots(double x,double y,double r,double grade) const override
    {
        if (!Valid() || !(grade>0.)) return false;
        return Visit(x,y,r,[&](const auto& a,const auto& b,const auto& c)
        {
            const double u=b.X-a.X,v=b.Y-a.Y,t=b.Z-a.Z;
            const double l=c.X-a.X,m=c.Y-a.Y,h=c.Z-a.Z;
            if (std::hypot(m*t-h*v,h*u-l*t)<=grade*(l*v-m*u)) return true;
            auto project=[&](const Position& p){return Support::Point{(.01*p.X-x)/r,(.01*p.Y-y)/r,0.};};
            std::array<Support::Point,12> poly{project(a),project(b),project(c)};
            double gap=0.;
            return !Support::Clip(poly,gap,false);
        });
    }

    // Applied only when the entire root box cannot use Coast::MarramSeat.
    // All three vectors and the returned downward correction are in cm.
    std::optional<double> Seat(const Position& base,const Position& across,const Position& along) const
    {
        const double d=across.X*along.Y-across.Y*along.X;
        if (!Valid() || !(std::abs(d)>1.e-10)) return {};
        const double radius=.01*std::max(74.*std::abs(across.X)+75.*std::abs(along.X),
                                           74.*std::abs(across.Y)+75.*std::abs(along.Y));
        auto project=[&](const Position& p)
        {
            const double x=p.X-base.X,y=p.Y-base.Y;
            const double u=(x*along.Y-y*along.X)/d,v=(y*across.X-x*across.Y)/d;
            return Support::Point{u,v,base.Z+.5+across.Z*u+along.Z*v-p.Z};
        };
        double gap=0.;
        bool found=false;
        if (!Visit(.01*base.X,.01*base.Y,radius,[&](const auto& a,const auto& b,const auto& c)
        {
            std::array<Support::Point,12> poly{project(a),project(b),project(c)};
            found|=Support::Clip(poly,gap,true);
            return true;
        }) || !found) return {};
        return gap;
    }

    // Only unpublished scratch arrays. All fields have already been
    // generated on the original post-carve bed, including UV0 habitat.
    // Keep original vertices and face order. Never touch P or ocean UVs.
    template<class Positions,class Faces,class UVs,class Colours,class Tangents,class Pack>
    bool Append(Positions& bed,Faces& faces,Positions& normals,UVs& uv,UVs& banks,
                UVs& geology,UVs& deposit,Colours& colours,Tangents& tangents,const Pack& packed) const
    {
        if (!Valid()) return false;
        const auto& floor=Data.Floor;
        const auto p=floor.Positions();
        const auto f=floor.Indices();
        const int n=bed.Num();
        if (n!=int(p.size())-floor.Stats().Added || normals.Num()!=n || tangents.Num()!=n ||
            uv.Num()!=n || banks.Num()!=n || geology.Num()!=n || deposit.Num()!=n || colours.Num()!=n ||
            !SameFaces({faces.GetData(),size_t(faces.Num())}) ||
            !std::equal(p.begin(),p.begin()+n,bed.GetData(),[](const auto& a,const auto& b)
                {return a.X==b.X && a.Y==b.Y && a.Z==b.Z;})) return false;
        std::vector<typename Surface<Position>::Frame> frames(floor.Stats().Added);
        if (!floor.Frames(Selected,frames)) return false;
        // Creek reserves only the original mesh. Ask for the known
        // final capacity once, after the full source validation.
        const int total=int(p.size());
        const auto reserve=[&](auto& stream)
        {
            if constexpr (requires {stream.Reserve(total);}) stream.Reserve(total);
        };
        reserve(bed);reserve(normals);reserve(tangents);reserve(uv);
        reserve(banks);reserve(geology);reserve(deposit);reserve(colours);
        for(int i=n;i<total;++i)
        {
            const auto b=*floor.Material(i);
            auto blend=[&](const auto& a){return b.Mix(a[b.A],a[b.B],a[b.C]);};
            bed.Add(p[i]);
            const auto& t=frames[i-n];
            normals.Add(Position(t.Normal.X,t.Normal.Y,t.Normal.Z));
            tangents.Emplace(Position(t.Tangent.X,t.Tangent.Y,t.Tangent.Z),false);
            uv.Add(blend(uv));banks.Add(blend(banks));geology.Add(blend(geology));deposit.Add(blend(deposit));
            colours.Add(packed(b,colours[b.A],colours[b.B],colours[b.C]));
        }
        faces.Reset(int(f.size()));
        faces.Append(f.data(),int(f.size()));
        return true;
    }
};

// Single-use job. Core supplies the independently selected stamp and
// complete external survey before calling BuildCreek. No implicit grants.
template<class Position>
struct CorriesJob
{
    Stock::Ticket Input{};
    Stock::Rights Rights{};
    Stamp Selected{};
    std::vector<Stock::Tile> Tiles;
    std::optional<std::vector<Stock::Box>> Boxes;
    std::optional<Stock::Survey> Proof;
    std::shared_ptr<const CorriesFloor<Position>> Ready;

    std::optional<Uplands::Survey> Capture(const World& w,const Coast::Rill& course,const Coast::Discharge& q)
    {
        const bool north=w.Producer==Corries::Producer && Input.Base.Seed==232;
        const bool tors=Input.Base.Version==TorRevision && Tors::Matches(w.Field,Recipe,w.Producer,w.Digest);
        const bool arete=Input.Base.Version==AreteRevision && Aretes::Matches(w.Field,Recipe,w.Producer,w.Digest);
        if (Ready || Proof || !Boxes || (!north && !tors && !arete) ||
            Selected.Layout==0 || Boxes->size()!=size_t(Input.External)) return {};
        auto check=Selected;
        check.Layout=0;
        if (check!=Input.Base) return {};
        Uplands::Survey report;
        Proof=Stock::Survey::Capture(w,Input,course,q,&report);
        if (!Proof) return {};
        return report;
    }

    bool Stage(const World& w,const Coast::Rill& course,std::span<const int> faces,std::span<const Position> pos)
    {
        if (!Proof || Ready || !Boxes) return false;
        auto c=Proof->template Stage<Position>(w,Input,Rights,Tiles,std::span<const Stock::Box>(*Boxes),course,faces,pos);
        Proof.reset();
        if (!c || !c->Current(Input,Selected)) return false;
        Ready=std::make_shared<const CorriesFloor<Position>>(std::move(*c),Input,Selected);
        return Ready->Valid();
    }
};
}
