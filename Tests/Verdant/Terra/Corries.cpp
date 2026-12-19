#include "Verdant/Terra/Corries.h"
#include "CragProof.h"
namespace C=V::Corries;
// Check right-angle faces and the 45-degree sectors at their other corners.
static double Descent(const V::World& w,int k)
{
    double steepest=0.;
    constexpr int row=V::Width;
    constexpr int ring[]={1,row,row-1,-1,-row,1-row,1};
    for (int i=0;i<6;++i)
    {
        const int a=k+ring[i],b=k+ring[i+1];
        const double ax=V::X(a)-V::X(k),ay=V::Y(a)-V::Y(k),az=.01*(w.HeightCm(k)-w.HeightCm(a));
        const double bx=V::X(b)-V::X(k),by=V::Y(b)-V::Y(k),bz=.01*(w.HeightCm(k)-w.HeightCm(b));
        const double det=ax*by-bx*ay;
        assert(det>0.);
        const double gx=(az*by-bz*ay)/det,gy=(bz*ax-az*bx)/det;
        steepest=std::max(steepest,az/std::hypot(ax,ay));
        if (ax*gy>=ay*gx && gx*by>=gy*bx) steepest=std::max(steepest,std::hypot(gx,gy));
    }
    return steepest;
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const Coast::Field f{232,512.,84.};
    const auto base=V::Drumlins::Generate(f);
    const Coast::Field control204{204,512.,84.};
    assert(V::Storm::Generate(control204).Digest==0x4a250c54u);
    assert(V::Till::Generate(control204).Digest==0x9d70615fu);
    assert(V::Spurs::Generate(control204).Digest==0xe5254341u);
    assert(!V::Storm::Generate(f).Valid());

    const auto start=Clock::now();
    const auto w=C::Generate(f);
    const double ms=Elapsed(start);
    std::printf("digest=%08x\n",w.Digest);
    assert(C::Matches(f,8,w.Producer,w.Digest) && w.Valid());
    assert(!C::Generate({204,512.,84.}).Valid() && !C::Generate({233,512.,84.}).Valid());
    assert(!C::Matches(f,7,w.Producer,w.Digest) && !C::Matches(f,8,base.Producer,base.Digest));
    assert(!C::Matches({232,256.,84.},8,w.Producer,w.Digest));
    assert(C::Generate(f).Nodes==w.Nodes);
    int over=0,changed=0,large=0,shore=0;
    for (int k=0;k<V::Count;++k)
    {
        const auto& a=w.Nodes[k];
        const auto& b=base.Nodes[k];
        assert(a.ChannelM==b.ChannelM && a.CoastM==b.CoastM && (a.Cm>0)==(b.Cm>0));
        if (a.TalusM>b.TalusM+.005f) over+=Descent(w,k)>.620001;
        if (a.Cm==b.Cm) continue;
        assert(a.Cm>130 && b.Cm>130);
        for(int d:V::Crags::Rockfall::Edges) assert(base.HeightCm(k+d)>130);
        ++changed;
        large+=std::abs(a.Cm-b.Cm)>=100;
        shore+=a.CoastM<24.;
    }
    std::printf("changed=%d large=%d near shore=%d\n",changed,large,shore);
    assert(changed>3000 && large>500 && shore>100);
    std::printf("over=%d\n",over);

    int stones=0;
    const auto sample=[&](int k){return w.HeightCm(k);};
    for (int i=-93;i<93;++i)
    for (int j=-93;j<93;++j)
    {
        Coast::StoneSite s;
        if (Coast::BoulderAt(f,i,j,true,sample,s)) stones+=V::BoulderSupported(8,s,sample);
    }
    assert(stones==1537 && over==0);
    std::printf("supported boulders %d\n",stones);
    const auto grid=Verdant::FValleyGrid::Prepare(f,w);
    assert(grid && grid->Digest()==w.Digest);
    TerrainCheck::River control(base),study(w);
    auto& r=study.Course;
    auto& q=study.Budget;
    const auto gate=Clock::now();
    auto pass=C::Inspect(f,8,w,r,q);
    const double inspect=Elapsed(gate);
    assert(pass && !U::Inspect(f,8,w,r,q) && !C::Inspect(f,8,base,r,q));
    auto broken=q;
    broken.Supply[19]=std::numeric_limits<double>::quiet_NaN();
    assert(!C::Inspect(f,8,w,r,broken));
    broken=q;
    broken.Gains[450]*=.5;
    assert(!C::Inspect(f,8,w,r,broken));
    auto wrong=study.Rocks;
    wrong[2].X+=.1;
    r.Rocks=wrong;
    assert(!C::Inspect(f,8,w,r,q));
    r.Rocks=study.Rocks;
    const auto& p=pass->Route;
    const auto walk=Approach(w,r,p,grid);
    assert(walk.Starts==8 && walk.Forward>2.9 && walk.Cross>1.25 && p.MaxGrade<.18);
    // The legacy forest would block the separate side continuation.
    // Require a fresh stand and the real sweep before enabling travel.
    assert(walk.Resume<0.);
    StockFixture legacy(w,[](const auto& s,const auto& h){return V::BoulderSupported(8,s,h);});
    for (const auto& a:legacy.Stones)
        assert(std::hypot(a.X-std::clamp(a.X,47.718,56.558),a.Y-3.463)>.44+a.R+.20);

    std::printf("grade=%.4f min=%.3f max=%.3f starts=%d gaps=%.4f/%.4f/%.4f\n",
        p.MaxGrade,p.LowestM,p.HighestM,walk.Starts,walk.Forward,walk.Cross,walk.Resume);
    std::printf("digest=%08x gen=%.3f fit=%.3f check=%.3f signed=%.8g sea=%.2f\n",
        w.Digest,ms,study.FitMs,inspect,pass->MaxFluxErrorM3s,Waterline(w));
    double narrow=100.,wide=0.,high=0.,low=100.,bend=0.;
    for (int i=0;i<q.End;++i)
    {
        narrow=std::min(narrow,r.Width[i]);
        wide=std::max(wide,r.Width[i]);
        high=std::max(high,r.Apron[i]);
        low=std::min(low,r.Apron[i]);
        bend+=std::abs(r.Turn[i]);
    }
    std::printf("bank half-width %.3f..%.3f apron %.3f..%.3f bend %.3f margin %.3f\n",
            narrow,wide,low,high,bend,p.BankClearanceM);
    control.Stock(base); study.Stock(w);
    int bank[2]{},gravel[2]{};
    for (const auto& [key,t]:study.Nodes)
    {
        if(t.Depth>0. || t.Gravel<=.05 || t.Along>r.Path[study.Mouth].Along) continue;
        const double z=w.At(.25*key.first,.25*key.second)->ElevationM;
        ++gravel[t.Cross>0.];
        if(z-t.Bed>.05) ++bank[t.Cross>0.];
    }
    std::printf("dry gravel %d %d incised %d %d\n",gravel[0],gravel[1],bank[0],bank[1]);
    assert(wide-narrow>1.9 && high-low>2.3 && bend>4.9 && bank[0]>3500 && bank[1]>3500);
    assert(study.Nodes.size()==65425 && study.Rocks.size()==3);
    TerrainCheck::CompareCreek(control,study);
    for(const auto& s:study.Sites) assert(Seated(w,r,s)>.5);
    for(double x:{17.,32.,43.5}) TerrainCheck::ReadProfile(w,x,false);
    Fields(w); Seams(w);
    std::puts("PASS Corries terrain and supported river");
}
