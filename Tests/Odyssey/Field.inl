void Controls()
{
    int visits=0;
    const auto ramp=[&](Point a,Point b){
        ++visits;return .6*(b.X-a.X)<=.45 && Path::Range(a,b)<=.250000001;};
    assert(WalkStances({0,0},{2,0},ramp) && WalkStances({2,0},{0,0},ramp) && visits==16);
    const auto riser=[](Point a,Point b){return !(a.X<1. && b.X>=1.);};
    assert(!WalkStances({0,0},{2,0},riser) && WalkStances({2,0},{0,0},riser));
    assert(WalkStances({1,1},{1,1},ramp) && visits==17);
    std::vector<Frame> f(6);
    for(int i=0;i<6;++i){f[i].TravelM=i*2.;f[i].Open=.14;}
    assert(Sustained(f,3)==0.);
    f[3].Open=.87;assert(Sustained(f,3)==0.);
    f[4].Open=f[5].Open=.87;assert(std::abs(Sustained(f,3)-.73)<1.e-9);
    f[2].Open=-1.;assert(Sustained(f,3)<0.);
    Water site{};site.Connected=true;site.Site={1,1,4,9};site.GrossM=7.;
    Supply q{site.Site,2,1,1,1,1,.5,.05,.05,.05,1.,.65,true,true,true};
    assert(!Power(site,2,1,{}));
    const auto normal=Power(site,2,1,q);
    assert(normal && std::abs(normal->Watts-13386.07725)<.001);
    q.UpstreamM3s=.325;assert(std::abs(Power(site,2,1,q)->Watts-.5*normal->Watts)<1.e-6);
    q.UpstreamM3s=q.ReservedM3s=q.BypassM3s=q.AllocatedM3s=0.;
    assert(Power(site,2,1,q)->Watts==0.);
    q.UpstreamM3s=1.;q.LossM=8.;assert(Power(site,2,1,q)->Watts==0.);
    q.Disjoint=false;assert(!Power(site,2,1,q));
    q.Disjoint=true;q.Site.Arm=0;assert(!Power(site,2,1,q));
    q.Site=site.Site;site.Connected=false;assert(!Power(site,2,1,q));
    site.Connected=true;site.GrossM=-1.;assert(!Power(site,2,1,q));
    Parcel p{};p.Centre={3.,4.};assert(!Distinct({p},p.Centre) && !p.FloodMargin);
    std::puts("visibility, duplicate, unknown flood, synthetic power controls passed");
}

