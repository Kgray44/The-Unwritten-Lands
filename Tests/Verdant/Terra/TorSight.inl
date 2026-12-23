// 118-WildwoodWalkTillA first person frame 1075, screenshot 11.
// Pawn 4347.604,0,877.811 cm. Reconstruct the horizontal FreeGaze
// eye with 14 cm reach and 64 cm eye height. Omit gait, TAA, fauna,
// vegetation and stones. Compare the upper envelope of the real edges
// at each pixel centre. Perspective is linear along a projected edge.
namespace ProfileTest
{
constexpr int First=640,Last=1030;
struct Row {double Screen=720.,Distance=0.;};
using Sky=std::array<Row,Last-First+1>;
static Sky Skyline(std::span<const Vec> p,std::span<const int> ids,Vec eye={4361.604,0.,941.811})
{
    Sky line{};
    for (int n=0;n<int(ids.size());n+=3)
    for (int edge=0;edge<3;++edge)
    {
        auto a=p[ids[n+edge]],b=p[ids[n+(edge+1)%3]];
        if (std::max(a.X,b.X)<=eye.X+1. || std::max(a.Z,b.Z)<=eye.Z) continue;
        if (a.X>b.X) std::swap(a,b);
        if (a.X<=eye.X+1.)
        {
            const double t=(eye.X+1.-a.X)/(b.X-a.X);
            a={eye.X+1.,a.Y+t*(b.Y-a.Y),a.Z+t*(b.Z-a.Z)};
        }
        const double left=640.+640.*a.Y/(a.X-eye.X);
        const double right=640.+640.*b.Y/(b.X-eye.X);
        if (left==right) continue;
        const int start=std::max(First,int(std::ceil(std::min(left,right)-.5)));
        const int end=std::min(Last,int(std::floor(std::max(left,right)-.5)));
        const double low=360.-640.*(a.Z-eye.Z)/(a.X-eye.X);
        const double high=360.-640.*(b.Z-eye.Z)/(b.X-eye.X);
        for (int c=start;c<=end;++c)
        {
            auto& at=line[c-First];
            const double t=(c+.5-left)/(right-left);
            const double row=low+t*(high-low);
            if (row<at.Screen) at={row,.01/((1.-t)/(a.X-eye.X)+t/(b.X-eye.X))};
        }
    }
    return line;
}

static void Compare(const Sky& a,const Sky& b,const char* label,bool check=false,int frame=11)
{
    double peak=0.,sum=0.,turn=0.;
    int bend=1,end=0;
    int count=0,longest=0,begin=0,changes=0;
    for(int i=0;i<int(a.size());++i)
    {
        // Clip before differencing. A peak above the viewport
        // cannot cover any additional sky pixels.
        auto row=[](Row r){return std::clamp(r.Screen,0.,720.);};
        const double d=std::abs(row(a[i])-row(b[i]));
        sum+=d;peak=std::max(peak,d);
        count+=d>4.;
        if (b[i].Screen<0. || b[i].Screen>=720.) {begin=i+1;continue;}
        if (i>=begin+2)
        {
            const double curve=std::abs(b[i].Screen-2.*b[i-1].Screen+b[i-2].Screen);
            if (curve>turn) {bend=i-1;turn=curve;}
            if (curve>.01) {++changes;begin=i-1;}
        }
        if (i-begin>longest) {longest=i-begin;end=i;}
    }
    std::printf("%s %02d mean/max %.3f/%.3f px above4=%d longest=%d transitions=%d sharpest=%.3f\n",
        label,frame,sum/a.size(),peak,count,longest,changes,turn);
    if (check) assert(sum/a.size()>15. && peak>50. && count>280 && changes>40 && turn<.8);
    std::printf("run=%d..%d ranges %.3f %.3f m\n",First+end-longest,First+end,
                b[end-longest].Distance,b[end].Distance);
    if (frame!=11) return;
    std::printf("bend=%d ranges %.3f %.3f %.3f m\n",First+bend,b[bend-1].Distance,b[bend].Distance,b[bend+1].Distance);
    for(int i=0;i<=Last-First;i+=10) std::printf("%.1f ",b[i].Screen);
    std::puts("");
}
}

