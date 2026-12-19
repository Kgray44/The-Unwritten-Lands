#pragma once
#include "Cuesta.h"

namespace Terra::Valley::Benchland
{
// Separate pre-settlement experiment. No changes to a saved terrain,
// standing tree or population grant. Core retains the sole fitted bed.
inline constexpr Coast::U32 Producer=0x5453011cu;
inline constexpr Coast::U32 Signature=0x5df9404cu;
inline constexpr bool Matches(const Coast::Field& f,int version,Coast::U32 producer,Coast::U32 digest)
{
    return f.Seed==204 && f.Relief==84. && f.Radius==Half && version==Recipe &&
        producer==Producer && digest==Signature;
}
inline std::optional<Uplands::Survey> Inspect(const Coast::Field& f,int version,const World& w,
                                             const Coast::Rill& r,const Coast::Discharge& q)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (w.TrialFloor) return {};
#endif
    const auto& t=Uplands::Woodland.Terrain;
    if (!Matches(f,version,w.Producer,w.Digest) || !w.Valid() || w.Course.Count!=t.CoursePoints ||
        r.Count!=t.FittedPoints || q.Supply.size()!=std::size_t(t.Sections) ||
        !(std::abs(q.Rate-t.OutletM3s)<.00002)) return {};
    for (int i=0;i<w.Course.Count;++i)
        if (w.Course.Points[i].Index<0 || w.Course.Points[i].Index>=Count) return {};
    for (double supply:q.Supply) if (!(supply>0. && supply<=q.Rate)) return {};
    return Crags::Check::Aligned(Signature,f,version,w,r,q);
}

namespace RF=Crags::Rockfall;
struct Ledger
{
    int Scars=0,CutCm=0,TalusCm=0,FinesCm=0,ExportCm=0;
};

