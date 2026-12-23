// Separate --swash mode in CovePatch.cpp. No UE contacts are fabricated
// as evidence. Vary only instantaneous kinds over a fixed post-carve floor.
#include "../../../Source/UnwrittenLands/CoastSwash.h"

static void SwashChecks(const V::World& world,const Mesh& mesh,C::Permit id,const std::vector<C::Exclusion>& masks)
{
    using B=C::BoundarySurvey;
    using K=C::ContactKind;
    id.Key.WalkGrade=.99183330; // 113-SupportsA reported tangent, rounded
    C::SurveyStamp stamp{id,91,83,41,true,true,true};
    std::vector<C::FloorContact> floor;
    std::vector<int> low;
    const auto inside=[](const auto& p){
        return p.X>=C::West && p.X<=C::West+V::Span && p.Y>=C::South && p.Y<=C::South+V::Span;};
    int in=0,negative=0;
    for (int y=B::Bottom;y<B::Bottom+B::Side;++y)
    for (int x=B::Left;x<B::Left+B::Side;++x)
    {
        const auto f=Coast::RillFace(.25*x,.25*y);
        const int k=V::Index(f.X+128,f.Y+128);
        const auto h=f.At(mesh.P[k].Z,mesh.P[k+f.Step].Z,mesh.P[k+257*f.Step].Z);
        floor.push_back({x,y,h,K::Dry});
        if (h>=120.) continue;
        low.push_back(int(floor.size())-1);
        in+=inside(floor.back());
        if (h<=0.)
        {
            assert(x==100 && y>=-4 && y<=8 && h==-5.);
            ++negative;
        }
    }
    assert(low.size()==215 && in==107 && negative==13);
    const C::SurveyInput<Vec> input{stamp,mesh.Faces,mesh.P,floor,std::span<const C::Exclusion>(masks),
        std::span<const C::Exclusion>{}};
    const auto dry=B::Evaluate(&world,stamp,input);
    assert(dry);
    const auto base=dry->Stage<Vec>(&world,stamp,mesh.Faces,mesh.P);
    assert(base && !base->Replacements().empty());

    // Independent direct distance to the union of low and fitted coarse
    // cells. Include those wholly beyond the 57x57 contact stencil.
    std::map<std::pair<int,int>,bool> cover;
    for (size_t k=0;k<mesh.Faces.size();k+=3)
    {
        const auto i=mesh.Faces[k],j=mesh.Faces[k+1],r=mesh.Faces[k+2];
        const auto& a=mesh.P[i]; const auto& b=mesh.P[j]; const auto& c=mesh.P[r];
        const bool fit=std::max({i,j,r})>=V::Count;
        if (!fit && std::min({a.Z,b.Z,c.Z})>120.) continue;
        const int x=4*int(std::floor((a.X+b.X+c.X)/1200.));
        const int y=4*int(std::floor((a.Y+b.Y+c.Y)/1200.));
        if (x+40<B::Left || x-36>B::Left+B::Side-1 || y+40<B::Bottom || y-36>B::Bottom+B::Side-1) continue;
        cover[{x,y}]|=fit;
    }
    int external=0,nearPatch=0,protect=0,high=-1,fitted=0;
    for (int i=0;i<B::Samples;++i)
    {
        const auto& p=floor[i];
        double coast=32.,channel=32.,local=32.,patch=32.;
        for (const auto& [cell,fit]:cover)
        {
            const auto [x,y]=cell;
            const auto distance=[&](int pad){
                return std::hypot(p.X-std::clamp(p.X,x-pad,x+4+pad),p.Y-std::clamp(p.Y,y-pad,y+4+pad));};
            const double d=distance(0);
            coast=std::min(coast,d);
            if (fit)
            {
                assert(x+4<B::Left || x>=B::Left+B::Side || y+4<B::Bottom || y>=B::Bottom+B::Side);
                channel=std::min(channel,distance(4));
            }
            if (x>=C::West && x+4<=C::West+V::Span && y>=C::South && y+4<=C::South+V::Span)
                patch=std::min(patch,d);
            if (x>=B::Left && x+4<B::Left+B::Side && y>=B::Bottom && y+4<B::Bottom+B::Side)
                local=std::min(local,d);
        }
        const auto b=dry->Read(p.X,p.Y);
        assert(std::abs(*b.CoastM-coast)<1.e-9 && std::abs(*b.ChannelM-channel)<1.e-9);
        if (channel<32.) ++fitted;
        if (coast<local) ++external;
        if (inside(p) && coast<patch) ++nearPatch;
        if (inside(p) && patch>24. && coast<=24.) ++protect;
        if (coast==0. && p.FloorCm>=120.) high=i;
        if (p.FloorCm<120.) assert(coast==0. && *b.WaterM==0.);
    }
    assert(fitted==66 && high>=0);
    std::printf("stations=%zu low=%zu patch=%d collar=%zu nonpositive=%d outside_nearer=%d outside_channel=%d "
        "collar_nearer=%d patch_24m=%d\n",floor.size(),low.size(),in,low.size()-in,negative,external,fitted,
        nearPatch,protect);
    // A whole replaced parent must be clear, including the closest
    // point between its closed footprint and any outside envelope.
    double coastGap=1.e6,fitGap=1.e6;
    for (const auto& change:base->Replacements())
    {
        const auto& a=mesh.P[mesh.Faces[change.Slot]];
        const auto& b=mesh.P[mesh.Faces[change.Slot+1]];
        const auto& c=mesh.P[mesh.Faces[change.Slot+2]];
        const double u=.01*std::min({a.X,b.X,c.X}),v=.01*std::min({a.Y,b.Y,c.Y});
        for (const auto& [cell,fit]:cover)
        {
            const auto [x,y]=cell;
            const auto distance=[&](int pad){return std::hypot(std::max(0.,std::abs(x-u)-4.-pad),
                                                              std::max(0.,std::abs(y-v)-4.-pad));};
            coastGap=std::min(coastGap,distance(0));
            if (fit) fitGap=std::min(fitGap,distance(4));
        }
    }
    // Distances are capped. More distant cells were not collected.
    std::printf("replaced parents=%zu shore_min_m=%.3f channel_min_m=%.3f (capped 32)\n",
        base->Replacements().size(),std::min(32.,coastGap),std::min(32.,fitGap));
    assert(coastGap>24. && fitGap>16.);
    int replays=0;
    const auto compare=[&]()
    {
        const auto survey=B::Evaluate(&world,stamp,input);
        assert(survey);
        for (const auto& p:floor)
        {
            const auto a=dry->Read(p.X,p.Y),b=survey->Read(p.X,p.Y);
            assert(a.FloorM==b.FloorM && a.CoastM==b.CoastM && a.ChannelM==b.ChannelM && a.WaterM==b.WaterM);
            if (p.Kind==K::Wet) assert(!b.Cleared && *b.WaterM==0.);
            else assert(a.Cleared==b.Cleared);
        }
        const auto candidate=survey->Stage<Vec>(&world,stamp,mesh.Faces,mesh.P);
        const auto same=[](auto a,auto b){return std::equal(a.begin(),a.end(),b.begin(),b.end());};
        assert(candidate && same(base->Positions(),candidate->Positions()) && same(base->Indices(),candidate->Indices()) &&
            same(base->CellOffsets(),candidate->CellOffsets()) && same(base->Replacements(),candidate->Replacements()));
        ++replays;
    };
    // Both types of single contact, then the conservative simultaneous
    // limit. These synthetic extremes are not claimed as sea states.
    for (bool interior:{false,true})
    {
        auto pos=std::find_if(low.begin(),low.end(),[&](int i){return inside(floor[i])==interior;});
        assert(pos!=low.end());
        floor[*pos].Kind=K::Wet;
        compare();
        floor[*pos].Kind=K::Dry;
    }
    for (int i:low) floor[i].Kind=K::Wet;
    compare();

    // Use the shared wave function at illustrative phases, zero plume.
    // This is independent of the actual server epoch and reach settings.
    for (double gain:{1.,2.})
    {
        int least=B::Samples,most=0;
        bool one=false;
        for (int step=0;step<=128;++step)
        {
            int wet=0;
            for (int i:low)
            {
                auto& p=floor[i];
                const auto s=Coast::ShorePoint(p.X,p.Y,step*.25,-p.FloorCm*.01,gain,.65,true,1.);
                p.Kind=s.Wet?K::Wet:K::Dry;
                wet+=s.Wet;
            }
            least=std::min(least,wet);
            most=std::max(most,wet);
            if ((!one && wet==1) || step%32==0) compare();
            one|=wet==1;
        }
        std::printf("illustrative gain=%.0f wet=%d..%d one=%d\n",gain,least,most,one);
    }
    assert(replays==15);
    auto& q=floor[high];
    assert(q.Kind==K::Dry);
    q.Kind=K::Wet;
    const bool accepted=bool(B::Evaluate(&world,stamp,input));
    assert(!accepted);
    std::printf("unchanged staged replays=%d points=%zu tris=%zu high_wet=%d at (%d,%d) %.2fcm\n",
        replays,base->Positions().size(),base->Indices().size()/3,accepted,q.X,q.Y,q.FloorCm);
}