void Field(const Ground& g,const Chart& c,const Grid& grid,const Forest& forest,const Route& r,
           const std::atomic_bool& cancel)
{
    const auto& a=*grid.Fall;
    auto bands=Bands(r,grid,forest,cancel);
    assert(bands);
    int peak=0,uncovered=0;
    bool complete=true;
    for(const auto& b:*bands)
    {
        peak=std::max(peak,b.TotalFine);
        uncovered+=b.Missing;
        complete=complete && b.Fits();
    }
    std::printf("bands=%zu peak=%d peakVertices=%d missingOwnerRequests=%d\n",bands->size(),peak,peak*289+33400,uncovered);
    std::printf("broad_staging_fits=%d\n",int(complete));
    if(c.Seed==204) assert(complete);
    const auto land=Homes(g,r,forest,a,cancel);
    std::printf("sites=%zu examined=%d occupied=%d uneven=%d unknown=%d negative=%d\n",
        land.Sites.size(),land.Examined,land.Occupied,land.Unlevel,land.Unknown,int(land.RejectPool));
    for(auto& s:land.Sites)
        std::printf("parcel at=%d xy=%.2f,%.2f walk=%.2f arm=%d grade=%.3f relief=%.2f water=%.2f above=%.2f tree=%.2f solar=%.2f exposure=%.2f soil=%.2f rock=%.2f depth=%.2f intake=%.2f expansion=%.2f\n",
            s.Access,s.Centre.X,s.Centre.Y,s.WalkM,s.Arm,s.Grade,s.Relief,s.BankM,s.Freeboard,s.NearestTree,s.Solar,s.Exposure,
            s.Soil,s.Rock,s.WaterDepth,s.ToIntakeM,s.ExpansionM);
    const auto water=Trace(g,a,cancel);
    const auto wheel=MachineSpace(g,water,forest,r);
    if(wheel)
        std::printf("wheel step=%d xy=%.2f,%.2f grade=%.3f relief=%.2f inlet=%.2f outlet=%.2f above_tail=%.2f stations=%d..%d\n",
            wheel->Step,wheel->Pad.X,wheel->Pad.Y,wheel->Grade,wheel->ReliefM,wheel->InletM,wheel->OutletM,
            wheel->ClearAboveTailM,water.Site.Intake,water.Site.Return);
    else std::puts("wheel no eligible base");
    const auto branch=Alternative(g,forest,r,cancel);
    std::printf("alternative=%d..%d m=%.2f separation=%.2f\n",branch.Fork,branch.Rejoin,branch.TravelM,branch.SeparationM);
    if(branch.Fork>=0)
    {
        auto joined=std::make_unique<Grid>(grid);
        const auto alternate=IncludeBranch(g,c,r,branch,*joined);
        assert(alternate);
        std::printf("alternate route=%.2f combinedFine=%d\n",alternate->LengthM,joined->Fine);
        ContactTest(g,c,*joined,forest,*alternate);
    }
    if(c.Seed==204) assert(branch.Fork>=0 && land.Sites.size()==3 && land.RejectPool && uncovered==0 &&
                          peak*289+33400<=420000);
    RayBudget budget{cancel};
    const auto recognized=Recognize(g,c,r,budget);
    const auto& peakA=recognized.Target;
    const auto& peakB=recognized.Similar;
    std::printf("summit visible=%d/%d gaps=%d span=%.2f angle=%.3f sections=%d\n",recognized.Seen,recognized.Samples,
        recognized.Interruptions,recognized.SpanM,recognized.TurnRadians,budget.Used);
    std::printf("landmark=%d xy=%.0f,%.0f height=%.2f shoulder=%.2f lookalike=%d\n",
        peakA.Massif,peakA.Centre.X,peakA.Centre.Y,peakA.Z,peakA.ProminenceM,peakB.Massif);
    const auto file=std::string("Local/Odyssey/")+std::to_string(c.Seed);
    std::ofstream path(file+"-route.csv");
    path.precision(14);
    path<<"part,step,x_m,y_m,z_m,covered\n";
    for(const auto* part:{&r.Feet,&branch.Feet})
        for(size_t i=0;i<part->size();++i)
        {
            const auto p=(*part)[i];
            const auto surface=g.Face(p.X,p.Y);
            assert(surface);
            path<<(part==&r.Feet?"main":"alternate")<<","<<i<<","<<p.X<<","<<p.Y<<","
                <<surface->Height(p.X,p.Y)<<","<<forest.Known(p,4.45)<<"\n";
        }
    assert(path.good());
    std::ofstream out(file+"-views.csv");
    out<<"reverse,m,x,y,yawRad,terrainOpen80,terrainSky30deg,depthSpread,horizonRad,crownProxy,stems12m,directions,impactRange,fallFraction,water,peakFraction,bearingRad,elevationRad\n";
    for(bool reverse:{false,true})
    {
        RayBudget cost{cancel};
        auto points=r.Feet;
        if(reverse) std::reverse(points.begin(),points.end());
        double next=0.,walk=0.,delta=-1.,where=-1.,clearAt=-1.,first=-1.,last=-1.;
        int visible=0,crowns=0;
        std::vector<Frame> frames;
        for(size_t i=1;i<points.size();++i)
        {
            const auto u=points[i-1],v=points[i];
            const double length=Path::Range(u,v);
            if(length<1.e-8) continue;
            while(next<=walk+length)
            {
                const auto p=Mix(u,v,(next-walk)/length);
                const auto h=g.Face(p.X,p.Y);
                assert(h);
                const double yaw=std::atan2(v.Y-u.Y,v.X-u.X);
                // Explicit survey design eye, nominal 90-degree horizontal cone.
                auto s=Measure(g,forest,a,peakA,{p,next,yaw},{p,h->Height(p.X,p.Y)+1.61,yaw,1.57079632679},cost);
                out<<reverse<<","<<next<<","<<p.X<<","<<p.Y<<","<<yaw<<","<<s.Open<<","<<s.Sky<<","<<s.DepthSpreadM
                   <<","<<s.HorizonRange<<","<<s.Crowns<<","<<s.Stems<<","<<s.Directions<<","<<s.ImpactM<<","<<s.Fall
                   <<","<<s.Water<<","<<s.PeakFraction<<","<<s.BearingRad<<","<<s.ElevationRad<<"\n";
                frames.push_back(s);
                visible=s.Fall>=.66?visible+1:0;
                if(visible==3 && clearAt<0.) clearAt=frames[frames.size()-3].TravelM;
                if(s.PeakFraction>=.6){if(first<0.) first=next;last=next;}
                crowns+=s.Crowns>=.6;
                next+=s.ImpactM<150.?2.:10.;
            }
            walk+=length;
        }
        for(size_t i=3;i+2<frames.size();++i)
        {
            const auto change=Sustained(frames,i);
            if(change>delta){delta=change;where=frames[i].TravelM;}
        }
        std::printf("reverse=%d frames=%zu sections=%d delta=%.3f at=%.2f clear=%.2f summit=%.2f..%.2f closed=%d\n",
            int(reverse),frames.size(),cost.Used,delta,where,clearAt,first,last,crowns);
    }
    assert(out.good());
}