namespace Retreat
{
// A failure opens a sloping floor in weaker material back from the toe.
// Its width follows the contour. A harder uphill headwall ends the cut.
// The centres compete in ground space before any camera or planting exists.
inline int Fracture(const World& w,RF::Land& land)
{
    using Coast::Ramp;
    std::vector<int> score(Count);
    for (int k=0;k<Count;++k)
    {
        const auto& n=w.Nodes[k];
        const auto& a=land[k];
        if (std::max(std::abs(X(k)),std::abs(Y(k)))>Half-5*Step ||
            a.Locked || a.Next<0 || a.Grade<.54 || a.Grade>1.80 ||
            n.Cm<820 || n.Cm>7200 || n.CoastM<17.) continue;
        const double x=X(k),y=Y(k),joint=x+.32*y-.0017*n.Cm;
        const double band=w.Field.Noise(joint,.6*y,32.,18901);
        const double weak=(1.-.43*n.Hardness)*(.84+.29*band+.34*a.Flow);
        score[k]=int(10000.*weak*(.47+.53*Ramp(.54,.90,a.Grade))*
            (.72+.28*Coast::Unit(w.Field.Seed,X(k),Y(k),18902)));
    }
    int count=0;
    for (int k=0;k<Count;++k)
    {
        if (!score[k]) continue;
        bool keep=true;
        for (int j=-3;j<=3;++j)
        for (int i=-3;i<=3;++i)
        {
            if (i*i+j*j>10) continue;
            const int q=k+i+j*Width;
            if (score[q]>score[k] || (score[q]==score[k] && q<k)) keep=false;
        }
        if (!keep) continue;
        const double east=w.HeightCm(k+1)-w.HeightCm(k-1);
        const double north=w.HeightCm(k+Width)-w.HeightCm(k-Width);
        const double norm=std::hypot(east,north);
        if (norm<320.) continue;
        const double ex=east/norm,ey=north/norm;
        const auto draw=[&](int salt){return Coast::Unit(w.Field.Seed,X(k),Y(k),18903+salt);};
        const double half=9.+7.*draw(0),width=6.+3.*draw(1);
        const double pitch=.11+.13*draw(2),cant=.10*(draw(3)-.5);
        const double toe=.43*width;
        ++count;
        for (int j=-5;j<=5;++j)
        for (int i=-5;i<=5;++i)
        {
            const int q=k+i+j*Width;
            auto& a=land[q];
            if (a.Locked || a.Next<0) continue;
            const double along=Step*(ex*i+ey*j),side=Step*(ex*j-ey*i);
            const double t=side/half;
            const double inside=along+toe-.22*width*t*t;
            if (inside<=0. || std::abs(t)>=1.) continue;
            const double front=1.-Ramp(.56,1.,std::abs(t));
            const double rear=1.-Ramp(width,width+6.,inside);
            const double rise=norm/800.*toe;
            const double plane=.01*w.HeightCm(k)-rise+pitch*inside+cant*side+.41*t*t;
            const int loss=int(std::round((w.HeightCm(q)-100.*plane)*front*rear));
            a.Loss=std::max(a.Loss,std::min({loss,610,w.Nodes[q].Cm-650}));
        }
    }
    return count;
}

// Withdraw a cut if it leaves an apron unsupported or a previous
// upstream exit impounded. Each cut may be withdrawn at most once.
inline void Brace(const World& w,RF::Land& land,const std::vector<int>& order)
{
    std::vector<int> queue=order;
    const auto height=[&](int k){return w.Nodes[k].Cm-land[k].Loss;};
    const auto undo=[&](int k)
    {
        if (!land[k].Loss) return;
        land[k].Loss=0;
        queue.push_back(k);
        for (int d:RF::Edges) if (land[k+d].Next==k) queue.push_back(k+d);
    };
    while (!queue.empty())
    {
        const int k=queue.back();
        queue.pop_back();
        const auto& a=land[k];
        if (height(k)<=height(a.Next)) undo(k);
        if (Cuesta::Beds::StripCm(w.Nodes[k])<=a.Loss ||
            Till::Drift::Supported(w,land,k,-a.Loss)) continue;
        for (int d:RF::Edges) if (height(k+d)<height(k)) undo(k+d);
    }
}

inline bool Slide(const World& w,RF::Land& land,Ledger& sum)
{
    RF::Reserve(w,land);
    RF::Draws(w,land);
    sum.Scars=Fracture(w,land);
    std::vector<int> order;
    order.reserve(Count);
    for (int k=0;k<Count;++k) if (w.Nodes[k].Cm>0) order.push_back(k);
    std::sort(order.begin(),order.end(),[&](int a,int b){
        return w.Nodes[a].Cm==w.Nodes[b].Cm ? a<b : w.Nodes[a].Cm<w.Nodes[b].Cm;
    });
    // Use only downhill arcs outside the entire signed catchment.
    struct Load {int Fine=0,Stone=0;};
    std::vector<Load> load(Count);
    for (int k:order)
    {
        auto& a=land[k];
        const auto& b=w.Nodes[k];
        if (a.Next<0) return false;
        if (a.Basin || land[a.Next].Basin || b.ChannelM<=10. || load[a.Next].Fine<0)
        {
            a.Loss=0;
            load[k].Fine=-1;
        }
        if (a.Locked || load[k].Fine<0) continue;
        const int room=b.Cm-w.Nodes[a.Next].Cm+land[a.Next].Loss-1;
        if (a.Loss>0) a.Loss=std::min(a.Loss,room);
        const int strip=Cuesta::Beds::StripCm(b);
        if (strip>a.Loss && strip<=room && strip<=b.Cm-650 &&
            !Till::Drift::Supported(w,land,k,-a.Loss))
        {
            bool affected=a.Loss!=0;
            for (int d:RF::Edges) affected|=land[k+d].Loss>0;
            if (affected) a.Loss=strip;
        }
    }
    Brace(w,land,order);
    // Stable resting space above the new floor, including material
    // arriving from higher up the scar. Leave an outlet below every cell.
    for (int k:order)
    {
        auto& a=land[k];
        if (!a.Locked && load[k].Fine>=0)
        {
            int hi=a.Loss ? 35 : 48;
            while (hi>a.Space)
            {
                const int mid=(a.Space+hi+1)/2;
                if (Till::Drift::Supported(w,land,k,mid-a.Loss)) a.Space=mid;
                else hi=mid-1;
            }
        }
        auto& lower=land[a.Next];
        const int fall=w.Nodes[k].Cm-a.Loss-w.Nodes[a.Next].Cm+lower.Loss;
        if (fall<=0) return false;
        lower.Space=std::min(lower.Space,fall-1);
    }
    for (auto it=order.rbegin();it!=order.rend();++it)
    {
        const int k=*it;
        auto& a=land[k];
        auto& debris=load[k];
        if (debris.Fine<0) continue;
        // Gravel settles before fines on runout. A sheltered shelf
        // traps fines first. A cell never receives its own removed load.
        const bool hollow=a.Loss>0 && w.Nodes[k].Curvature>0.;
        const int fines=std::min(a.Space,debris.Fine);
        a.Blocks=std::min(a.Space-(hollow ? fines : 0),debris.Stone);
        const int soil=std::min(a.Space-a.Blocks,fines);
        a.Deposit=a.Blocks+soil;
        sum.FinesCm+=soil;
        sum.TalusCm+=a.Blocks;
        a.Removed=a.Loss;
        sum.CutCm+=a.Loss;
        const int blocks=int(a.Loss*(.26+.46*w.Nodes[k].Hardness));
        debris.Fine+=a.Loss-blocks-soil;
        debris.Stone+=blocks-a.Blocks;
        // A broad talus cone can split across several lower faces.
        // Reserve enough vertical separation for the entire possible
        // deposit. The previous fall line carries the remainder and all
        // long-travel sediment through the protected shore to the ocean.
        if (!a.Locked && (debris.Stone>0 || debris.Fine>0))
        {
            int weights[6]{};
            std::int64_t total=0;
            const int head=w.Nodes[k].Cm-a.Loss;
            for (int i=0;i<6;++i)
            {
                const int d=RF::Edges[i],q=k+d;
                const auto& other=land[q];
                if (other.Locked || load[q].Fine<0 || w.Nodes[q].Cm>=w.Nodes[k].Cm) continue;
                const int drop=head-(w.Nodes[q].Cm-other.Loss+other.Space);
                if (drop<=0) continue;
                // More weight to steep downhill faces, compensating for
                // diagonal length. All ties use the original edge order.
                const int grade=drop*(i<4 ? 100 : 71)/100;
                weights[i]=grade*grade;
                total+=weights[i];
            }
            if (total)
            {
                const auto start=debris;
                for (int i=0;i<6;++i)
                {
                    if (!weights[i]) continue;
                    const int q=k+RF::Edges[i];
                    const int gravel=int(std::int64_t(start.Stone)*weights[i]/total);
                    const int silt=int(std::int64_t(start.Fine)*weights[i]/total);
                    load[q].Stone+=gravel;
                    load[q].Fine+=silt;
                    debris.Stone-=gravel;
                    debris.Fine-=silt;
                }
            }
        }
        auto& down=load[a.Next];
        if (down.Fine<0 && (debris.Fine || debris.Stone)) return false;
        if (w.Nodes[a.Next].Cm<=0) sum.ExportCm+=debris.Fine+debris.Stone;
        else if (down.Fine>=0)
        {
            down.Fine+=debris.Fine;
            down.Stone+=debris.Stone;
        }
    }
    return sum.FinesCm>0 && sum.CutCm==sum.TalusCm+sum.FinesCm+sum.ExportCm;
}
}

inline World Generate(const Coast::Field& f,Ledger* output=nullptr)
{
    if (output) *output={};
    if (f.Seed!=204 || f.Radius!=Half || f.Relief!=84.) return {};
    auto w=Drumlins::Generate(f);
    if (!w.Valid() || w.Digest!=0x845b1ddbu) return {};
    Ledger sum;
    RF::Land land(Count);
    if (!Retreat::Slide(w,land,sum) || !RF::Rebuild(w,land,sum.ExportCm)) return {};
    if (w.Digest!=Signature) return {};
    w.Producer=Producer;
    if (output) *output=sum;
    return w;
}
}
