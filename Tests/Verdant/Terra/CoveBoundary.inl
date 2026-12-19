// Part of the CovePatch driver. Uses the actual test bed and frozen stand.
// Independent upper bounds from the actual projected triangle boxes,
// including the final indexed positions. A claimed clearance may be
// smaller than this distance, never greater.
static void CheckWaterBounds(const C::BoundarySurvey& survey,const Candidate& surface)
{
    using B=C::BoundarySurvey;
    const auto faces=surface.Indices();
    const auto vertices=surface.Positions();
    int coast=0,channel=0;
    for (int n=0;n<int(faces.size());n+=3)
    {
        const int a=faces[n],b=faces[n+1],c=faces[n+2];
        const auto& u=vertices[a];
        const auto& v=vertices[b];
        const auto& w=vertices[c];
        const bool low=std::min({u.Z,v.Z,w.Z})<=120.;
        const bool fit=std::max({a,b,c})>=V::Count && std::max({a,b,c})<129673;
        if (!low && !fit) continue;
        const double x0=.01*std::min({u.X,v.X,w.X}),x1=.01*std::max({u.X,v.X,w.X});
        const double y0=.01*std::min({u.Y,v.Y,w.Y}),y1=.01*std::max({u.Y,v.Y,w.Y});
        if (x1+36.<B::Left || y1+36.<B::Bottom ||
            x0-36.>B::Left+B::Side-1 || y0-36.>B::Bottom+B::Side-1) continue;
        coast+=low;
        channel+=fit;
        for (int j=B::Bottom;j<B::Bottom+B::Side;++j)
        for (int i=B::Left;i<B::Left+B::Side;++i)
        {
            const auto z=survey.Read(i,j);
            const double x=std::abs(i-std::clamp(double(i),x0,x1));
            const double y=std::abs(j-std::clamp(double(j),y0,y1));
            if (low) assert(*z.CoastM<=std::hypot(x,y)+1.e-9);
            if (fit) assert(*z.ChannelM<=std::hypot(std::max(0.,x-4.),std::max(0.,y-4.))+1.e-9);
            assert(*z.WaterM<=std::hypot(x,y)+1.e-9);
        }
    }
    std::printf("water envelopes checked low=%d fitted=%d across %d stations\n",coast,channel,B::Samples);
    assert(coast && channel);
}

