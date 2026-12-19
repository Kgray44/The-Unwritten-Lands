#pragma once

static void HabitatMinute(const W::Canopy& stand,const W::World& world,Z::Profiles profiles)
{
    // Matched sites and times. Change only live weather or daylight.
    Z::Pool vacant;
    unsigned dryDust=0,dampGnats=0,afterDust=0,nightGnats=0,stormLife=0;
    auto floor=[&](Z::V p)->std::optional<Z::Surface>
    {
        const auto ground=world.At(p.X,p.Y);
        if (!ground) return {};
        return Z::Surface{ground->ElevationM};
    };
    for (std::size_t i=0;i<stand.Count();i+=317)
    {
        const auto stem=*stand.Parent(i);
        const Z::V eye{stem.X+.6,stem.Y,stem.Z+1.65};
        for (int frame=0;frame<1440;frame+=20)
        {
            const auto key=Coast::Scramble(unsigned(stem.Id)^unsigned(frame)*0x78965391u);
            auto sample=[&](double rain,double wet,bool day)
            {
                const Z::Breeze breeze{{2.,1.,0.},.4,rain,wet};
                Z::Frame result;
                const auto f=Z::Nearby(world,stand,profiles,vacant,eye,breeze,day,key,floor,result);
                assert(result.Queries<=1);
                return f;
            };
            const auto dry=sample(0.,0.,true),humid=sample(0.,.63,true);
            const auto storm=sample(.8,.91,true),dark=sample(0.,.63,false);
            dryDust+=dry.Active() && dry.Type==Z::Kind::Dust;
            dampGnats+=humid.Active() && humid.Type==Z::Kind::Gnat;
            afterDust+=humid.Active() && (humid.Type==Z::Kind::Dust || humid.Type==Z::Kind::Grit);
            nightGnats+=dark.Active() && dark.Type==Z::Kind::Gnat;
            stormLife+=storm.Active();
        }
    }
    std::printf("matched habitat draws dust=%u wetGnat=%u wetDust=%u nightGnat=%u storm=%u\n",
                dryDust,dampGnats,afterDust,nightGnats,stormLife);
    assert(dryDust && dampGnats && !afterDust && !nightGnats && !stormLife);
}

static void Pollination()
{
    Z::Lupines<int> flowers;
    const auto loaded=[](int id){return id==3;};
    const Z::V position{-1.03,2.2,1.2};
    assert(!flowers.Nearest({},loaded).Token);
    flowers.Add(position,3);
    flowers.Add({},4);
    const auto flower=flowers.Nearest({},loaded);
    assert(flower.Token && (flower.P-position).Squared()==0.);
    assert(!flowers.Nearest({18.,1.,0.},loaded).Token);
    assert(!flowers.Valid(flower.Token,[](int){return false;}));
    const Z::Breeze calm{{1.,1.,0.},.5};
    auto bee=Z::Visitor(flower,.3,.7,16.,.8,calm,true,6);
    assert(bee.Active() && bee.Bloom==flower.Token);
    assert(!Z::Visitor({},.3,.7,16.,.8,calm,true,6).Active());
    assert(!Z::Visitor(flower,.3,.7,16.,.8,calm,false,6).Active());
    assert(!Z::Visitor(flower,.3,.7,7.,.8,calm,true,6).Active());
    assert(!Z::Visitor(flower,.3,.7,16.,.8,{{},.5,.8,.8},true,6).Active());
    assert(!Z::Visitor(flower,.3,.7,16.,.8,{{11.,0.,0.},.8},true,6).Active());
    unsigned perched=0;
    for (int i=0;i<108;++i)
    {
        Z::Move(bee,calm,1./24.);
        const auto face=Z::Blade(bee,1.);
        for (int j=1;j<=Z::Rim;++j)
        {
            const auto a=face[j].Point-face[0].Point;
            const auto b=face[j%Z::Rim+1].Point-face[0].Point;
            assert(a.Cross(b).Squared()>1.e-19);
        }
        if ((bee.P-position).Squared()<.0009) ++perched;
    }
    assert(perched>=16 && (bee.P-position).Squared()>.15);
    // Each cell has two ways. The second resident in the same cell
    // must preserve the first visit until a third displaces the oldest.
    flowers.Add(position+Z::V{.1,0.,0.},3);
    assert(flowers.Valid(flower.Token,loaded));
    flowers.Add(position+Z::V{.2,0.,0.},3);
    assert(!flowers.Valid(flower.Token,loaded));
    std::printf("pollinator dockedFrames=%u lostOwner=retired\n",perched);
}

