// Measure the change against the actual B layout including the front
// lip, rather than comparing both surfaces only against 4 m samples.
static void FaceChange(const char* name,const Station& view,const S::Candidate<Vec>& from,
    const S::Candidate<Vec>& to,int x0,int y0,int x1,int y1,int minimum)
{
    int count=0,raised=0,tilted=0;
    double sum=0.,peak=0.,travel=0.;
    int shifted=0,rotated=0,other=0;
    for(int y=y0+4;y<y1;y+=8)
    for(int x=x0+4;x<x1;x+=8)
    {
        const auto ray=view.Direction(x,y);
        const auto a=view.Hit(from.Floor,from.Identity,ray);
        const double t=(a.HeightCm-view.Eye.Z)/ray.Z;
        const auto b=to.Floor.SampleCm(to.Identity,view.Eye.X+t*ray.X,view.Eye.Y+t*ray.Y);
        assert(b);
        const double dz=std::abs(a.HeightCm-b->HeightCm);
        sum+=dz;peak=std::max(peak,dz);
        raised+=dz>10.;
        tilted+=a.NX*b->NX+a.NY*b->NY+a.NZ*b->NZ<std::cos(5.*std::numbers::pi/180.);
        // Re-intersect the actual candidate. The first lip can
        // occlude different material behind it at grazing angles.
        const auto visible=view.Hit(to.Floor,to.Identity,ray);
        const double step=std::abs((visible.HeightCm-a.HeightCm)/ray.Z)*std::hypot(ray.X,ray.Y,ray.Z);
        shifted+=step>10.;
        rotated+=a.NX*visible.NX+a.NY*visible.NY+a.NZ*visible.NZ<std::cos(5.*std::numbers::pi/180.);
        other+=visible.SourceSlot!=a.SourceSlot;
        travel+=step;
        ++count;
    }
    std::printf("%s B to headwall n=%d >10cm=%d >5deg=%d mean/max=%.3f/%.3fcm\n",name,count,raised,tilted,sum/count,peak);
    std::printf("%s first hits >10cm=%d >5deg=%d other parent=%d depth mean %.3fcm\n",
        name,shifted,rotated,other,travel/count);
    assert(raised>=minimum && shifted>=minimum/2 && rotated>=minimum/2);
}

