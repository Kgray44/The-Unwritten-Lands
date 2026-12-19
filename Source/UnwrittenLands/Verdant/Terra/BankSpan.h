#pragma once
#include "ForestContact.h"

namespace Terra::Woodland::Banks
{
// Read-only terrain feasibility for a FUTURE spanning body. No existing
// log art uses this contract. The owner supplies one immutable post-carve
// bed, actual channel triangles and current coverage. No collision grant.
struct Stamp
{
    unsigned Seed,Producer,Digest;
    std::uint64_t BedToken,MaskToken;
    bool operator==(const Stamp&) const=default;
};
struct Request
{
    // Horizontal metres. The origin is over the stream. DX,DY is unit.
    // Width and Lane are full widths. Embed and clearance are vertical.
    double X,Y,DX,DY,Length,Width,Pad,Run,Lane;
    double MaxRise,MinEmbed,MaxEmbed,Clearance,MaxApproachGrade;
    bool operator==(const Request&) const=default;
};
struct Node
{
    // Same-index mesh bed and FreshBank packed Z and signed depth range.
    double MeshZ,Z,Lower,Upper;
    bool Valid() const
    {
        return Z>1.25 && Z<120. && std::abs(MeshZ-Z)<.0001 &&
            Lower<=Upper && Lower> -120. && Upper<120. && Z+Lower>1.25;
    }
};
using Triangle=std::array<Node,3>;
struct Station
{
    double Begin,End,MinGap,MaxGap; // underside minus terrain, negative = contact
    std::optional<double> WaterGap; // worst clearance, absent on a dry strip
    bool operator==(const Station&) const=default;
};
struct Bank
{
    double Begin,End,Run=0.,Grade=0.; // fully seated pad, clear approach, worst grade
    bool operator==(const Bank&) const=default;
};
struct Profile
{
    Stamp Input;
    Request Axis;
    double Z,Grade; // underside = Z + Grade * signed horizontal station
    Bank Negative,Positive;
    std::vector<Station> Stations;
    bool BodyOpen=true;
    bool FullRun() const {return BodyOpen && Negative.Run>=Axis.Run && Positive.Run>=Axis.Run;}
    bool operator==(const Profile&) const=default;
};

namespace Detail
{
// Intersect a convex set of straight underside lines with the constraints
// of each support, terrain and high water vertex. Fail on missing coverage
// or unusually complex bounds. No least-squares tolerance or gap repair.
struct Lines
{
    struct Line { double Z,G; };
    std::array<Line,96> P{};
    int Count=4;
    explicit Lines(double slope)
    {
        P[0]={1.,-slope}; P[1]={121.,-slope};
        P[2]={121.,slope}; P[3]={1.,slope};
    }
    bool Cut(double x,double z,double sign)
    {
        const auto distance=[&](Line a){return sign*(a.Z+x*a.G-z);};
        int first=0;
        while (first<Count && distance(P[first])>=0.) ++first;
        if (first==Count) return Count>0;
        std::array<Line,96> next;
        int n=0;
        auto a=P[Count-1];
        double da=distance(a);
        for (int i=0;i<Count;++i)
        {
            auto b=P[i];
            const double db=distance(b);
            if ((da<0.)!=(db<0.))
            {
                if (n>=int(next.size())) return false;
                const double t=da/(da-db);
                next[n++]={a.Z+t*(b.Z-a.Z),a.G+t*(b.G-a.G)};
            }
            if (db>=0.)
            {
                if (n>=int(next.size())) return false;
                next[n++]=b;
            }
            a=b; da=db;
        }
        std::copy_n(next.begin(),n,P.begin());
        Count=n;
        return Count>0;
    }
    double MiddleGrade() const
    {
        double lo=P[0].G,hi=lo;
        for (int i=1;i<Count;++i) {lo=std::min(lo,P[i].G);hi=std::max(hi,P[i].G);}
        return .5*(lo+hi);
    }
};

struct Point {double S,Z,MeshZ,Depth;};
struct Limit {double S,Z;unsigned Bin;bool Water;};

// Clip each strip on the signed .25 m mesh. Scaling horizontal coordinates
// by 16 reuses the same 4 m right triangle clipper as the dry woodland.
// Do not ask for a neighbouring triangle unless the closed strip touches it.
template<class Read,class Visit>
inline bool Band(Stamp key,const Request& r,double left,double right,double width,
                 const Read& read,const Visit& visit,double& grade)
{
    const auto at=[&](double s,double t){return Support::Point{
        16.*(r.X+s*r.DX-t*r.DY),16.*(r.Y+s*r.DY+t*r.DX),0.};};
    const double h=.5*width;
    const std::array<Support::Point,4> box={at(left,-h),at(right,-h),at(right,h),at(left,h)};
    double l=8192.,b=l,u=-l,v=-l;
    for (auto q:box)
    {
        l=std::min(l,q.X);b=std::min(b,q.Y);
        u=std::max(u,q.X);v=std::max(v,q.Y);
    }
    bool found=false;
    for (int j=int(std::ceil(.25*b))-1;j<=int(std::floor(.25*v));++j)
    for (int i=int(std::ceil(.25*l))-1;i<=int(std::floor(.25*u));++i)
    for (int d:{1,-1})
    {
        const int x=i+(d<0),y=j+(d<0);
        const Support::Face f{4.*x,4.*y,0.,double(d),0.,0.};
        if (!Support::Clip(f,box,[&](const auto& poly,int count){
            const std::optional<Triangle> tri=read(key,x,y,d);
            if (!tri) return false;
            const auto& [a,e,n]=*tri;
            if (!a.Valid() || !e.Valid() || !n.Valid()) return false;
            found=true;
            grade=std::max({grade,4.*std::hypot(e.Z-a.Z,n.Z-a.Z),
                            4.*std::hypot(e.MeshZ-a.MeshZ,n.MeshZ-a.MeshZ)});
            const auto value=[&](Support::Point p)
            {
                const double s=(p.X/16.-r.X)*r.DX+(p.Y/16.-r.Y)*r.DY;
                const double m=d*.25*(p.X-f.X),t=d*.25*(p.Y-f.Y);
                return Point{s,a.Z+m*(e.Z-a.Z)+t*(n.Z-a.Z),
                    a.MeshZ+m*(e.MeshZ-a.MeshZ)+t*(n.MeshZ-a.MeshZ),
                    a.Upper+m*(e.Upper-a.Upper)+t*(n.Upper-a.Upper)};
            };
            // Include the wet/dry intersections. Endpoints alone can
            // miss the highest stage where a bank cuts a sloping line.
            auto p=value(poly[count-1]);
            for (int k=0;k<count;++k)
            {
                const auto q=value(poly[k]);
                constexpr double dry=-.0005;
                // Bound both BedAt and the mesh even within the 0.1 mm
                // identity tolerance. Stage uses the packed water datum.
                if (!visit(q.S,q.Z,false) || (q.MeshZ!=q.Z && !visit(q.S,q.MeshZ,false))) return false;
                if (q.Depth>=dry && !visit(q.S,q.Z+q.Depth,true)) return false;
                if ((p.Depth<dry)!=(q.Depth<dry))
                {
                    const double t=(dry-p.Depth)/(q.Depth-p.Depth);
                    if (!visit(p.S+t*(q.S-p.S),p.Z+t*(q.Z-p.Z)+dry,true)) return false;
                }
                p=q;
            }
            return true;
        })) return false;
    }
    return found;
}
}

// read(stamp,i,j,d) returns a confirmed inland face in order (i,j),
// (i+d,j),(i,j+d). Reject mouth, stitch, other water, stale edits or an
// unknown bed. clear(stamp,x,y,radius) checks prior occupancy and rights
// over a closed disc. Both callbacks must reject expired tokens.
template<class Read,class Clear>
inline std::optional<Profile> Measure(const Valley::World& w,Stamp key,const Request& r,
                                      const Read& read,const Clear& clear)
{
    if (!Supported(w) || !key.BedToken || !key.MaskToken || key.Seed!=w.Field.Seed ||
        key.Producer!=w.Producer || key.Digest!=w.Digest ||
        !(std::abs(r.X)<500. && std::abs(r.Y)<500. && std::abs(std::hypot(r.DX,r.DY)-1.)<1.e-9 &&
          r.Length>=2. && r.Length<=10. && r.Width>=.05 && r.Width<=1.5 &&
          r.Pad>=.10 && r.Pad<=1.5 && 2.*r.Pad+.50<=r.Length &&
          r.Run>=.25 && r.Run<=3. && r.Lane>=r.Width && r.Lane<=2. &&
          r.MaxRise>=0. && r.MaxRise<=.5*r.Length &&
          r.MinEmbed>=0. && r.MaxEmbed>r.MinEmbed && r.MaxEmbed<=.4 &&
          r.Clearance>0. && r.Clearance<=5. &&
          r.MaxApproachGrade>0. && r.MaxApproachGrade<=1.)) return {};
    const auto f=Coast::RillFace(4.*r.X,4.*r.Y);
    const std::optional<Triangle> centre=read(key,f.X,f.Y,f.Step);
    if (!centre) return {};
    for (auto p:*centre) if (!p.Valid()) return {};
    if (!(f.At((*centre)[0].Lower,(*centre)[1].Lower,(*centre)[2].Lower)>.04)) return {};
    const double half=.5*r.Length;
    Profile out{key,r,0.,0.,{-half,-half+r.Pad},{half-r.Pad,half},{},true};
    out.Stations.reserve(44);
    Detail::Lines lines(r.MaxRise/r.Length);
    std::vector<Detail::Limit> limits;
    limits.reserve(512);
    const auto open=[&](double a,double b,double width)->std::optional<bool>{
        const double s=.5*(a+b);
        return clear(key,r.X+s*r.DX,r.Y+s*r.DY,.5*std::hypot(b-a,width));
    };
    const auto range=[&](double start,double end,bool pad){
        const int n=int(std::ceil(4.*(end-start)));
        for (int i=0;i<n;++i)
        {
            const double a=start+(end-start)*i/n,b=start+(end-start)*(i+1)/n;
            const auto good=open(a,b,r.Width);
            if (!good) return false;
            out.BodyOpen&=*good;
            const unsigned bin=unsigned(out.Stations.size());
            out.Stations.push_back({a,b,1.e6,-1.e6,{}});
            double grade=0.;
            if (!Detail::Band(key,r,a,b,r.Width,read,[&](double s,double z,bool wet){
                if (limits.size()>=32768 || (pad && wet)) return false;
                limits.push_back({s,z,bin,wet});
                if (wet) return lines.Cut(s,z+r.Clearance,1.);
                if (!lines.Cut(s,z-r.MaxEmbed,1.)) return false;
                return !pad || lines.Cut(s,z-r.MinEmbed,-1.);
            },grade)) return false;
        }
        return true;
    };
    if (!range(-half,-half+r.Pad,true) || !range(half-r.Pad,half,true)) return {};
    const auto pads=out.Stations.size();
    if (!range(-half+r.Pad,half-r.Pad,false)) return {};
    // A vertex average can move when clipping creates duplicate corners.
    // Bisect the feasible grade range, then bisect its eligible heights.
    // Snap to 10 micrometres and 10 ppm and recheck all original limits.
    const auto snap=[](double x){return std::round(1.e5*x)*1.e-5;};
    out.Grade=snap(lines.MiddleGrade());
    if (!(std::abs(out.Grade*r.Length)<=r.MaxRise+1.e-9)) return {};
    double low=1.,high=121.;
    for (const auto& p:limits)
    {
        const double z=p.Z-out.Grade*p.S;
        low=std::max(low,z+(p.Water ? r.Clearance : -r.MaxEmbed));
        if (!p.Water && p.Bin<pads) high=std::min(high,z-r.MinEmbed);
    }
    if (!(low<=high)) return {};
    out.Z=snap(.5*(low+high));
    bool wet=false;
    for (const auto& p:limits)
    {
        auto& a=out.Stations[p.Bin];
        const double gap=out.Z+out.Grade*p.S-p.Z;
        if (p.Water)
        {
            if (!(gap>=r.Clearance-1.e-9)) return {};
            wet=true;
            a.WaterGap=std::min(gap,a.WaterGap.value_or(gap));
        }
        else
        {
            if (!(gap>=-r.MaxEmbed-1.e-9 && (p.Bin>=pads || gap<=-r.MinEmbed+1.e-9))) return {};
            a.MinGap=std::min(a.MinGap,gap);
            a.MaxGap=std::max(a.MaxGap,gap);
        }
    }
    if (!wet) return {};
    std::sort(out.Stations.begin(),out.Stations.end(),[](const Station& a,const Station& b){
        return a.Begin<b.Begin;});
    // Approach length is the continuous, wholly dry and clear prefix
    // outside each seat. A known obstruction ends a run. Unknown rejects.
    for (int d:{-1,1})
    {
        auto& bank=d<0 ? out.Negative : out.Positive;
        const int count=int(std::ceil(4.*r.Run));
        bool through=true;
        for (int i=0;i<count;++i)
        {
            const double a=d*(half+r.Run*i/count),b=d*(half+r.Run*(i+1)/count);
            const auto good=open(a,b,r.Lane);
            bool dry=true;
            double grade=0.;
            if (!good || !Detail::Band(key,r,std::min(a,b),std::max(a,b),r.Lane,read,
                [&](double,double,bool water){dry&=!water;return true;},grade)) return {};
            bank.Grade=std::max(bank.Grade,grade);
            through&=*good && dry && grade<=r.MaxApproachGrade;
            if (through) bank.Run=(i+1==count) ? r.Run : r.Run*(i+1)/count;
        }
    }
    return out;
}
}
