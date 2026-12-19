// Re-solve from the separate V6 5c513f3c packet, after the native
// e6399029 Site134A lane check. Never filter a live packet in V3.
{
    assert(place=="Ridge" && frame.Expected==0x27500f930539f60cull && frame.Parts==230);
    constexpr EventId heldOut=16247572673260448576ull;
    constexpr double x0=-126.47146668133097,y0=53.11834653013943;
    const auto laneBlocked=[&](int station){
        const double d=1.60-3.*station/24.;
        return s.OnStone(x0+.8936082240503557*d,y0-.44884779370023614*d,.15);
    };
    assert(laneBlocked(0) && laneBlocked(1) && laneBlocked(2) && !laneBlocked(3));
    std::ifstream next134("Ridge-FreshClaims.txt");
    ER::Envelope v134{};
    assert(next134>>v134.Version>>v134.Seed>>v134.Producer>>v134.Digest>>v134.Snapshot>>
           v134.Groups>>v134.Parts>>v134.Expected);
    assert(v134.Version==frame.Version && v134.Seed==frame.Seed && v134.Producer==frame.Producer &&
           v134.Digest==frame.Digest && v134.Snapshot==frame.Snapshot &&
           v134.Expected==0xd83e805d757882c0ull && v134.Groups==4 && v134.Parts==206);
    std::vector<ER::Part> nextRows;
    for (const auto& prev:packet)
    {
        if (prev.Event==heldOut)
        {
            assert(prev.Form==454 && prev.Count==24 && liveParts.erase({prev.Event,prev.Ordinal})==1);
            continue;
        }
        ER::Part q{};
        assert(next134>>q.Event>>q.Form>>q.Count>>q.Ordinal>>q.X>>q.Y>>q.RadiusM>>q.LowM>>q.HighM);
        assert(q.Event==prev.Event && q.Form==prev.Form && q.Ordinal==prev.Ordinal && q.Count==prev.Count &&
               q.X==prev.X && q.Y==prev.Y && q.RadiusM==prev.RadiusM && q.LowM==prev.LowM && q.HighM==prev.HighM);
        nextRows.push_back(q);
    }
    next134>>std::ws;
    assert(next134.eof() && nextRows.size()==206 && liveParts.size()==206);
    assert(!valid(frame,packet) && !valid(frame,nextRows) && !valid(v134,packet));
    packet=std::move(nextRows);
    frame=v134;
}
