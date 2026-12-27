// Host-only ownership, display policy and synthetic HomeSave are fixtures.
// Fellowship supplies the real admission, connection and observation checks.
// Text below is just a one-direction test pipe, never a gameplay protocol.
namespace F=Fellowship;
struct VisitorPolicy : View
{
    const Arrangement* Accepted{};
    int Version=0;
    ItemId Hidden=0;
    F::Key Generation() const { return 15; }
    int Serial() const { return Version; }
    F::Key SiteKey(Guid G) const { return G==L.Site ? 230 : 0; }
    const Arrangement& Current() const { return *Accepted; }
    Appearance PublicLook(ItemId I,F::Link Who) const
    {
        using enum Appearance;
        if (Who.Actor!=12 || I==this->Hidden) return Appearance::Hidden;
        switch (I)
        {
        case 11: case 15: case 16: case 17: return Book;
        case 12: return Album;
        case 13: return Appearance::Curtain;
        case 14: return Planter;
        case 18: return BlankFrame;
        case 19: return Candle;
        default: return Appearance::Hidden;
        }
    }
};
struct Endpoint
{
    Trial::Key WorldId;
    int AuthoredRevision=1;
    unsigned Digest=300;
    bool Ready=true,ClientReady=false;
    bool HasAuthority() const {return true;}
    bool IsLocalController() const {return false;}
    int GetWorld() const {return 1;}
};

void Send(const RoomView& Frame)
{
    std::cout << std::setprecision(17) << Frame.Visible;
    if (!Frame.Visible)
    {
        assert(Frame==RoomView{});
        std::cout << '\n';
        return;
    }
    auto Pose=[](RelativePose P)
    {
        std::cout << ' ' << P.X << ' ' << P.Y << ' ' << P.Z << ' ' << P.Cos << ' ' << P.Sin;
    };
    std::cout << ' ' << Frame.DoorOpen << ' ' << Frame.Lit
              << ' ' << Frame.Occupied[0] << ' ' << Frame.Occupied[1];
    for (auto Seat:Frame.Seats) Pose(Seat);
    Pose(Frame.Table);
    Pose(Frame.Door);
    Pose(Frame.Fire);
    std::cout << ' ' << unsigned(Frame.Count);
    for (unsigned I=0;I<Frame.Count;++I)
    {
        const auto& Item=Frame.Items[I];
        std::cout << ' ' << unsigned(Item.Look);
        Pose(Item.Pose);
        std::cout << ' ' << Item.Width << ' ' << Item.Depth << ' ' << Item.Height << ' ' << unsigned(Item.Draw);
    }
    std::cout << '\n';
}

void Publish(Trial::House& H,const View& V,const Arrangement& A)
{
    auto Room=Trial::Mill;
    Room.World=H.Saved.World;
    Room.Window=H.Saved.Pieces[2].Id;
    Endpoint Peer{Room.World},Island{Room.World};
    VisitorPolicy Policy{V,&A,H.Saved.Serial};
    F::Descriptor Land{{L.World,1,300},71,3,4,5,15};
    F::Visit Visit(1,12);
    F::Grant Grant{71,12,5,230,true,true};
    F::Link Link{1,102,12};
    auto Show=[&] {return ObserveRoom<Trial::Kind>(Visit,Link,Grant,Land,Peer,Island,H,Room,
                                                Trial::Vec{},Trial::Bounds,Policy);};
    auto Clear=[&] {assert(Show()==RoomView{});};
    assert(Visit.Begin(Link,Land,Grant,10,100)==F::Admission::Waiting);
    assert(Visit.Finish(Link,Land,Land,Grant,11,false)==F::Admission::Waiting);
    Clear();
    Send(Show());
    Peer.ClientReady=true;
    assert(Visit.Finish(Link,Land,Land,Grant,12,true)==F::Admission::Ready);
    assert(!Visit.Allows(Link,Land,Grant,F::Right::Fit,230));
    const RoomView Original=Show();
    assert(Original.Visible && Original.Count==9 && !Original.Occupied[0]);
    Send(Original);
    ++Grant.Site; Clear(); --Grant.Site;
    ++Land.Generation; Clear(); --Land.Generation;
    ++Island.Digest; Clear(); --Island.Digest;
    ++Policy.Version; Clear(); --Policy.Version;
    Peer.ClientReady=false; Clear(); Peer.ClientReady=true;
    Policy.Hidden=15; // Bottom book and both dependent books must vanish.
    const auto Filtered=Show();
    assert(Filtered.Count==6 && Filtered.Items[4].Look==Appearance::BlankFrame);
    Send(Filtered);
    Policy.Hidden=0;
    Trial::Builder Reader{H,11,Room.Chairs[0]};
    Passage Live{H,Policy};
    Seats Chair{Reader,Room,Live};
    auto Toggle=[&] {assert(Chair.Interact(Chair.Inspect()).Outcome==EHomeOutcome::Accepted);};
    Toggle();
    assert(Show().Occupied[0]);
    H.Saved.Pieces[0].Active=Policy.DoorOpen=false;
    Policy.Version=++H.Saved.Serial;
    Display D;
    assert(Arrange(A,Policy,D).Why==Fit::Passage);
    const auto Closed=Show();
    assert(Closed.Visible && !Closed.DoorOpen && Closed.Occupied[0] && Closed.Items==Original.Items);
    Send(Closed);
    Grant.Observe=false;
    Clear();
    Send(Show());
    Grant.Observe=true;
    assert(Visit.End(Link,[&](F::Link){ Clear(); }));
    assert(H.Uses.size()==1); // The viewer did not own this chair.
    Toggle();
    H.Saved.Pieces[0].Active=Policy.DoorOpen=true;
    Policy.Version=++H.Saved.Serial;
    Clear();
    Send(Show());
    const auto Old=Link;
    ++Link.Serial;
    assert(Visit.Begin(Link,Land,Grant,30,100)==F::Admission::Waiting);
    assert(Visit.Finish(Link,Land,Land,Grant,31,true)==F::Admission::Ready);
    assert(!Visit.End(Old,[](auto){assert(false);}));
    const auto Fresh=Link;
    Link=Old;
    Clear();
    Send(Show());
    Link=Fresh;
    assert(Show()==Original);
    Send(Show());
}