static void Headwall(const V::World& w)
{
    TerrainCheck::River fit(w);
    const S::Ticket ticket{{{9,8,7,6},w.Field.Seed,w.Digest,w.Producer,T::HeadwallRevision,
        1,1,1,0,888,8,.9918332990},3,4,0};
    const S::Rights rights{{true,true,true},true,true,true};
    auto control=ticket;
    control.Base.Version=T::Revision;
    const auto old=S::Survey::Capture(w,control,fit.Course,fit.Budget);
    assert(old);
    auto road=ticket;
    ++road.Base.Exclusions;
    road.External=1;
    const auto reserve=S::Survey::Capture(w,road,fit.Course,fit.Budget);
    assert(reserve);
    const auto proof=S::Survey::Capture(w,ticket,fit.Course,fit.Budget);
    assert(proof);
    fit.Stock(w);
    const Mesh m(w,fit);
    std::vector<S::Tile> tiles{{-4,-4,1}};
    for(int y=-1;y<=2;++y)
    for(int x=y<=0?0:-1;x<=(y==2?1:2);++x)
        tiles.push_back({x,y,(y==0 || y==1) && x>=0 && x<=1?1:2});
    auto stage=[&](const S::Survey& survey,const S::Ticket& key,const auto& selection,std::span<const S::Box> boxes={})
    {
        return survey.Stage<Vec>(w,key,rights,selection,boxes,fit.Course,m.Faces,m.P);
    };
    const auto start=Clock::now();
    const auto ready=proof->Stage<Vec>(w,ticket,rights,tiles,std::span<const S::Box>{},fit.Course,m.Faces,m.P);
    assert(ready);
    const auto& s=ready->Floor;
    const auto& stats=s.Stats();
    const auto id=ready->Identity;
    assert(id.Layout==0xfcff4ebau && stats.Shape==0xb8b9f9b5u && stats.Cells==1239 &&
        stats.Added==9908 && stats.Changed==9785 && s.Positions().size()==141520 && s.Indices().size()==843564);
    std::printf("headwall %08x shape=%08x ms=%.3f cells=%d added=%d moved=%d changedFaces=%d bytes=%zu max=%.3f\n",
        id.Layout,stats.Shape,Elapsed(start),stats.Cells,stats.Added,
        stats.Changed,stats.Triangles,s.Bytes(),stats.MaxOffsetM);
    const auto replay=stage(*proof,ticket,tiles);
    assert(replay && replay->Identity==id && replay->Floor.Stats().Shape==stats.Shape);
    const auto& second=replay->Floor;
    assert(std::equal(s.Positions().begin(),s.Positions().end(),second.Positions().begin(),second.Positions().end()));
    assert(std::equal(s.Indices().begin(),s.Indices().end(),second.Indices().begin(),second.Indices().end()));
    std::vector<S::Tile> prior;
    for (const auto& a:Plan(w)) prior.push_back({a.X,a.Y,a.SpacingM});
    const auto native=stage(*old,control,prior);
    assert(native && native->Identity.Layout==0x8d90676au && native->Floor.Stats().Shape==0x962f9de9u);
    assert(!stage(*proof,control,tiles) && !stage(*old,ticket,tiles));
    assert(!s.Current(native->Identity) && !native->Floor.Current(id));
    Terra::Erosion::Grid routing(V::Count);
    for (int k=0;k<V::Count;++k) routing[k].Z=w.HeightCm(k);
    int changed=0,sub=0,high=0;
    std::vector<unsigned char> used(s.Positions().size());
    for (const int i:s.Indices()) used[i]=1;
    auto first=-1;
    double max=0.,largest=0.;
    for (size_t k=m.P.size();k<s.Positions().size();++k)
    {
        assert(used[k]);
        const auto& p=s.Positions()[k];
        const auto b=*s.Material(int(k));
        const double height=b.Mix(m.P[b.A].Z,m.P[b.B].Z,m.P[b.C].Z);
        const double dz=std::abs(p.Z-height);
        high+=dz>68.;
        largest=std::max(largest,dz);
        changed+=dz>.001;
        if(int(p.X)%400 || int(p.Y)%400) continue;
        const int at=V::Index(int(p.X/400.)+128,int(p.Y/400.)+128);
        assert(height>=1800. && w.Nodes[at].Bedrock>=.45f && dz>=.09 && routing[at].Z==height);
        assert(!used[at]);
        const auto hit=s.SampleCm(id,p.X,p.Y);
        assert(hit && hit->Refined && std::abs(p.Z-hit->HeightCm)<1.e-5);
        routing[at].Z=p.Z;
        if(first<0) first=at;
        for(int j=-2;j<2;++j)
        for(int i=-2;i<2;++i)
        {
            const auto inside=s.SampleCm(id,p.X+400.*i+200.,p.Y+400.*j+200.);
            assert(inside && inside->Refined);
        }
        ++sub;
        max=std::max(max,dz);
    }
    std::printf("anchors %d peak %.3fcm changes %d high %d index %zu\n",sub,max,changed,high,s.Indices().size());
    assert(std::abs(.01*largest-stats.MaxOffsetM)<1.e-8);
    assert(first>=0 && changed==stats.Changed && sub==88 && high==193);
    Terra::Erosion::Route<V::Width,true>(routing);
    int compared=0;
    for (int k=0;k<V::Count;++k)
        if(w.HeightCm(k)>0.)
        {
            assert(k+routing[k].To==w.Nodes[k].Receiver);
            ++compared;
        }
    std::printf("routed %d\n",compared);
    const double x=V::X(first),y=V::Y(first);
    const S::Box boxes[]={{x-2.,y-2.,x+2.,y+2.}};
    const auto veto=stage(*reserve,road,tiles,boxes);
    assert(veto && veto->Identity.Layout!=id.Layout && veto->Preserved(road,veto->Identity,boxes[0]));
    const auto fixed=veto->Floor.SampleCm(veto->Identity,x*100.,y*100.);
    assert(fixed && !fixed->Refined && fixed->HeightCm==w.HeightCm(first));
    for(int j=-8;j<=8;++j)
    for(int i=-50;i<=680;++i)
    {
        const auto a=native->Floor.SampleCm(native->Identity,i*10.,j*100.);
        const auto b=s.SampleCm(id,i*10.,j*100.);
        assert(a && b && a->HeightCm==b->HeightCm && a->NX==b->NX && a->NY==b->NY);
    }
    Frames(s,id);
    Verify(w,m,s,id,false);
    Supports(w,fit,*ready);
    Boundaries(s,id,m,fit);
    Windows(s,id);
    // Frame 11 logs the pawn rather than its eye. Use the observed
    // location, +15 cm X and +64 cm Z with a fixed reference lens.
    const Station east{{4362.604,0.,941.092},0.,0.};
    east.Window("11 right",s,id,1176,134,1280,238,0);
    const Station north{{4771.8,346.3,932.86},20.55028,90.};
    FaceChange("16 upper",north,*native,*ready,600,204,960,300,140);
    FaceChange("11 right",east,*native,*ready,1176,134,1280,238,15);
    const auto d=north.Direction(650,300);
    const auto h=north.Hit(native->Floor,native->Identity,d);
    const double t=(h.HeightCm-north.Eye.Z)/d.Z;
    std::printf("B 650,300 %.3f %.3f %.3f slot %d\n",.01*(north.Eye.X+t*d.X),.01*(north.Eye.Y+t*d.Y),.01*h.HeightCm,h.Slot);
#if defined(TERRA_CONTACT_TRIAL) && WITH_EDITOR && UE_BUILD_DEVELOPMENT
    Bridge::Check(w,ticket,rights,tiles,m,fit,id.Layout);
#endif
}
