// Compare all earlier, reserved and accepted rows with a separate disc
// index. Low-overhead clearance is a caller certificate, never implied.
{
    assert(p.Current() && !old.Current());
    assert(!old.Clear(0.,0.,1.) && !p.Clear(500.,-100.,.5) && !p.Clear(0.,0.,4.51));
    assert(!p.Clear(0.,0.,.1).value() && !p.Clear(60.,6.9,.2).value());
    auto unrelated=p;
    ++unrelated.Token;
    assert(!unrelated.Clear(-100.,20.,1.));
    unsigned allowed=0,closed=0,overhead=0;
    for (int i=0;i<2400;++i)
    {
        const auto& base=s.Parents[Coast::Scramble(unsigned(i)*57u)%s.Parents.size()];
        const double x=base.X+20.*Coast::Unit(w.Producer,i,0,719)-10.;
        const double y=base.Y+20.*Coast::Unit(w.Producer,i,0,720)-10.;
        const double r=std::array{.063,.45,1.37,3.27,4.5}[i%5];
        bool free=std::hypot(x,y)>=std::sqrt(45.)+r &&
                  (x< -r || x>68.+r || std::abs(y)>3.55+r) &&
                  (x<43.-r || x>61.+r || y< -r || y>7.+r);
        for (int j=bin(y)-2;j<=bin(y)+2;++j)
        for (int k=bin(x)-2;k<=bin(x)+2;++k)
        {
            const auto it=cover.find({k,j});
            if (it!=cover.end()) for (const auto& d:it->second)
                if (std::hypot(x-d.X,y-d.Y)<=d.R+r) free=false;
        }
        bool crowns=true;
        for (const auto& a:s.Parents)
        {
            if (std::abs(a.X-x)>10. || std::abs(a.Y-y)>10.) continue;
            const auto& profile=*Art::Find(a.Form);
            const double d=std::hypot(a.X-x,a.Y-y);
            if (d<=r+a.Scale*profile.CrownM) crowns=false;
            if (profile.Intent==Art::Collision::ExistingProxy && d<=r+1.15*a.Scale) free=false;
        }
        const auto q=p.Clear(x,y,r);
        assert(q && *q==(free && crowns));
        if (*q) ++allowed;
        else ++closed;
        const auto low=p.ClearLow(x,y,r,[](const W::Stem&){return std::optional<bool>(true);});
        const auto highVeto=p.ClearLow(x,y,r,[](const W::Stem&){return std::optional<bool>(false);});
        assert(low && *low==free && highVeto==q);
        if (free && !crowns)
        {
            ++overhead;
            assert(!p.ClearLow(x,y,r,[](const W::Stem&){return std::optional<bool>{};}));
        }
    }
    assert(allowed && closed && overhead);
    std::printf("rights open=%u closed=%u needs_vertical=%u\n",allowed,closed,overhead);
}
