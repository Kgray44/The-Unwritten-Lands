#include "PartsTray.h"
#include <cassert>
#include <memory>
#include <set>
#include <vector>

int main()
{
    using namespace WayfinderII::Jig;
    using namespace Ingenuity::Forge;
    using namespace Ingenuity::Forge::Spatial;
    assert(BodyVisible(Trace::Profile,20,10,22,18,960,400));
    for (auto Other:{Trace::Socket,Trace::Near,Trace::Axis,Trace::Pitch,Trace::Connected,Trace::Limited,Trace::Blocked})
        assert(!BodyVisible(Other,20,10,22,18,960,400));
    assert(!BodyVisible(Trace::Profile,-20,10,22,18,960,400));
    assert(!BodyVisible(Trace::Profile,20,10,20,10,960,400));
    assert(!BodyVisible(Trace::Profile,20,10,20,400,960,400));
    assert(!BodyVisible(Trace::Profile,20,10,NAN,18,960,400));
    // A centred bare shaft must produce a visible outline at 1280x720
    // with the default 66 degree workshop lens. Ignore any port markers.
    {
        int Edges=0;
        const double Focal=640./std::tan(33.*Tau/360.);
        Outline(Make(Kind::Shaft),{},[&](Vec A,Vec B,Trace Style){
            const double K=Focal/(590.+A.X), J=Focal/(590.+B.X);
            if (BodyVisible(Style,640.+K*A.Y,360.-K*A.Z,640.+J*B.Y,360.-J*B.Z,1280.,590.))
                ++Edges;
        });
        assert(Edges>=24);
    }
    struct Station
    {
        std::unique_ptr<Composer> Parts=std::make_unique<Composer>();
        std::unique_ptr<Editor> Tool=std::make_unique<Editor>();
        Grant AccessNow{1,42,Access::Edit};
        Knife Blade{};
        int Requests=0,Commits=0;
        Snapshot Read() const { return Observe(AccessNow,*Parts,Blade); }
        Proposal Preview(Stamp Seen,Placement P)
        {
            ++Requests;
            return Tool->Preview(AccessNow,*Parts,Blade,Seen,P);
        }
        void Cancel(Token K) { Tool->Cancel(K); }
        Reply Submit(Token K) { ++Commits; return Tool->Commit(AccessNow,*Parts,Blade,K); }
    };
    auto Face=[](double Y,double Z){return Sight{{-180,Y,Z},{1,0,0}};};
    static_assert(TrayLayout::Count>=12 && Catalog[10]==Kind::Switch && Catalog[11]==Kind::Motor);
    static_assert(TrayLayout::Count>=13 && Catalog[12]==Kind::Battery);
    static_assert(TrayLayout::Count>=16 && Catalog[13]==Kind::Drum && Catalog[14]==Kind::Load && Catalog[15]==Kind::Limit);
    for (double W:{480.,640.,960.,1280.,2560.})
    for (double Scale:{.8,1.,1.3})
    {
        const auto Bar=TrayLayout::Fit(W,W==2560.?1600.:W*9./16.,Scale);
        assert(Bar.Cell>0 && Bar.Left>0 && Bar.Top>0);
        assert(Bar.Hit(Bar.Left-1,Bar.Top)<0 && Bar.Hit(Bar.Left,Bar.Top+Bar.Cell)<0);
        assert(Bar.Hit(W,Bar.Top)<0 && Bar.Hit(NAN,Bar.Top)<0);
        for (int I=0;I<Bar.Count;++I)
            assert(Bar.Hit(Bar.Left+(I+.5)*Bar.Cell,Bar.Top+.5*Bar.Cell)==I);
    }
    assert(!TrayLayout::Fit(20,200,1.).Cell);
    using Lines=std::vector<std::array<double,4>>;
    std::set<Lines> Symbols;
    Station Bench;
    auto S=Bench.Read();
    PartsTray Tray;
    CarriedPart Hand;
    for (int I=0;I<TrayLayout::Count;++I)
    {
        const auto K=Catalog[I];
        Lines Mark;
        Silhouette(K,[&](double A,double B,double C,double D){
            assert(std::abs(A)<20. && std::abs(B)<20. && std::abs(C)<20. && std::abs(D)<20.);
            Mark.push_back({A,B,C,D});
        });
        assert(!Mark.empty() && Symbols.insert(Mark).second);
        Tray.Select(I);
        Tray.Press(S);
        assert(Hand.Lift(S,Bench,Tray) && Hand.Settings().Raw.Type==K);
        assert(!Tray.Release(S) && !Hand.Show(S,Bench)->Ghost && !Hand.Show(S,Bench)->Key.Sequence);
        if (K==Kind::Drum || K==Kind::Load || K==Kind::Limit)
        {
            // A loose drum or unsupported load may not have an installable token.
            Hand.Aim(S,Bench,Face(7.,K==Kind::Load ? 35. : K==Kind::Limit ? 85. : 142.));
            assert(FirstAxis(K)==(K==Kind::Limit ? Adjustment::Magnet : Adjustment::Size));
            if (K!=Kind::Limit)
            {
                Hand.Adjust(S,Bench,Adjustment::Size,1);
                const auto Large=Hand.Settings().Raw;
                assert(K==Kind::Load ? Large.PayloadKg==8. : Large.BarrelCm==8.);
                Hand.Adjust(S,Bench,Adjustment::Size,-1);
                Hand.Adjust(S,Bench,Adjustment::Size,-1);
                const auto Small=Hand.Settings().Raw;
                assert(K==Kind::Load ? Small.PayloadKg==2. : Small.BarrelCm==5.);
            }
            Hand.Cancel(Bench);
            continue;
        }
        assert(Hand.Aim(S,Bench,Face(7.,140.)).Status==Result::Preview);
        auto Q=Hand.Show(S,Bench);
        assert(Q && Q->Ghost && Q->Ghost->Type==K && Q->Ghost->Pos.Y==7.);
        const auto Old=Q->Key;
        const auto Cost=Bench.Requests;
        Hand.Aim(S,Bench,Face(7.,140.));
        assert(Cost==Bench.Requests);
        Hand.Cancel(Bench);
        assert(Hand.Confirm(S,Bench,Old).Status==Result::Rejected);
    }
    assert(Bench.Commits==0 && Bench.Parts->Built.Count==0);
    {
        auto Sample=S;
        Tray.Select(11);
        Tray.Step(1);
        assert(Tray.Selection()==12);
        Tray.Press(Sample);
        const auto Pick=Tray.Release(Sample);
        assert(Pick && Pick->Raw.Type==Kind::Battery);
        Tray.Step(1);
        assert(Tray.Selection()==13%TrayLayout::Count);
        Tray.Step(-1);
        assert(Tray.Selection()==12);
        assert(Sample.Installed.Put(Make(Kind::Battery)));
        const auto Key=Sample.Installed.Parts[0].Id;
        auto& ReadingNow=Sample.BySlot[0];
        assert(!BatteryReading(Sample,Key));
        ReadingNow.Owner=Key;
        ReadingNow.StoredJ=0.;
        assert(BatteryReading(Sample,Key)==&ReadingNow && !MotorReading(Sample,Key));
        assert(BatteryReading(Sample,Key)->StoredJ==0.);
        ReadingNow.BatteryA=-1.;
        assert(BatterySupplying(Sample) && ActiveBattery(Sample)==&ReadingNow);
        Sample.Turning=true;
        assert(!BatterySupplying(Sample) && ActiveBattery(Sample)==&ReadingNow);
        ReadingNow.BatteryA=.45;
        assert(ActiveBattery(Sample)==&ReadingNow);
        Sample.Turning=false;
        assert(!BatterySupplying(Sample));
        Sample.Overload=true;
        assert(!ActiveBattery(Sample));
        Sample.Overload=false;
        Sample.Overcurrent=true;
        assert(!ActiveBattery(Sample));
        Sample.Overcurrent=false;
        ReadingNow.BatteryA=0.;
        assert(!ActiveBattery(Sample));
        ReadingNow.BatteryA=NAN;
        assert(!ActiveBattery(Sample));
        assert(!BatterySupplying(Sample));
        ReadingNow.BatteryA=-1.;
        ReadingNow.Owner=Key+1;
        assert(!BatterySupplying(Sample));
        assert(!BatteryReading(Sample,Key));
        ReadingNow.Owner=Key;
        Sample.Read.Status=Result::Rejected;
        assert(!BatteryReading(Sample,Key));
    }
    {
        auto Sample=S;
        assert(Sample.Installed.Put(Make(Kind::Motor)));
        const auto IdNow=Sample.Installed.Parts[0].Id;
        auto& Meter=Sample.BySlot[0];
        assert(!MotorReading(Sample,IdNow));
        Meter.Owner=IdNow;
        assert(MotorReading(Sample,IdNow)==&Meter && !ConvertedWatts(Meter));
        Meter.MotorNm=0.;
        Meter.RadPerSec=4.;
        assert(ConvertedWatts(Meter)==0.);
        Meter.MotorNm=-.25;
        assert(ConvertedWatts(Meter)==-1.);
        Meter.RadPerSec=-4.;
        assert(ConvertedWatts(Meter)==1.);
        Meter.MotorA=0.;
        Meter.Rpm=-38.;
        assert(!ControlMotorReading(Sample));
        Sample.Turning=true;
        assert(ControlMotorReading(Sample)==&Meter);
        Meter.Owner=0;
        assert(!ControlMotorReading(Sample));
        Meter.Owner=IdNow;
        Sample.Overcurrent=true;
        assert(!ControlMotorReading(Sample));
        Sample.Overcurrent=false;
        Meter.RadPerSec=NAN;
        assert(!ConvertedWatts(Meter));
        Sample.Read.Status=Result::Unavailable;
        assert(!ControlMotorReading(Sample));
        assert(!MotorReading(Sample,IdNow));
    }
    // Exercise the actual last slot after the battery, including new stock.
    for (int I=13;I<TrayLayout::Count;++I)
    {
        Tray.Step(1);
        assert(Tray.Selection()==I);
    }
    Tray.Step(1);
    assert(Tray.Selection()==0);
    Tray.Step(-1);
    assert(Tray.Selection()==TrayLayout::Count-1);
    Tray.Select(11);
    Tray.Press(S);
    Tray.Select(0);
    assert(!Tray.Release(S));
    Tray.Press(S);
    Tray.Step(1);
    Tray.Step(-1);
    assert(!Hand.Lift(S,Bench,Tray));
    Tray.Press(S);
    ++Bench.AccessNow.Binding;
    S=Bench.Read();
    assert(!Hand.Lift(S,Bench,Tray));
    Bench.AccessNow.Mode=Access::Inspect;
    Tray.Press(S);
    Tray.Refresh(Bench.Read());
    assert(!Tray.Release(S));
    Tray.Press(Bench.Read());
    assert(!Tray.Release(S));
    Bench.AccessNow.Mode=Access::Edit;
    Tray.Press(S);
    assert(Hand.Lift(S,Bench,Tray));
    Hand.Aim(S,Bench,Face(2.2,140.));
    using A=Adjustment;
    auto Change=[&](A What,int Step=1,bool Fine=false){return Hand.Adjust(S,Bench,What,Step,Fine);};
    auto Ghost=[&]{return Hand.Show(S,Bench)->Ghost.value();};
    const auto Before=Hand.Show(S,Bench)->Key;
    Change(A::Grid);
    assert(Ghost().Pos.Y==0. && Hand.Settings().Raw.Pos.Y==2.2);
    assert(Hand.Confirm(S,Bench,Before).Status==Result::Rejected);
    Change(A::Grid);
    assert(Ghost().Pos.Y==2.2);
    Change(A::Yaw,1,true);
    Change(A::Tilt,-1,true);
    Change(A::Angles);
    assert(Ghost().Yaw==0 && Ghost().Tilt==0);
    Change(A::Angles);
    Change(A::Surface);
    assert(Ghost().Pos.X==36 && Ghost().Tilt==0);
    Change(A::Surface);
    assert(Ghost().Pos.X==0 && Ghost().Yaw>0 && Ghost().Tilt<0);
    Change(A::Spin,1,true);
    assert(Ghost().Spin>0.);
    Change(A::Depth,1,true);
    assert(Ghost().Pos.X==.1);
    Change(A::Module);
    Change(A::Size);
    assert(Ghost().Teeth.Module==1.5 && Ghost().Teeth.Count==21);
    int Tips=0;
    const auto G=Ghost();
    Outline(G,Ports{},[&](Vec From,Vec To,Trace Style){
        if (Style==Trace::Axis || ((From-G.Pos).Norm()>G.Radius+1.e-6)) return;
        if (Style==Trace::Pitch)
            assert(std::abs(G.Azimuth(To-G.Pos)-G.Spin)<1.e-6);
        assert(std::abs((To-G.Pos).Norm()-G.Outside())<1.e-6);
        ++Tips;
    });
    assert(Tips==21);
    assert(Hand.Aim(S,Bench,{{0,0,0},{0,1,0}}).Status==Result::Rejected &&
        Hand.Show(S,Bench)->State.Why==Reason::BadGeometry && !Hand.Show(S,Bench)->Key.Sequence);
    assert(Hand.Aim(S,Bench,Face(488.,140.)).Status==Result::Rejected);
    assert(!Hand.Show(S,Bench)->Key.Sequence);
    Hand.Aim(S,Bench,Face(2.,140.));
    auto Old=Hand.Show(S,Bench)->Key;
    Bench.AccessNow.Mode=Access::Pending;
    assert(!Hand.Show(Bench.Read(),Bench));
    assert(Hand.Confirm(S,Bench,Old).Status==Result::Rejected && Bench.Commits==0);
    Bench.AccessNow.Mode=Access::Edit;
    auto Lift=[&](Kind K,double Y){
        S=Bench.Read();
        Tray.Select(int(std::find(Catalog.begin(),Catalog.end(),K)-Catalog.begin()));
        Tray.Press(S);
        assert(Hand.Lift(S,Bench,Tray));
        Hand.Aim(S,Bench,Face(Y,140.));
    };
    auto Place=[&]{
        auto Key=Hand.Show(S,Bench)->Key;
        assert(Hand.Confirm(S,Bench,Key).Status==Result::Committed);
        assert(Hand.Confirm(S,Bench,Key).Status==Result::Rejected);
    };
    Lift(Kind::Gear,-40.);
    Place();
    Lift(Kind::Gear,40.);
    Place();
    Lift(Kind::Gear,1.);
    assert(Change(A::Magnet).Status==Result::Preview);
    assert(Hand.Show(S,Bench)->SnapCount==2);
    assert(Change(A::Target).Status==Result::Preview && Hand.Settings().Candidate==1);
    auto Target=Hand.Show(S,Bench)->SnapIds[1];
    Hand.Aim(S,Bench,Face(1.1,140.));
    assert(Hand.Settings().Candidate==1 && Hand.Show(S,Bench)->SnapIds[1]==Target);
    auto SnapKey=Hand.Show(S,Bench)->Key;
    assert(Change(A::Module).Why==Reason::Stale && !Hand.Show(S,Bench)->Key.Sequence);
    assert(Hand.Confirm(S,Bench,SnapKey).Status==Result::Rejected);
    assert(Change(A::Module).Status==Result::Preview && Hand.Settings().Candidate==1);
    Hand.Aim(S,Bench,Face(80.,140.));
    assert(Hand.Show(S,Bench)->SnapCount==1 && Hand.Settings().Candidate==0 &&
        Hand.Show(S,Bench)->SnapIds[0]==Target);
    Hand.Aim(S,Bench,Face(-80.,140.));
    assert(!Hand.Show(S,Bench)->Key.Sequence && !Hand.Show(S,Bench)->Ghost);
    assert(Change(A::Target).Status==Result::Preview && Hand.Show(S,Bench)->SnapIds[0]!=Target);
    Hand.Aim(S,Bench,Face(1.,140.));
    assert(Change(A::Magnet).Status==Result::Rejected && Ghost().Pos.Y==1.);
    Change(A::Magnet);
    Place();
    assert(Bench.Commits==3 && Bench.Read().Installed.Count==3);
    Lift(Kind::Shaft,180.);
    Change(A::Size,-1,true);
    assert(std::abs(Ghost().Length-79.9)<1.e-6);
    Hand.Cancel(Bench);

    // Full tray -> checked preview -> commit, not just cylinder arithmetic.
    Lift(Kind::Shaft,120.);
    Place();
    Lift(Kind::Gear,120.);
    assert(Ghost().Pos.X==0. && Hand.Show(S,Bench)->SnapCount==1);
    Place();
    Lift(Kind::Sprocket,120.);
    const auto AutoSeat=Hand.Show(S,Bench)->Key;
    assert(AutoSeat.Sequence && Ghost().Pos.X==-9.);
    assert(Change(A::Depth,-1).Status==Result::Preview && Ghost().Pos.X==-10.);
    assert(Hand.Confirm(S,Bench,AutoSeat).Status==Result::Rejected);
    Change(A::Depth,-1,true);
    assert(std::abs(Ghost().Pos.X+10.1)<1.e-6);
    for (int I=0;I<3;++I) Change(A::Depth);
    assert(!Hand.Show(S,Bench)->Key.Sequence && std::abs(Ghost().Pos.X+7.1)<1.e-6);
    for (int I=0;I<3;++I) Change(A::Depth,-1);
    Place();
    Lift(Kind::Pulley,120.);
    assert(Ghost().Pos.X==9.);
    Place();
    const auto Stacked=Bench.Read();
    for (int I=4;I<=6;++I)
        assert(Compare(Stacked.Installed.Parts[3],Stacked.Installed.Parts[I]).Connected());
    assert(!Compare(Stacked.Installed.Parts[4],Stacked.Installed.Parts[5]).Connected());

    // A second real shaft with 40 cm spacing. The teeth must engage even
    // when the nearest candidate is an axle instead of a gear.
    Lift(Kind::Shaft,160.);
    Place();
    Lift(Kind::Gear,160.);
    assert(Compare(Ghost(),Stacked.Installed.Parts[4]).Connected());
    assert(Compare(Ghost(),S.Installed.Parts[7]).Connected());
    Change(A::Depth,-1);
    assert(Ghost().Pos.X==-1.);
    Hand.Cancel(Bench);
}