// Freeze the generator before choosing any evaluation parcels. Use the
// first eight digits of its immutable revision to order *all* outlying
// candidates. No substitutions even if a patch is almost fully held.
static void Blind(const V::World& w,const S::Candidate<Vec>& trial,std::vector<S::Tile> sites)
{
    const auto seed=w.Producer==V::Aretes::Producer?0x09ddb4aeu:0xb01c7af6u;
    auto key=[seed](const S::Tile& tile) {
        return Coast::Scramble(seed^Coast::U32(32*(tile.Y+10)+tile.X+10));
    };
    std::erase_if(sites,[](auto tile) {
        return std::hypot(T::West(tile.X,T::TorRevision)+24.,T::South(tile.Y)+24.)<160.;
    });
    std::sort(sites.begin(),sites.end(),[&](auto a,auto b){return key(a)<key(b);});
    assert(sites.size()>=8);
    int raised=0,lowered=0,total=0,modified=0;
    for (int t=0;t<8;++t)
    {
        const auto patch=sites[t];
        int fine=0,turned=0,move=0,dry=0;
        double peak=0.;
        for (int j=0;j<48;++j)
        for (int i=0;i<48;++i)
        {
            const double x=T::West(patch.X,T::TorRevision)+i+.37,y=T::South(patch.Y)+j+.51;
            const auto a=w.At(x,y);
            const auto hit=trial.Floor.SampleCm(trial.Identity,100.*x,100.*y);
            assert(a && hit);
            if (a->ElevationM<=5. || a->ChannelM<=18. || a->CoastM<=24.) continue;
            ++dry;
            if (!hit->Refined) continue;
            ++fine;
            const double d=hit->HeightCm-100.*a->ElevationM;
            peak=std::max(peak,std::abs(d));
            move+=std::abs(d)>.1*100.;
            raised+=d>10.;lowered+=d< -10.;
            turned+=a->NormalX*hit->NX+a->NormalY*hit->NY+a->NormalZ*hit->NZ<std::cos(5.*std::numbers::pi/180.);
        }
        total+=dry;
        modified+=fine;
        std::printf("holdout %d,%d pitch=%d dry=%d fine=%d >10cm=%d >5deg=%d peak=%.3fcm\n",
            patch.X,patch.Y,patch.SpacingM,dry,fine,move,turned,peak);
    }
    std::printf("unseen dry=%d refined=%d raised=%d lower=%d\n",total,modified,raised,lowered);
    assert(raised>0 && lowered>0);
}

