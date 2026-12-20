#pragma once
#include "Verdant/Terra/ProvinceTransfer.h"
#include "Verdant/Terra/ProvinceSections.h"
#include <cassert>
#include <cstdio>

#ifdef NDEBUG
#error Keep the assertions in the terrain proofs
#endif

namespace Terra::Province::Proof
{
inline double Gap(const Ground& g,const Station& p)
{
    const auto f=g.Face(p.X,p.Y);
    assert(f);
    return p.StageM-f->Height(p.X,p.Y);
}

inline void Channel(const Ground& g,const Detail::Network& original,int r)
{
    const auto line=g.Course(r);
    const auto& old=original.Line[r];
    assert(!line.empty() && line.size()==old.size());
    double depth=1.e6,at=0.,junction=1.e6;
    for (int j=0;j<int(line.size());++j)
    {
        const auto& b=line[j];
        const auto& p=old[j];
        assert(p.X==b.X && p.Y==b.Y && p.AlongM==b.AlongM);
        if (!j) continue;
        const auto& a=line[j-1];
        assert(b.StageM<=a.StageM && b.AlongM>a.AlongM && b.AreaM2>=a.AreaM2);
        const bool join=r ? line.back().AlongM-b.AlongM<=12. :
            std::min(std::abs(line[g.Junction(1)].AlongM-b.AlongM),
                     std::abs(line[g.Junction(2)].AlongM-b.AlongM))<=12.;
        for (double offset:{0.,-.45,.45})
        {
            if (!join && offset!=0.) continue;
            const double u=offset*(a.Y-b.Y)/(b.AlongM-a.AlongM);
            const double v=offset*(b.X-a.X)/(b.AlongM-a.AlongM);
            const auto q=Sections::Trace(g,{a.X+u,a.Y+v,a.StageM},{b.X+u,b.Y+v,b.StageM});
            assert(q);
            if (join) junction=std::min(junction,q->MinimumM);
            if (offset==0. && q->MinimumM<depth) {depth=q->MinimumM;at=a.AlongM+q->MinAtM;}
        }
    }
    std::printf("reach %d n=%zu area=%u minCentre=%.6f at=%.3f join(+/-0.45m)=%.6f\n",
        r,line.size(),line.back().AreaM2,depth,at,junction);
    assert(depth>0. && junction>0. && junction<1.e6);
}

inline void Cascade(const Ground& g,int r)
{
    const auto line=g.Course(r);
    const auto drop=g.Drop(r);
    const auto bowl=g.Headwater(r);
    assert(drop && bowl);
    const auto& f=*drop;
    const auto& s=*bowl;
    assert(s.Centre>0 && s.Centre<s.Exit && s.Exit<f.Upper && f.Lower==f.Upper+1 &&
        f.Lower<f.Pool && f.Pool<f.Tail && f.Tail<(r?int(line.size())-1:g.Junction(1)));
    const auto& h=line[s.Centre];const auto& a=line[f.Upper];const auto& b=line[f.Lower];
    const auto& pool=line[f.Pool];
    const double gap=Gap(g,a),head=Gap(g,h),foot=Gap(g,b),plunge=Gap(g,pool);
    const double dz=a.StageM-b.StageM,run=b.AlongM-a.AlongM;
    const double bed=dz-gap+foot;
    std::printf("reach %d head=%d/%d XY=%.5f,%.5f drop=%d/%d/%d/%d "
        "lipXY=%.5f,%.5f lowerXY=%.5f,%.5f stage=%.5f->%.5f fall=%.4f run=%.4f "
        "bedFall=%.4f grade=%.4f gaps(head lip foot pool)=%.4f %.4f %.4f %.4f\n",
        r,s.Centre,s.Exit,h.X,h.Y,f.Upper,f.Lower,f.Pool,f.Tail,
        a.X,a.Y,b.X,b.Y,a.StageM,b.StageM,dz,run,bed,bed/run,head,gap,foot,plunge);
    assert(h.HalfWidthM>line[s.Exit].HalfWidthM && head>Gap(g,line[s.Exit]));
    assert(dz>=4. && bed>run && gap>0. && foot>0. && plunge>gap && plunge>Gap(g,line[f.Tail]));
    for (int j:{s.Centre,f.Upper,f.Lower,f.Pool})
    {
        const auto banks=Sections::Across(g,r,std::size_t(j),16.);
        assert(banks);
        const auto& l=banks->Left;const auto& q=banks->Right;
        std::printf(" %d stage %.4f mesh %.4f firstDry L/R (-1 open) %.4f %.4f rewet %d/%d\n",
            j,line[j].StageM,line[j].StageM-Gap(g,line[j]),l.FirstDryM.value_or(-1.),
            q.FirstDryM.value_or(-1.),int(l.Reenters),int(q.Reenters));
    }
}

inline void Accounting(const Ground& g)
{
    // Core's pre-capacity fixture only. The caller owns the source law.
    const auto q=Transfer::Route(g,[](int,int j,std::uint32_t m2){
        return .000012*m2+(j==0?.35:0.);});
    assert(q && q->AreaM2==g.Stats().RiverM2 && q->Terrain==g.Digest());
    for (int r:{1,2,0})
    {
        const auto& arm=q->Line[r];
        const double want=.000012*g.Course(r).back().AreaM2+(r?.35:1.05);
        std::printf("flux %d supplied %.9f m3/s expected %.9f\n",r,arm.back().OutM3s,want);
        assert(std::abs(arm.back().OutM3s-want)<1.e-9);
        if (!r) continue;
        const int j=g.Junction(r);
        const auto& trunk=q->Line[0];
        const auto& m=trunk[j];
        assert(m.BranchM3s==arm.back().OutM3s && trunk[j-1].BranchM3s==0.);
        std::printf("merge %d + %d local %u m2 %.9f + %.9f + %.9f = %.9f\n",
            j,r,m.LocalM2,trunk[j-1].OutM3s,m.BranchM3s,m.LocalM3s,m.OutM3s);
        assert(std::abs(m.OutM3s-trunk[j-1].OutM3s-m.BranchM3s-m.LocalM3s)<1.e-10);
    }
    assert(!Transfer::Route(g,[](int,int,std::uint32_t){return -1.;}));
    assert(!Transfer::Route(g,[&](int r,int j,std::uint32_t)->std::optional<double>{
        if (!r && j==g.Junction(2)) return {};
        return 0.;}));
}

inline void Water(const Ground& g,const Verdant::Province::Chart& chart)
{
    assert(g.Valid() && g.ChartSignature()==chart.Signature());
    Detail::Network control;
    assert(control.Build(chart));
    assert(!g.Drop(-1) && !g.Headwater(3) && g.Mouth()==control.Mouth);
    assert(g.Junction(1)==control.Join[1] && g.Junction(2)==control.Join[2]);
    for (int r=0;r<3;++r)
    {
        Channel(g,control,r);
        if (g.Drop(r)) Cascade(g,r);
    }
    const auto& mouth=g.Course(0)[g.Mouth()];
    assert(mouth.StageM==0. && mouth.X==chart.Main[7].X && mouth.Y==chart.Main[7].Y);
    std::printf("mouth %d runs %.3f %.3f widths %.3f %.3f gap %.4f\n",
        g.Mouth(),g.Estuary().Left.RunM,g.Estuary().Right.RunM,mouth.LeftM,mouth.RightM,Gap(g,mouth));
    Accounting(g);
}
}
