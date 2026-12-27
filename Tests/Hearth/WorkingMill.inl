// A siting trial only. Keep the original working span untouched. Ask whether
// the same local settings could travel with their supports into an adjacent
// Homestead bay. Missing floors and unknown authorizations remain blockers.
void WorkingMill(View V,const Arrangement& A)
{
    namespace E=Echoes;
    const auto Surface=[](double X,double)
    {
        const bool Wet=X>=3.;
        return E::Ground{Wet ? -.35 : .45+std::max(0.,-X-4.)*.06,0.,.06,true,Wet,false};
    };
    const auto Pin=E::Survey(E::Mill,3,7,{17,0.,0.,60,61,true},Surface);
    assert(Pin && Pin->Past.Bay.Site==500 && Pin->Past.Bay.World==91);
    const E::Visit Repaired{{E::Origin::Installed,780,100,1004},
                            {E::Origin::Installed,781,200,2002},91,500,502};
    const auto Kit=E::Interior(*Pin,Repaired);
    assert(Kit.Sleeve);
    const auto Foot=[](const E::Module& M)
    {
        return Box{100.*M.Centre.X,100.*M.Centre.Y,50.*M.Size.X,50.*M.Size.Y,1.,0.};
    };
    const auto Overlaps=[](const E::Module& M,double Low,double High)
    {
        return M.Solid && 100.*(M.Centre.Z+M.Size.Z*.5)>Low &&
                          100.*(M.Centre.Z-M.Size.Z*.5)<High;
    };
    bool Gear=false,Saw=false;
    for (const auto& M:Kit.Pieces)
    {
        if (M.Part==E::Trace::Gear && Overlaps(M,0.,72.) &&
            HomePhysics::Intersect(V.Table.Frame,Foot(M))) Gear=true;
        if (M.Part==E::Trace::Saw && Overlaps(M,0.,94.) &&
            HomePhysics::Intersect(V.Chairs[0],Foot(M))) Saw=true;
    }
    assert(Gear && Saw); // Do not drop the old test layout on the mill origin.

    // Echoes +Y upstream. One proposed 360 cm bay beyond the mill, with
    // a second bay for the bookcase and a landing outside its north door.
    // Local positions only. Never replace a pin or relocate a saved home.
    constexpr double Upstream=360.;
    V.Door={0,531,9,161,0,1};
    V.Fire={240,0,58,58,1,0};
    V.Floors={Point{0,-360},Point{0,0},Point{0,360},Point{0,720}};
    V.H.Window.At.X=-171.;
    Display D;
    assert(Arrange(A,V,D).Ready() && D[0].Foot.X==66. && D[0].Foot.Y==29.);
    const Box Window{-171,0,9,161,-1,0};
    auto Fits=[&](Box B,double Low,double High)
    {
        B.Y+=Upstream;
        for (const auto& M:Kit.Pieces)
            if (Overlaps(M,Low,High) && HomePhysics::Intersect(B,Foot(M))) return false;
        return true;
    };
    for (auto B:V.Chairs) assert(Fits(B,0.,94.));
    assert(Fits(V.Fire,-4.,48.) && Fits(V.Door,0.,260.) && Fits(Window,0.,260.) &&
           Fits(V.Table.Frame,0.,72.) && Fits(V.Bookcase,0.,158.));
    for (unsigned I=0;I<A.Count;++I) assert(Fits(D[I].Foot,D[I].Bottom,D[I].Top));
    for (const auto& Tile:V.Floors)
        for (int X=-180;X<=180;X+=30)
            for (int Y=-180;Y<=180;Y+=30)
                assert(Surface((Tile.X+X)/100.,(Tile.Y+Upstream+Y)/100.).Dry());
    // Homestead Fire needs grade, outside the floor itself. Reject the
    // former eastward position because the footprint crosses the wet line.
    assert(V.Fire.X-V.Fire.HalfX>180. && Surface((V.Fire.X+V.Fire.HalfX)/100.,3.6).Dry());
    assert(!Surface((255.+V.Fire.HalfX)/100.,3.6).Dry());

    // Every segment is checked against the same solid modules at 196 cm.
    // Inspect also reserves the other stand, sweeps the proposed furniture
    // and checks support under both routes to the new outer landing.
    auto MillWalk=[&](Point P,Point Q)
    {
        P.Y+=Upstream;
        Q.Y+=Upstream;
        for (const auto& M:Kit.Pieces)
            if (Overlaps(M,1.,196.) && Crosses(Foot(M),P,Q,42.)) return false;
        return true;
    };
    const Corner Room{V.Door,V.Table.Frame,V.Fire,V.Chairs,{},42.,85.,true};
    auto Exits=[&] {
        return Inspect(Room,[&](Point P,Point Q){return V.Walk(P,Q) && MillWalk(P,Q);},
                       [](int,Point){return true;});
    };
    const auto Route=Exits();
    assert(Route.Ready());
    const auto NearSeat=Route.Stand[0];
    const Point West{-248.,-Upstream},Inside{-12.,-Upstream};
    assert(MillWalk(West,Inside) && MillWalk(Inside,NearSeat) && V.Walk(Inside,NearSeat));
    for (const Box B:{V.Table.Frame,V.Fire,V.Chairs[0],V.Chairs[1],Window,V.Bookcase})
        assert(!Crosses(B,Inside,NearSeat,42.));
    assert(!MillWalk(West,{46.,-Upstream})); // cannot walk through working gear
    V.Floors[3]=V.Floors[2];
    assert(Exits().Why==Obstacle::Door);
    std::puts("Echoes PASS | origin conflicts with saw and gear, dry +360 cm proposal, west approach, two exits, wet edge refused");
}