// Independently sample all outgoing directions in each replacement
// sector that starts on a talus anchor. Compare against the parent
// plane in that same direction. Test the whole island's receivers too.
static void Deposits(const V::World& w,const S::Candidate<Vec>& trial)
{
    const auto& s=trial.Floor;
    const auto pos=s.Positions();
    const auto idx=s.Indices();
    Terra::Erosion::Grid flow(V::Count);
    for (int i=0;i<V::Count;++i) flow[i].Z=w.HeightCm(i);
    int shifted=0,tested=0,links=0;
    std::vector<unsigned char> used(pos.size());
    for (int i:idx) used[i]=1;
    for (int k=127987;k<int(pos.size());++k)
    {
        const auto& a=pos[k];
        assert(used[k]);
        if (int(a.X)%400 || int(a.Y)%400) continue;
        const int node=V::Index(int(a.X/400.)+128,int(a.Y/400.)+128);
        assert(!used[node] && w.Nodes[node].TalusM==0.f);
        flow[node].Z=a.Z;
        ++shifted;
    }
    Terra::Erosion::Route<V::Width,true>(flow);
    for (int k=0;k<V::Count;++k)
        if (w.HeightCm(k)>0.)
        {
            assert(k+flow[k].To==w.Nodes[k].Receiver);
            ++links;
        }
    auto height=[&](int k)
    {
        const auto b=*s.Material(k);
        return b.Mix(pos[b.A].Z,pos[b.B].Z,pos[b.C].Z);
    };
    for (auto range:s.Replacements())
    for (int k=range.First;k<range.First+range.Count;k+=3)
    for (int i=0;i<3;++i)
    {
        const int a=idx[k+i],b=idx[k+(i+1)%3],c=idx[k+(i+2)%3];
        if (a>=V::Count || w.Nodes[a].TalusM<=0.f) continue;
        const auto& p=pos[a];
        double old=0.,now=0.;
        for (int j=0;j<=64;++j)
        {
            const double t=j/64.;
            const double run=std::hypot(Coast::Mix(pos[b].X,pos[c].X,t)-p.X,Coast::Mix(pos[b].Y,pos[c].Y,t)-p.Y);
            old=std::max(old,(p.Z-Coast::Mix(height(b),height(c),t))/run);
            now=std::max(now,(p.Z-Coast::Mix(pos[b].Z,pos[c].Z,t))/run);
        }
        assert(now<=std::max(old,.62)+.0005);
        ++tested;
    }
    std::printf("anchors=%d receivers=%d talus sectors=%d\n",shifted,links,tested);
    assert(shifted>0 && tested>0);
}

// Core 489fcdd8 AreteA. The 4 m destination retains each post-carve
// face, including 25 cm channel and stitch fans. Compare independent
// first intersections to include disocclusion on the opposite ridge.
static void RouteDepth(const Mesh& original,const Surface& fine)
{
    const auto cells=fine.CellOffsets();
    std::vector<int> source;
    source.reserve(cells.size());
    for (int n:cells)
    {
        if (n==int(fine.Indices().size())) source.push_back(int(original.Faces.size()));
        else
        {
            const auto first=fine.Parent(n);
            assert(first && first->First==n);
            source.push_back(first->Slot);
        }
    }
    assert(source.front()==0 && source.back()==int(original.Faces.size()));

    auto check=[&](int frame,Station eye,double fov,int left,int top,int right,int bottom)
    {
        int hits=0,moved=0,occlusion=0,channel=0,overPixel=0;
        double maximum=0.,total=0.,coarseM=0.,fineM=0.;
        int px=0,py=0;
        const double focal=640./std::tan(fov*std::numbers::pi/360.);
        for (int y=top+4;y<bottom;y+=8)
        for (int x=left+4;x<right;x+=8)
        {
            const auto ray=eye.Direction(x,y,fov);
            const auto a=eye.First(original.P,original.Faces,source,ray);
            const auto b=eye.First(fine.Positions(),fine.Indices(),cells,ray);
            assert(bool(a)==bool(b));
            if (!a) continue;
            const auto parent=fine.Parent(b->Slot);
            assert(parent);
            ++hits;
            occlusion+=parent->Slot!=a->Slot;
            const double step=std::abs(a->Distance-b->Distance);
            const double cm=step*std::hypot(ray.X,ray.Y,ray.Z);
            moved+=cm>10.;
            total+=cm;
            if (cm>maximum)
            {
                maximum=cm;px=x;py=y;
                coarseM=a->Distance*.01*std::hypot(ray.X,ray.Y,ray.Z);
                fineM=b->Distance*.01*std::hypot(ray.X,ray.Y,ray.Z);
            }
            // Depth expressed in units of one pixel's footprint at the
            // original point. This is not a screen-space displacement.
            overPixel+=cm>a->Distance/focal;
            const int k=original.Faces[a->Slot];
            if (k>=V::Count && parent->Slot==a->Slot)
            {
                assert(cm<1.e-5);
                ++channel;
            }
        }
        assert(hits>0);
        std::printf("shot=%d hits=%d depth>10cm=%d otherParent=%d beyondFootprint=%d mean/max=%.4f/%.4fcm "
            "carved=%d peak=(%d,%d) coarse/fine=%.4f/%.4fm\n",
            frame,hits,moved,occlusion,overPixel,total/hits,maximum,channel,px,py,coarseM,fineM);
        if (frame==32) assert(hits>10000 && moved>0 && channel>0);
    };
    check(32,{{16400.,-9700.,11800.},-33.967,141.512},83.,0,0,1280,720);
    // Interior wall window below the sky on all three frames.
    check(9,{{3609.104,0.,1019.355},0.,0.},90.,720,276,1200,396);
    check(10,{{3985.354,0.,957.587},0.,0.},90.,720,276,1200,396);
    check(11,{{4361.604,0.,941.811},0.,0.},90.,720,276,1200,396);

}