static void BoundaryChecks(const V::World& w,Mesh& m,const C::Permit& id,
                           const std::vector<C::Exclusion>& masks)
{
    using B=C::BoundarySurvey;
    using K=C::ContactKind;
    using Input=C::SurveyInput<Vec>;
    std::vector<C::FloorContact> floor;
    for (int y=B::Bottom;y<B::Bottom+B::Side;++y)
    for (int x=B::Left;x<B::Left+B::Side;++x)
    {
        // Reconstructed floor. Synthetic contact kinds, no game-thread
        // Confluence samples or authority in this portable test.
        const double h=100.*w.At(x,y)->ElevationM;
        floor.push_back({x,y,h,h<=0.?K::Wet:K::Dry});
    }
    C::SurveyStamp frozen{id,89,113,46,true,true,true};
    frozen.Base.Approved=frozen.Base.SurveyComplete=false;
    auto live=frozen;
    live.Base=id;
    struct Owner
    {
        const V::World* Grid;
        struct Guid { unsigned A=9,B=7,C=3,D=1; } WorldId{};
        int AuthoredRevision=1;
        bool Solo=true;
        const V::World* ReadyValley() const {return Grid;}
        bool IsVerdantCove() const {return Solo;}
    };
    Owner island{&w};
    assert(live.Ready(island)==&w);
    island.Grid=nullptr; assert(!live.Ready(island)); island.Grid=&w;
    ++island.WorldId.A; assert(!live.Ready(island)); --island.WorldId.A;
    island.Solo=false; assert(!live.Ready(island)); island.Solo=true;
    ++island.AuthoredRevision; assert(!live.Ready(island)); --island.AuthoredRevision;
    const Input input{frozen,m.Faces,m.P,floor,std::span<const C::Exclusion>(masks),
        std::span<const C::Exclusion>{}};
    const auto begin=Clock::now();
    const auto result=B::Evaluate(frozen.Ready(island),frozen,input);
    const auto timed=[](auto t){return std::chrono::duration<double,std::milli>(Clock::now()-t).count();};
    const double first=timed(begin);
    assert(result && result->Current(&w,live) && !result->Current(nullptr,live));
    assert(!result->Stage<Vec>(&w,frozen,m.Faces,m.P));
    assert(!result->Read(B::Left-1,0).Valid && !result->Read(57,B::Bottom+B::Side).Valid);
    int wet=0,blocked=0,coastal=0,clear=0;
    double nearChannel=32.;
    for (const auto& q:floor)
    {
        const auto b=result->Read(q.X,q.Y);
        assert(b.Usable() && b.WaterM && b.CoastM && b.ChannelM);
        assert(std::abs(100.*b.FloorM-q.FloorCm)<1.e-9);
        assert(*b.WaterM==std::min(*b.CoastM,*b.ChannelM));
        if (q.FloorCm<=120.) assert(*b.CoastM==0.);
        if (q.Kind==K::Wet) {assert(!b.Cleared && *b.WaterM==0.);++wet;}
        const bool covered=std::any_of(masks.begin(),masks.end(),[&](C::Exclusion a){
            return q.X>=a.MinX && q.X<=a.MaxX && q.Y>=a.MinY && q.Y<=a.MaxY;
        });
        assert(b.Cleared==(q.Kind==K::Dry && !covered));
        blocked+=covered;
        coastal+=*b.CoastM<=24.;
        clear+=b.Cleared && *b.CoastM>24. && *b.ChannelM>16.;
        nearChannel=std::min(nearChannel,*b.ChannelM);
    }
    const auto staged=result->Stage<Vec>(&w,live,m.Faces,m.P);
    assert(staged);
    const auto h=staged->SampleCm(id,5700.,4000.);
    assert(h);
    std::printf("survey nodes=%zu wet=%d blocked=%d coast24=%d clear=%d min_channel=%.3f "
        "station_cm=%.2f owned=%zu first_ms=%.4f\n",floor.size(),wet,blocked,coastal,clear,
        nearChannel,h->HeightCm,result->Bytes(),first);
    assert(h->Refined && std::abs(h->HeightCm-3709.)<1.e-8);
    const auto proposal=C::Prepare(w,id,m.Faces,input.Bed,masks,
        [&](int x,int y){return result->Read(x,y);});
    assert(proposal);
    Verify(w,m,*proposal,masks);
    CheckSurface(*staged,m,*proposal);
    CheckWaterBounds(*result,*staged);
    Camera(w,*proposal,*staged);

    // A separate external survey contributes sub-grid road and edit cuts.
    const C::Exclusion roads[]={{50.,40.05,76.,40.12},{54.05,38.02,54.13,38.09}};
    auto extra=input;
    ++extra.Stamp.FootprintRevision;
    ++extra.Stamp.Base.Key.Exclusions;
    extra.External=std::span<const C::Exclusion>(roads);
    auto revised=extra.Stamp;
    revised.Base.Approved=revised.Base.SurveyComplete=true;
    assert(!result->Current(&w,revised) && !result->Stage<Vec>(&w,revised,m.Faces,m.P));
    const auto guarded=B::Evaluate(&w,revised,extra);
    assert(guarded);
    const auto withRoad=guarded->Stage<Vec>(&w,revised,m.Faces,m.P);
    assert(withRoad);
    for (auto p:{Vec{5700.,4006.,0.},Vec{5410.,3804.,0.}})
    {
        const auto z=withRoad->SampleCm(revised.Base,p.X,p.Y);
        assert(z && !z->Refined);
    }

    auto denied=[&](const C::SurveyStamp& s)
    {
        assert(!result->Current(&w,s) && !B::Evaluate(&w,s,input));
    };
    auto stale=live; ++stale.BuildToken; denied(stale);
    stale=live; ++stale.WaterRevision; denied(stale);
    stale=live; ++stale.FootprintRevision; denied(stale);
    stale=live; ++stale.Base.GeometryRevision; denied(stale);
    stale=live; ++stale.Base.Key.Overlay; denied(stale);
    stale=live; ++stale.Base.Key.Exclusions; denied(stale);
    stale=live; ++stale.Base.Key.WorldId[0]; denied(stale);
    stale=live; stale.Base.Key.Patch.Version=7; denied(stale);
    auto reject=[&](const Input& bad){assert(!B::Evaluate(&w,bad.Stamp,bad));};
    assert(!B::Evaluate(nullptr,live,input));
    auto bad=input; bad.Stamp.NoOtherWater=false; reject(bad);
    bad=input; bad.Stamp.OriginalSolo=false; reject(bad);
    bad=input; bad.Stamp.WaterEnvelopeConfirmed=false; reject(bad);
    bad=input; bad.Stamp.WaterRevision=0; reject(bad);
    bad=input; bad.Stamp.Base.Key.Patch.Version=7; reject(bad);
    bad=input; bad.Stand.reset(); reject(bad);
    bad=input; bad.External.reset(); reject(bad);
    bad=input; bad.Contacts=bad.Contacts.first(B::Samples-1); reject(bad);
    bad=input; bad.Bed=bad.Bed.first(V::Count); reject(bad);
    bad=input; bad.Faces=bad.Faces.first(3); reject(bad);
    const std::vector<C::Exclusion> many(2049-masks.size());
    bad=input; bad.External=std::span<const C::Exclusion>(many); reject(bad);
    const C::Exclusion invalid[]={{50.,0.,NAN,2.}};
    bad=input; bad.External=std::span<const C::Exclusion>(invalid); reject(bad);
    auto& q=floor[(40-B::Bottom)*B::Side+57-B::Left];
    const auto saved=q;
    q.Kind=K::Unknown; reject(input);
    q.Kind=K::Wet; reject(input);
    q=saved; q.X+=1; reject(input);
    q=saved; q.FloorCm+=.01; reject(input);
    q=saved; q.FloorCm=NAN; reject(input);
    q=saved;
    const int anchor=V::Index(141,137);
    m.P[anchor].Z-=1.; reject(input); m.P[anchor].Z+=1.;
    assert(result->Read(57,40).FloorM==.01*saved.FloorCm);
    std::vector<double> ms,all;
    for (int pass=0;pass<20;++pass)
    {
        const auto t=Clock::now();
        const auto replay=B::Evaluate(&w,live,input);
        ms.push_back(timed(t));
        assert(replay);
        const auto next=replay->Stage<Vec>(&w,live,input.Faces,input.Bed);
        all.push_back(timed(t));
        assert(next && replay->Current(live.Ready(island),live) && next->Current(live.Base));
        assert(!replay->Current(live.Ready(island),revised));
        const auto same=[](auto a,auto b){return std::equal(a.begin(),a.end(),b.begin(),b.end());};
        assert(same(staged->Positions(),next->Positions()) && same(staged->Indices(),next->Indices()) &&
            same(staged->CellOffsets(),next->CellOffsets()) && same(staged->Replacements(),next->Replacements()));
        for (const auto& node:floor)
        {
            const auto a=replay->Read(node.X,node.Y),b=result->Read(node.X,node.Y);
            assert(a.FloorM==b.FloorM && a.Cleared==b.Cleared && a.Valid==b.Valid &&
                a.CoastM==b.CoastM && a.ChannelM==b.ChannelM && a.WaterM==b.WaterM);
        }
    }
    std::sort(ms.begin(),ms.end());
    std::sort(all.begin(),all.end());
    std::printf("screened survey + stage p50/95/worst_ms=%.4f/%.4f/%.4f\n",all[9],all[18],all.back());
    std::printf("PASS boundary survey replay p50/95/worst_ms=%.4f/%.4f/%.4f capture_bytes=%zu\n",
        ms[9],ms[18],ms.back(),floor.size()*sizeof(C::FloorContact));
}