static void FootContact(const W::Canopy& stand,const W::World& world,Z::Profiles profiles)
{
    using Z::Kind;
    using Z::V;
    Z::Pool pool;
    Z::Flake leaf;
    leaf.Parent=1;
    leaf.Life=8.;
    leaf.P={.62,0.,0.};
    leaf.State=Z::Phase::Rest;
    for (int i=0;i<4;++i) assert(pool.Admit(leaf));
    auto gnat=leaf;
    gnat.Parent=0;
    gnat.Type=Kind::Gnat;
    gnat.State=Z::Phase::Air;
    gnat.P={.73,0.,1.56};
    for (int i=0;i<4;++i) assert(pool.Admit(gnat));
    const V heading{1.,0.,0.};
    assert(!pool.Plant({},heading,4.3,0.,0.).Leaves);
    assert(!pool.Plant({},heading,7.6,.1,0.).Leaves);
    assert(!pool.Plant({4.,0.,0.},heading,7.6,0.,0.).Insects);
    auto damp=pool;
    damp.Wet=.6;
    assert(!damp.Plant({},heading,7.6,0.,0.).Leaves);
    assert(!damp.Plant({},heading,7.6,0.,.7).Leaves);
    const auto sprint=pool.Plant({},heading,7.6,0.,.12);
    assert(sprint.Leaves==2 && sprint.Insects==3 && pool.Slots[0].Velocity.X>2.);
    assert(!pool.Slots[2].Lifted && !pool.Slots[7].Lifted);

    // A newly wetted frame must also remove already airborne dry material.
    for (const auto kind:{Kind::Dust,Kind::Grit})
    {
        auto dust=gnat;
        dust.Type=kind;
        Z::Move(dust,{{2.,0.,0.},.3,0.,.15},1./24.);
        assert(!dust.Active());
    }
    unsigned kicked[3]{};
    for (std::size_t i=0;i<stand.Count();i+=29)
    {
        const auto p=*stand.Parent(i);
        const auto site=world.At(p.X+.92,p.Y);
        if (!site) continue;
        const V sole{p.X+.92,p.Y,site->ElevationM};
        const V eye=sole+V{0.,0.,1.64};
        const auto support=[&](V q){return std::optional{Z::Surface{q.Z}};};
        Z::Underlight contact;
        Z::Pool litter;
        const Z::Footfall foot{sole,heading,7.6};
        contact.Queue(foot);
        const auto step=contact.Advance(litter,world,stand,profiles,eye,{},1./24.,support,[]{return true;});
        assert(step.Queries<=1 && step.Reads<=216 && step.Emitted<=1 && step.Emitted==step.Released);
        contact.Queue(foot);
        assert(contact.Step.Speed==0.);
        if (!step.Released) continue;
        const auto& f=litter.Slots[0];
        const auto cover=*stand.At(world,sole.X,sole.Y);
        assert(f.Parent && f.State==Z::Phase::Air && f.Lifted && f.Velocity.Z>2.);
        assert((f.Type==Kind::Maple && cover.Maple>=.055) ||
               (f.Type==Kind::Birch && cover.Birch>=.055) ||
               (f.Type==Kind::Needle && cover.Needles>=.055));
        ++kicked[int(f.Type)];
        Z::Frame missing;
        assert(!foot.Scatter(world,stand,{},eye,{},1,support,missing).Active());
        assert(!foot.Scatter(world,stand,profiles,eye,{{},0.,0.,1.},1,support,missing).Active());
        assert(!missing.Queries && !missing.Reads);
    }
    std::printf("sprint maple=%u birch=%u spruce=%u loose=%u scattered=%u\n",
                kicked[0],kicked[1],kicked[2],sprint.Leaves,sprint.Insects);
    for (const auto count:kicked) assert(count);
}
