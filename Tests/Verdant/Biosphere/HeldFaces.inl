// MixedA. The native owner keeps every accepted SM_Scarp in the
// pre-display slot, even where the later three-way surface is hidden.
// Replay that slot and the eight static beach groups, never visible counts.
// DressReach returns before Colony for Wildwood. Reefs use separate rights.
void HoldSurfaces(const Mosaic::ArrivalGrid& grid)
{
    // Authored LOD0 float bounds in cm, with the original 11/11/3 extension
    // from Landscape/Author.py for Flora.py and BeachArt.py at 2e74f668.
    struct Box { FVector Low,High; };
    static const Box boxes[]={
        {{-126.83802795410156,-97.83223724365234,-25.697513580322266},{121.96935272216797,97.15275573730469,15.684396743774414}}, // Scarp
        {{-33.21853828430176,-41.96852111816406,-9.769701480865479},{38.81755447387695,30.159608840942383,7.751341342926025}}, // Shale
        {{-87.49189758300781,-37.72918701171875,-10.516984939575195},{81.96442413330078,40.326900482177734,10.960052490234375}}, // Wrack
        {{-81.65623474121094,-30.702173233032227,-10.878009796142578},{71.15372848510742,26.565186500549316,11.808608055114746}}, // Crook
        {{-58.67280197143555,-28.900619506835938,-9.610248565673828},{64.03025817871094,21.73894500732422,16.568037033081055}}, // Splitwood
        {{-65.68999481201172,-31.153404235839844,-8.174184799194336},{65.01607894897461,35.44954490661621,7.016719341278076}}, // Brushwood
        {{-38.75875282287598,-25.49792766571045,-6.769999980926514},{39.36142349243164,25.935776710510254,6.166800022125244}}, // SlateFans
        {{-35.56576919555664,-23.96507453918457,-10.949999809265137},{33.02365493774414,24.79636859893799,10.949999809265137}}, // Washstones
        {{-40.617448806762695,-22.40371322631836,-5.880000114440918},{40.689369201660156,22.089784622192383,5.4191999435424805}}, // QuartzChips
    };
    int counts[9]{};
    const auto keep=[&](int k,FVector loc,FVector up,FVector axis,FVector scale)
    {
        const auto& box=boxes[k];
        const auto c=(box.Low+box.High)*.5,e=(box.High-box.Low)*.5;
        const auto across=(up^axis).GetSafeNormal();
        const auto u=(across^up).GetSafeNormal()*scale.X,v=across*scale.Y,n=up*scale.Z;
        const auto offset=u*c.X+v*c.Y+n*c.Z;
        const auto ext=u.GetAbs()*e.X+v.GetAbs()*e.Y+n.GetAbs()*e.Z;
        const double r=.01*(std::hypot(offset.X,offset.Y)+std::hypot(ext.X,ext.Y));
        assert(r>0. && r<=3.);
        Prior.push_back({loc.X*.01,loc.Y*.01,r});
#ifdef BIOSPHERE_SURVEY133
        constexpr unsigned slots[]={24,20,23,25,26,27,28,29,30};
        const auto& disk=Prior.back();
        SourceBoxes[{disk.X,disk.Y}]={slots[k],u,v,n,c,e,0.};
#endif
        ++counts[k];
    };
    const auto bed=[this](double x,double y){return Ground(x,y);};
    const auto face=[&](int i,int j)
    {
        constexpr double pitch=512./144.;
        const double x=(i+Coast::Unit(Field.Seed,i,j,985))*pitch;
        const double y=(j+Coast::Unit(Field.Seed,i,j,986))*pitch;
        const auto b=Mosaic::Bedding(Field,i,j,x,y,bed);
        if (!b.Width) return;
        const double reach=std::hypot(1.61*b.Width,.96*b.Height)+.17;
        if (OnStone(x,y,reach)) return;
        double gap;
        Cover(x,y,gap);
        const double z=Ground(x,y);
        if (gap<reach+.25 || Floodplain(x,y,z)) return;
        const auto up=FVector(-b.RiseX,-b.RiseY,1.).GetSafeNormal();
        const auto axis=FVector(b.RiseY,-b.RiseX,0.).GetSafeNormal();
        const auto across=up^axis;
        for (int a=-1;a<=1;++a) for (int h=-1;h<=1;++h)
        {
            if (!a && !h) continue;
            const auto edge=FVector(x,y,z)+axis*(a*1.61*b.Width)+across*(h*.96*b.Height);
            if (Floodplain(edge.X,edge.Y,edge.Z-.20)) return;
        }
        keep(0,FVector(x*100.,y*100.,z*100.)-up*1.2,up,axis,{b.Width,b.Height,.9});
    };
    for (int k=0;k<grid.All() && counts[0]<1200;++k)
    {
        const auto p=grid.Island(k);
        for (int pass=0;pass<4 && counts[0]<1200;++pass) face(2*p.X+pass%2,2*p.Y+pass/2);
    }
    for (int ray=0;ray<4*Mosaic::ReefSearch::Rays;++ray)
    {
        const auto sites=Mosaic::Drift(Field,ray,bed);
        for (int slot=0;slot<int(sites.size());++slot)
        {
            const auto& s=sites[slot];
            if (!s.Scale) continue;
            const auto f=Mosaic::Form(Field.Seed,ray,slot);
            const int k=f.Variant ? (s.Wood ? 2 : 5)+f.Variant : s.Wood ? 2 : 1;
            const double radius=(s.Wood ? .93 : .5)*s.Scale;
            if (counts[k]>=(s.Wood ? 384 : 8192) || OnStone(s.X,s.Y,radius) || Floodplain(s.X,s.Y,s.Z)) continue;
            double gap;
            Cover(s.X,s.Y,gap);
            if (gap<radius+.25) continue;
            const auto up=FVector(-s.RiseX,-s.RiseY,1.).GetSafeNormal();
            const double a=std::cos(s.Yaw),b=std::sin(s.Yaw);
            const FVector axis(a,b,a*s.RiseX+b*s.RiseY);
            const FVector pos(s.X*100.,s.Y*100.,s.Z*100.);
            keep(k,pos+up*(s.Scale*(s.Wood ? .30 : -.45)),up,f.Reverse ? -axis : axis,
                 FVector(f.LongScale,f.WideScale,1.)*s.Scale);
        }
    }
    std::printf("surfaces");
    for (int n:counts) std::printf(" %d",n);
    std::printf("\n");
}
