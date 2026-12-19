#include "UplandsFixture.h"

static void Run(unsigned seed,bool sweep)
{
    const Coast::Field f{seed,512.,84.};
    const auto begin=Clock::now();
    const auto w=U::Generate(f);
    const auto generation=Elapsed(begin);
    assert(w.Valid() && w.Producer==U::Producer);
    const auto grid=Verdant::FValleyGrid::Prepare(f,w);
    assert(grid && grid->Digest()==w.Digest && !A::Matches(f,8,w.Producer,w.Digest));
    A::Passage strip{};
    assert(A::Checks::Strip(w,strip));
    const auto z=[&](int k){return grid->HeightCm(k);};
    const auto ground=[&](double x,double y)
    {
        const auto t=Coast::RillFace(x/4.,y/4.);
        const int k=V::Index(t.X+128,t.Y+128);
        return t.At(z(k),z(k+t.Step),z(k+257*t.Step))*.01;
    };
    const auto trace=Coast::TraceCreek(f,V::DrainageVersion,true,z);
    assert(trace.Count==w.Course.Count);
    Coast::Rill r;
    r.Build(f,trace,z,true,true,true);
    r.FocusRapids();
    std::vector<Coast::StoneSite> sites;
    const auto obstacles=Obstacles(w,r,&sites);
    r.Rocks=obstacles;
    Coast::Catchment basin;
    basin.Gather(trace,z);
    Coast::Discharge q;
    const auto fit=Clock::now();
    q.Build(f,r,ground,true,&trace,&basin);
    const double fitMs=Elapsed(fit);
    const auto walk=Approach(w,r,strip,grid);
    const auto& tip=r.Path[r.Count-1];
    std::printf("id=%u/%08x starts=%d clear=%d min=%.3f/%.3f/%.3f height=%.2f/%.2f/%.2f grade=%.5f "
        "mouth=%.2f,%.2f rock=%zu q=%.8f basin=%.0f sections=%zu gen_ms=%.3f fit_ms=%.3f\n",
        seed,w.Digest,walk.Starts,walk.Clear(),walk.Forward,walk.Cross,walk.Resume,
        strip.OriginM,ground(24.,0.),strip.WalkEndM,strip.MaxGrade,tip.X,tip.Y,obstacles.size(),
        q.Rate,q.AreaM2,q.Supply.size(),generation,fitMs);
    if (!U::Find(f,8))
    {
        assert(sweep && !U::Inspect(f,8,w,r,q));
        return;
    }
    assert(walk.Clear());
    for (const auto& site:sites)
    {
        const double depth=Seated(w,r,site);
        std::printf("post-carve stone (%.3f,%.3f) minimum basal burial m=%.6f\n",site.X,site.Y,depth);
        std::fflush(stdout);
        assert(depth>=.015);
    }
    const auto check=Clock::now();
    const auto pass=U::Inspect(f,8,w,r,q);
    const auto gate=Elapsed(check);
    assert(pass);
    assert(w.Cost.ThermalM3>0. && w.Cost.HydraulicM3>0. && std::abs(w.Cost.BalanceErrorM3)<1.e-6);
    int terrace=0;
    for (int y=-144;y<=144;++y) terrace+=ground(48.,y)<15.;
    std::printf("length=%.2f waterline=%.2f below15_samples=%d right_wall_z_48_40=%.2f "
        "spring=%.8f bank_margin=%.2f flux_err=%.9g inspect_ms=%.4f\n",tip.Along,Waterline(w),
        terrace,ground(48.,40.),q.Spring,pass->Route.BankClearanceM,pass->MaxFluxErrorM3s,gate);
    Fields(w);
    Seams(w);
    const auto repeated=U::Generate(f);
    assert(repeated.Nodes==w.Nodes && repeated.Digest==w.Digest && repeated.Field.Seed==seed);
    Coast::Rill rerun;
    rerun.Build(f,repeated.Course,z,true,true,true);
    rerun.FocusRapids();
    const auto rocks=Obstacles(repeated,rerun);
    rerun.Rocks=rocks;
    Coast::Discharge budget;
    budget.Build(f,rerun,ground,true,&repeated.Course,&basin);
    assert(budget.Supply==q.Supply && budget.Gains==q.Gains && U::Inspect(f,8,repeated,rerun,budget)==pass);
    assert(!U::Inspect(f,7,w,r,q) && !U::Inspect({seed+1,512.,84.},8,w,r,q));
    auto bad=w;
    ++bad.Nodes[V::Index(139,130)].Cm;
    assert(!U::Inspect(f,8,bad,r,q));
    bad=w; bad.Producer=V::CoveRevision;
    assert(!U::Inspect(f,8,bad,r,q));
    bad=w; bad.Course.Points[3].Index=0;
    assert(!U::Inspect(f,8,bad,r,q));
    auto broken=q;
    broken.Gains[3]=NAN;
    assert(!U::Inspect(f,8,w,r,broken));
    broken=q; broken.Supply[3]=0.;
    assert(!U::Inspect(f,8,w,r,broken));
    if (!obstacles.empty())
    {
        auto stale=obstacles;
        stale.front().Top+=.01;
        r.Rocks=stale;
        assert(!U::Inspect(f,8,w,r,q));
        r.Rocks={};
        assert(!U::Inspect(f,8,w,r,q));
        Coast::Discharge open;
        open.Build(f,r,ground,true,&trace,&basin);
        r.Rocks=obstacles;
        assert(!U::Inspect(f,8,w,r,open));
    }
    auto changed=r;
    changed.HalfTurnTangent[1]=NAN;
    assert(!U::Inspect(f,8,w,changed,q));
    changed=r;
    changed.Path[changed.Count/2].Y=0.;
    assert(!U::Inspect(f,8,w,changed,q));
}

int main(int argc,char** argv)
{
    const bool sweep=argc==2 && std::string_view(argv[1])=="--sweep";
    assert(argc==1 || sweep);
    assert(!U::Generate({205,1024.,84.}).Valid() && !U::Generate({205,512.,85.}).Valid());
    if (sweep) for (unsigned s=201;s<=224;++s) Run(s,true);
    else for (auto s:U::Studies) Run(s.Terrain.Seed,false);
    for (const auto& t:A::Candidates)
    {
        const Coast::Field f{t.Seed,512.,84.};
        const auto cove=V::GenerateCove(f);
        std::printf("legacy Cove %u waterline=%.2f right_wall_z_48_40=%.2f\n",
            t.Seed,Waterline(cove),cove.At(48.,40.)->ElevationM);
        assert(cove.Producer==V::CoveRevision && cove.Digest==t.Digest && !U::Find(f,8));
        assert(!U::Matches(f,8,cove.Producer,cove.Digest));
        assert(V::Generate(f).Digest==(t.Seed==1166?0xed5ba057u:t.Seed==31?0x03ce88fau:0x29f974d6u));
        assert(TerraTest::Survey(t.Seed).Digest==(t.Seed==1166?0x84a44bd3u:t.Seed==31?0x4cd81ce2u:0x9ca87814u));
    }
    std::puts("PASS Uplands, stock approaches, signed river sections, field seams and legacy controls");
}
