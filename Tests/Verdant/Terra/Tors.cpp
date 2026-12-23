#include "Verdant/Terra/Aretes.h"
#include "CragProof.h"
namespace C=V::Tors;
// Independently project the full gradient into the six incident sectors.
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

// Offline destination preflight. Wildwood and Aretes have identical
// v8 recipe parameters. Check both the saved digest and the actual
// producer, then rebuild the height digest like the island join.
static bool Coarse204(const Coast::Field& field,int version,Coast::U32 saved,const V::World& w)
{
    if (field.Seed!=204 || field.Seed!=w.Field.Seed || field.Radius!=w.Field.Radius ||
        field.Relief!=w.Field.Relief || saved!=w.Digest) return false;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (w.TrialFloor) return false;
#endif
    if (!U::Matches(field,version,w.Producer,saved) &&
        !V::Aretes::Matches(field,version,w.Producer,saved)) return false;
    const auto grid=Verdant::FValleyGrid::Prepare(field,w);
    return grid && grid->Digest()==saved;
}

static void Ice(const V::World& old)
{
    namespace I=V::Aretes;
    const auto& f=old.Field;
    C::Ledger mass;
    const auto start=Clock::now();
    const auto w=I::Generate(f,&mass);
    const auto ms=Elapsed(start);
    assert(w.Valid() && I::Matches(f,8,w.Producer,w.Digest) && !C::Matches(f,8,w.Producer,w.Digest));
    assert(!I::Matches(f,7,w.Producer,w.Digest) && !I::Generate({232,512.,84.}).Valid());
    assert(Coarse204(f,8,0x845b1ddbu,old) && Coarse204(f,8,I::Signature,w));
    assert(!Coarse204(f,8,I::Signature,old) && !Coarse204(f,8,old.Digest,w));
    assert(!Coarse204(f,8,0,w) && !Coarse204(f,7,I::Signature,w));
    assert(!Coarse204({232,512.,84.},8,I::Signature,w) && !Coarse204({204,512.,83.},8,I::Signature,w));
    auto stale=w;
    stale.Producer=old.Producer;
    assert(!Coarse204(f,8,I::Signature,stale));
    stale.Producer=w.Producer;
    ++stale.Nodes[V::Index(130,130)].Cm;
    assert(!Coarse204(f,8,I::Signature,stale));
    assert(mass.CutCm==mass.FinesCm+mass.TalusCm && mass.TalusCm==67144 && mass.FinesCm==11332);
    assert(mass.Melt.CutCm==mass.Melt.ExportCm+mass.Melt.FanCm);
    // The changed catchment can redistribute dry outwash. The signed
    // water, landing and total height over that corridor stay fixed.
    const auto landing=V::Till::Generate(f);
    int changed=0,large=0,slides=0,net=0,redistributed=0;
    for (int k=0;k<V::Count;++k)
    {
        const auto& a=old.Nodes[k];
        const auto& b=w.Nodes[k];
        const int cm=b.Cm-a.Cm;
        if (V::X(k)>=-16 && V::X(k)<=68 && std::abs(V::Y(k))<=12)
        {
            net+=cm;
            if (cm) assert(V::X(k)>=-8 && V::X(k)<=64 && std::hypot(V::X(k),V::Y(k))>5. &&
                a.ChannelM>27. && a.Cm>440 && a.CoastM>26.);
            const int delta=b.Cm-landing.Nodes[k].Cm;
            redistributed+=delta!=0;
            assert(std::abs(delta)<=20);
        }
        else if (a.ChannelM<26. || a.Cm<650 || a.CoastM<12.) assert(!cm);
        changed+=cm!=0;
        large+=std::abs(cm)>=100;
        if (b.TalusM>a.TalusM+.005f)
        {
            ++slides;
            assert(Descent(w,k)<=.620001);
        }
    }
    assert(!net && redistributed==9);
    assert(w.Nodes==I::Generate(f).Nodes && slides>1000 && large>1000);
    std::printf("Aretes %08x changed=%d major=%d talus=%d gen_ms=%.3f melt=%d export=%d\n",
        w.Digest,changed,large,slides,ms,mass.Melt.CutCm,mass.Melt.ExportCm);
    TerrainCheck::River base(old),fit(w);
    const auto proof=I::Inspect(f,8,w,fit.Course,fit.Budget);
    assert(proof && !I::Inspect(f,8,old,fit.Course,fit.Budget));
    const auto grid=Verdant::FValleyGrid::Prepare(f,w);
    assert(grid && grid->Digest()==w.Digest);
    const auto walk=Approach(w,fit.Course,proof->Route,grid);
    std::printf("arrival %d forward=%.3f turn=%.3f resume=%.3f flux=%.9g\n",
        walk.Starts,walk.Forward,walk.Cross,walk.Resume,proof->MaxFluxErrorM3s);
    assert(walk.Clear() && walk.Starts>=7 && walk.Forward>1.8 && proof->Route.MaxGrade<.22);
    base.Stock(old);
    fit.Stock(w);
    TerrainCheck::CompareCreek(base,fit);
    for (const auto& s:fit.Sites) assert(Seated(w,fit.Course,s)>.015);
    Fields(w);
    Seams(w);
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const Coast::Field f{204,512.,84.};
    const auto base=V::Drumlins::Generate(f);
    Ice(base);
    const auto prior=V::Till::Generate(f);
    const auto start=Clock::now();
    C::Ledger ledger;
    const auto w=C::Generate(f,&ledger);
    const double ms=Elapsed(start);
    std::printf("digest=%08x\n",w.Digest);
    assert(C::Matches(f,8,w.Producer,w.Digest) && !C::Generate({205,512.,84.}).Valid());
    assert(!C::Matches(f,7,w.Producer,w.Digest) && !C::Matches(f,8,prior.Producer,w.Digest));
    assert(w.Nodes==C::Generate(f).Nodes);
    const auto former=V::Couloirs::Generate(f);
    int over=0,added=0,priorOver=0;
    for (int k=0;k<V::Count;++k)
    {
        if (w.Nodes[k].TalusM>former.Nodes[k].TalusM+.005f) {++added; over+=Descent(w,k)>.620001;}
        if (w.Nodes[k].TalusM>base.Nodes[k].TalusM+.005f && Descent(w,k)>.620001)++priorOver;
    }
    std::printf("over prior=%d added=%d\n",priorOver,added);
    std::printf("over=%d\n",over);
    assert(over==0 && priorOver==0);
    assert(ledger.CutCm==75294 && ledger.TalusCm==64462 && ledger.FinesCm==10832);
    int net=0,cut=0,filled=0;
    for (int k=0;k<V::Count;++k)
    {
        const auto& a=former.Nodes[k];
        const auto& b=w.Nodes[k];
        assert(a.ChannelM==b.ChannelM && a.CoastM==b.CoastM);
        if (a.Cm<650 || a.ChannelM<26. || a.CoastM<12. ||
            (V::X(k)>=-16 && V::X(k)<=68 && std::abs(V::Y(k))<=12)) assert(a.Cm==b.Cm);
        const int cm=b.Cm-a.Cm;
        net+=cm;
        cut+=cm<0;
        filled+=cm>0;
        assert(b.SedimentM>=b.TalusM && b.TalusM>=0.f);
        assert(std::abs(.01*cm-(b.SedimentM-a.SedimentM-b.ScourM+a.ScourM))<.00001);
    }
    std::printf("eroded=%d deposits=%d net=%d cm\n",cut,filled,net);
    assert(cut>1000 && filled>1000 && !net);
    int stones=0;
    const auto sample=[&](int k){return w.HeightCm(k);};
    for (int i=-93;i<93;++i)
    for (int j=-93;j<93;++j)
    {
        Coast::StoneSite s;
        if (Coast::BoulderAt(f,i,j,true,sample,s)) stones+=V::BoulderSupported(8,s,sample);
    }
    assert(stones==1883);
    std::printf("supported boulders %d\n",stones);
    const auto grid=Verdant::FValleyGrid::Prepare(f,w);
    assert(grid && grid->Digest()==w.Digest);
    TerrainCheck::River control(base),study(w);
    auto& r=study.Course;
    auto& q=study.Budget;
    const auto gate=Clock::now();
    auto pass=C::Inspect(f,8,w,r,q);
    const double inspect=Elapsed(gate);
    assert(pass && !C::Inspect(f,8,prior,r,q) && !U::Inspect(f,8,w,r,q));
    const auto& p=pass->Route;
    const auto walk=Approach(w,r,p,grid);
    assert(walk.Clear() && walk.Starts>=7 && walk.Forward>1.8 && p.MaxGrade<.22);
    std::printf("grade=%.4f min=%.3f max=%.3f starts=%d gaps=%.4f/%.4f/%.4f\n",
        p.MaxGrade,p.LowestM,p.HighestM,walk.Starts,walk.Forward,walk.Cross,walk.Resume);
    std::printf("digest=%08x gen=%.3f fit=%.3f check=%.3f signed=%.8g sea=%.2f\n",
        w.Digest,ms,study.FitMs,inspect,pass->MaxFluxErrorM3s,Waterline(w));
    control.Stock(base); study.Stock(w);
    TerrainCheck::CompareCreek(control,study);
    for(const auto& s:study.Sites) assert(Seated(w,r,s)>.015);
    for(double x:{17.,32.,43.5}) TerrainCheck::ReadProfile(w,x,false);
    Fields(w); Seams(w);
    std::puts("PASS Tors rockfall, repose, arrival and exact supported stream");
}
