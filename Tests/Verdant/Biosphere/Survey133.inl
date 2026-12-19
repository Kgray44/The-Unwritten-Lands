// Editor 440bc3b2 Survey133B. Consume the captured order and exact discs
// passed to FLayer::Work.Keep, including suppressed and pending slots.
// This is an offline oracle only. No native code reads a CSV.
void ReadSurvey133(InitialFloor& fixture,const std::string& name,const W::World& world)
{
    using XY=std::pair<double,double>;
    using Stamp=W::EventRights::Receipt;
    std::map<XY,std::size_t> original;
    std::map<XY,unsigned> derived;
    for (std::size_t i=0;i<fixture.Prior.size();++i)
    {
        const auto& d=fixture.Prior[i];
        assert(original.emplace(XY{d.X,d.Y},i).second);
    }
    for (int i=0;i<18;++i) for (const auto& pose:fixture.ValePlants[i])
        derived[{pose.Location.X*.01,pose.Location.Y*.01}]=31u+unsigned(i);
    for (const auto& d:fixture.Retained.Flowers.Disks) derived[{d.X,d.Y}]=49;
    assert(derived.size()+fixture.SourceBoxes.size()==original.size());
    Stamp captured,regrouped;
    captured.Word(original.size());
    regrouped.Word(original.size());
    auto native=fixture.Prior;
    std::ifstream file(name+"Native.csv");
    std::string line;
    assert(std::getline(file,line) && line=="Kind,Id,Form,Ordinal,X,Y,RadiusM,Realized");
    std::ofstream audit(name+"Boxes.csv");
    audit<<"Slot,Ordinal,X,Y,OldR,NativeR,Wind,Ux,Uy,Uz,Vx,Vy,Vz,Nx,Ny,Nz,Cx,Cy,Cz,Ex,Ey,Ez\n"
         <<std::setprecision(17);
    struct Changes
    {
        unsigned Count=0,AboveMicron=0;
        double Low=0.,High=0.;
    };
    std::map<unsigned,Changes> bySlot;
    std::size_t moved=0,inversions=0;
    unsigned lastSlot=0;
    for (std::size_t i=0;i<native.size();++i)
    {
        assert(std::getline(file,line));
        std::replace(line.begin(),line.end(),',',' ');
        std::istringstream stream(line);
        std::string kind;
        std::size_t index=0;
        unsigned id=0,form=0,realized=0;
        auto& d=native[i];
        assert(stream>>kind>>id>>form>>index>>d.X>>d.Y>>d.R>>realized);
        stream>>std::ws;
        assert(stream.eof() && kind=="initial" && !id && !form && index==i && realized==1 &&
               d.R>0. && d.R<=3. && std::isfinite(d.X+d.Y));
        const XY key{d.X,d.Y};
        const auto pos=original.find(key);
        assert(pos!=original.end());
        moved+=pos->second!=i;
        const auto& ref=fixture.Prior[pos->second];
        original.erase(pos);
        captured.Disc(d.X,d.Y,d.R);
        regrouped.Disc(ref.X,ref.Y,ref.R);
        const auto box=fixture.SourceBoxes.find(key);
        const unsigned slot=box!=fixture.SourceBoxes.end()?box->second.Slot:derived.at(key);
#ifdef BIOSPHERE_PRIORITY
        fixture.SurveySlots.push_back(slot);
#endif
        inversions+=slot<lastSlot;
        lastSlot=slot;
        auto& stats=bySlot[slot];
        ++stats.Count;
        const double delta=d.R-ref.R;
        stats.Low=std::min(stats.Low,delta);
        stats.High=std::max(stats.High,delta);
        if (std::abs(delta)>1.e-6) ++stats.AboveMicron;
        if (box==fixture.SourceBoxes.end()) continue;
        const auto& shape=box->second;
        audit<<slot<<','<<i<<','<<d.X<<','<<d.Y<<','<<ref.R<<','<<d.R<<','<<shape.Wind;
        for (const auto& v:{shape.U,shape.V,shape.N,shape.Center,shape.Extent})
            audit<<','<<v.X<<','<<v.Y<<','<<v.Z;
        audit<<'\n';
    }
    audit.close();
    assert(audit && original.empty() && !std::getline(file,line));
    const auto expected=world.Digest==Route::Wildwood.Digest?0x9840758fb45879d0ull:
                        world.Digest==Route::Corrie.Digest?0xac90b91b5634d864ull:
                        world.Digest==Route::Ridge.Digest?0x217c4cba6137bbe3ull:0ull;
    std::printf("native %s n=%zu reordered=%zu slot_inversions=%zu old_radius=%016llx exact=%016llx\n",
                name.c_str(),native.size(),moved,inversions,regrouped.Value,captured.Value);
    assert(expected && captured.Value==expected);
    for (const auto& [slot,row]:bySlot)
        std::printf("slot %s %u n=%u micron=%u delta=%.12g..%.12g\n",
                    name.c_str(),slot,row.Count,row.AboveMicron,row.Low,row.High);
    fixture.Prior.swap(native);
    fixture.SourceBoxes.clear();
}