static void Ridge(const V::World& prior,bool next)
{
    using namespace ProfileTest;
    const auto w=next?V::Aretes::Generate({204,512.,84.}):V::Tors::Generate({204,512.,84.});
    TerrainCheck::River fit(w);
    const S::Ticket ticket{{{9,8,7,6},w.Field.Seed,w.Digest,w.Producer,next?T::AreteRevision:T::TorRevision,
        1,1,1,0,888,8,.9918332990},3,4,0};
    const S::Rights rights{{true,true,true},true,true,true};
    const auto proof=S::Survey::Capture(w,ticket,fit.Course,fit.Budget);
    assert(proof);
    fit.Stock(w);
    const Mesh m(w,fit);
    const auto start=Clock::now();
    const auto tiles=S::TorTiles(w);
    assert(tiles.size()==(next?64:48) && S::TorTiles(prior).empty());
    const auto ready=proof->Stage<Vec>(w,ticket,rights,tiles,std::span<const S::Box>{},fit.Course,m.Faces,m.P);
    assert(ready);
    const auto& s=ready->Floor;
    const auto& stats=s.Stats();
    const auto id=ready->Identity;
    std::printf("tors %08x shape=%08x ms=%.3f cells=%d added=%d moved=%d changedFaces=%d bytes=%zu max=%.3f points=%zu indices=%zu\n",
        id.Layout,stats.Shape,Elapsed(start),stats.Cells,stats.Added,stats.Changed,stats.Triangles,s.Bytes(),stats.MaxOffsetM,s.Positions().size(),s.Indices().size());
    if (next)
    {
        assert(id.Layout==0x0b17c1a0u && stats.Shape==0xf63f6d30u && stats.Cells==5817 &&
            stats.Added==78507 && stats.Changed==72055 && stats.Triangles==167838);
        assert(s.Positions().size()==206494 && s.Indices().size()==1231602);
    }
    else
    {
        assert(id.Layout==0xb51a92f9u && stats.Shape==0x663fe2eeu && stats.Cells==4585 &&
            stats.Added==56361 && stats.Changed==52406 && stats.Triangles==121016);
        assert(s.Positions().size()==184348 && s.Indices().size()==1098528);
    }
    const auto& counts=ready->Counts;
    assert(counts.Eligible+counts.ProtectedStock+counts.ProtectedOther+
        counts.Unselected+counts.ProtectedWater==int(tiles.size())*144);
    std::printf("coverage wet=%d stock=%d unselected=%d scratch=%zu near=%d medium=%d\n",
        counts.ProtectedWater,counts.ProtectedStock,counts.Unselected,stats.WorkBytes,stats.Near,stats.Medium);
    TerrainCheck::River old(prior);
    old.Stock(prior);
    const Mesh from(prior,old);
    const auto a=Skyline(from.P,from.Faces);
    const auto base=V::Drumlins::Generate({204,512.,84.});
    TerrainCheck::River original(base);
    original.Stock(base);
    const Mesh game(base,original);
    Compare(a,Skyline(game.P,game.Faces),"Drumlins");
    Compare(a,a,"Till");
    const auto coarse=Skyline(m.P,m.Faces);
    const auto finalSky=Skyline(s.Positions(),s.Indices());
    Compare(a,coarse,next?"Aretes4":"Tors4");
    Compare(a,finalSky,next?"Aretes":"Tors",next);
    Compare(coarse,finalSky,next?"AretesRelief":"TorsRelief");
    if (next)
    {
        // Both meshes still have a long straight run at 822..884.
        // Identify its parent and check what retained the original edge.
        const auto x=43.61604+finalSky[850-First].Distance;
        const auto y=(850.5-640.)*finalSky[850-First].Distance/640.;
        const int i=int(std::floor(x/4.)),j=int(std::floor(y/4.));
        const auto hit=s.SampleCm(id,100.*x,100.*y);
        assert(hit);
        S::Cover::Grid survey;
        S::Totals locks;
        assert(survey.Rocks(w,fit.Course,locks) && survey.Ribs(w,locks,tiles));
        std::printf("straight x=%.3f y=%.3f cell=%d,%d fine=%d flags=%d\n",x,y,i,j,
            int(hit->Refined),int(survey.Flags(V::Index(128+i,128+j))));
        assert(m.P.size()==127987 && m.Faces.size()==762990);
        RouteDepth(m,s);
        // Core AreteA and IceA recorded identical pawn positions at
        // shots 9, 10 and 11. Shot 11 was compared directly above.
        int shot=9;
        for (Vec eye:{Vec{3609.104,0.,1019.355},Vec{3985.354,0.,957.587}})
            Compare(Skyline(m.P,m.Faces,eye),Skyline(s.Positions(),s.Indices(),eye),"AretesRelief",false,shot++);
        // Earlier TillA screenshots. Use the same reconstructed world
        // eye for both terrains, including the original dry floor Z.
        int frame=4;
        for (Vec eye: {Vec{1727.854,0.,1231.396},Vec{2480.354,0.,1183.075},Vec{3232.854,0.,1074.257}})
        {
            const auto ref=Skyline(from.P,from.Faces,eye);
            Compare(ref,ref,"Till",false,frame);
            Compare(ref,Skyline(s.Positions(),s.Indices(),eye),"Aretes",false,frame);
            frame+=2;
        }
    }
    auto changed=tiles;
    changed.front().SpacingM=3-changed.front().SpacingM;
    assert(!proof->Stage<Vec>(w,ticket,rights,changed,std::span<const S::Box>{},fit.Course,m.Faces,m.P));
    assert(!proof->Stage<Vec>(w,ticket,rights,tiles,{},fit.Course,m.Faces,m.P));
    auto invalid=ticket;
    invalid.Base.Version=T::Revision;
    assert(!proof->Stage<Vec>(w,invalid,rights,tiles,std::span<const S::Box>{},fit.Course,m.Faces,m.P));
    const auto repeat=proof->Stage<Vec>(w,ticket,rights,tiles,std::span<const S::Box>{},fit.Course,m.Faces,m.P);
    assert(repeat && repeat->Identity==id && repeat->Floor.Stats().Shape==stats.Shape);
    assert(std::equal(s.Positions().begin(),s.Positions().end(),repeat->Floor.Positions().begin(),repeat->Floor.Positions().end()));
    assert(std::equal(s.Indices().begin(),s.Indices().end(),repeat->Floor.Indices().begin(),repeat->Floor.Indices().end()));
    Blind(w,*ready,tiles);
    Deposits(w,*ready);
    Frames(s,id);
    Verify(w,m,s,id,false);
    Supports(w,fit,*ready);
    Boundaries(s,id,m,fit);
#if defined(TERRA_CONTACT_TRIAL) && WITH_EDITOR && UE_BUILD_DEVELOPMENT
    Bridge::Check(w,ticket,rights,tiles,m,fit,id.Layout);
#endif
}