void Observe()
{
    assert(!std::ifstream("private.bin",std::ios::binary));
    auto Receive=[]()
    {
        RoomView Out{};
        assert(std::cin >> Out.Visible);
        if (!Out.Visible) return Out;
        auto Pose=[](RelativePose& P)
        { assert(std::cin >> P.X >> P.Y >> P.Z >> P.Cos >> P.Sin); };
        assert(std::cin >> Out.DoorOpen >> Out.Lit >> Out.Occupied[0] >> Out.Occupied[1]);
        for (auto& Seat:Out.Seats) Pose(Seat);
        Pose(Out.Table);
        Pose(Out.Door);
        Pose(Out.Fire);
        unsigned Count=0;
        assert(std::cin >> Count && Count<=Out.Items.size());
        Out.Count=Byte(Count);
        for (unsigned I=0;I<Count;++I)
        {
            auto& Item=Out.Items[I];
            unsigned Look=0,Draw=0;
            assert(std::cin >> Look && Look && Look<=unsigned(Appearance::Candle));
            Pose(Item.Pose);
            assert(std::cin >> Item.Width >> Item.Depth >> Item.Height >> Draw && Draw<=100);
            Item.Look=Appearance(Look);
            Item.Draw=Byte(Draw);
        }
        return Out;
    };
    assert(Receive()==RoomView{});
    const auto First=Receive();
    const auto Near=[](double A,double B){return std::abs(A-B)<1.e-6;};
    assert(First.Visible && First.Lit && First.DoorOpen && First.Count==9);
    assert(Near(First.Seats[0].X,-104.) && Near(First.Seats[0].Y,76.) &&
           Near(First.Seats[1].X,-107.) && Near(First.Seats[1].Y,-75.));
    assert(Near(First.Table.X,-218.) && Near(First.Table.Y,-11.) && Near(First.Table.Cos,1.));
    assert(Near(First.Fire.X,-446.) && Near(First.Fire.Z,-18.) && Near(First.Door.X,-702.));
    assert(Near(First.Items[0].Pose.X,-257.) && Near(First.Items[0].Pose.Y,-29.));
    assert(First.Items[1].Look==Appearance::Album && First.Items[1].Pose.Z==60.5);
    assert(First.Items[2].Look==Appearance::Curtain && First.Items[2].Draw==16 &&
           Near(First.Items[2].Pose.Sin,std::sin(-1.5*std::numbers::pi/180.)));
    assert(First.Items[7].Look==Appearance::BlankFrame);
    const auto Filtered=Receive();
    assert(Filtered.Count==6 && Filtered.Items[4]==First.Items[7]);
    const auto Closed=Receive();
    assert(Closed.Visible && Closed.Items==First.Items && !Closed.DoorOpen &&
           Closed.Occupied[0] && !Closed.Occupied[1]);
    for (int I=0;I<3;++I) assert(Receive()==RoomView{});
    assert(Receive()==First);
    std::cin >> std::ws;
    assert(std::cin.eof());
    std::puts("Visitor pipe PASS | 8 views, 9 placements, hidden stack, closed door, revoked, reconnect, no save read");
}
