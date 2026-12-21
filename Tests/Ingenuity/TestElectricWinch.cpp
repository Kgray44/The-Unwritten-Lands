#include "WorkshopDrive.h"
#include "MachineRecord.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace Ingenuity::Forge;
using namespace Ingenuity::Forge::Spatial;
namespace MR=Ingenuity::Forge::MachineRecord;
#define LIFT(X) do { if (!(X)) {std::fprintf(stderr,"Lift %d %s\n",__LINE__,#X);std::exit(1);} } while(false)

struct Trial
{
    std::unique_ptr<Workbench> Bench=std::make_unique<Workbench>();
    Grant AccessKey{57,203,Access::Edit};
    Id Run=0,Drum=0,Load=0,Limit=0,Motor=0,Pack=0;
    Id Feed=0,Live=0,Return=0;
    double Peak=0.,Error=0.,PeakA=0.,Top=0.;
    double StartAvailable=0.,UpW=0.,DownW=0.;
    int Frequency=60;
    const Layout& Parts() const {return Bench->C.Built;}
    const Motion& Power() const {return Bench->C.Power;}
    const Train& T() const {return Bench->C.Network;}
    void Act(Operation Op,Id Item=0)
    {
        auto R=Bench->Act(AccessKey,Bench->View.Seen,Op,Item);
        if (R.Status!=Result::Committed) std::fprintf(stderr,"Operation %d id %u: %s\n",int(Op),Item,R.Detail);
        LIFT(R.Status==Result::Committed);
    }
    Id Fit(Request Q)
    {
        auto Offer=Bench->Preview(AccessKey,Bench->View.Seen,Q);
        if (Offer.State.Status!=Result::Preview) std::fprintf(stderr,"part %d wire %d: %s\n",Parts().Count,Parts().Wires,Offer.State.Detail);
        LIFT(Offer.State.Status==Result::Preview);
        LIFT(Bench->Submit(AccessKey,Offer.Key).Status==Result::Committed);
        LIFT(Bench->Submit(AccessKey,Offer.Key).Status==Result::Rejected);
        return Offer.Item;
    }
    void Time(int Frames)
    {
        for (int I=0;I<Frames;++I)
        {
            const double Heat=Power().HeatJ;
            Bench->Advance(AccessKey,1./Frequency);
            const auto& M=Power();
            const auto& H=T().Lift;
            LIFT(!M.Trip && T().Valid && M.HeatJ>=Heat-1.e-8 && M.StoredJ>=0.);
            LIFT(M.HeightM>=0. && M.HeightM<=H.MaxM && M.TensionN>=0. && M.TensionN<=H.RatingN);
            LIFT(std::abs(M.LiftJ-H.Weight()*M.HeightM)<1.e-7);
            Error=std::max(Error,std::abs(M.Balance(T())));
            LIFT(Error<1.e-6);
            Peak=std::max(Peak,std::abs(H.PerRad*M.RotorRadS));
            const auto A=Bench->View.Inspect(Motor).Measures.MotorA;
            if (A) PeakA=std::max(PeakA,std::abs(*A));
            if (Drum && H.Coupled())
            {
                const auto V=Bench->View.Inspect(Drum).Measures;
                LIFT(V.StartNm && V.DrumRatio && V.LineW);
                LIFT(*V.DrumRatio==T().Ratios[Parts().Index(Drum)]);
                LIFT(std::abs(*V.LineW-M.TensionN*H.PerRad*M.RotorRadS)<1.e-8);
                UpW=std::max(UpW,*V.LineW);
                DownW=std::min(DownW,*V.LineW);
                if (V.DriveNm)
                {
                    StartAvailable=std::max(StartAvailable,*V.DriveNm);
                    if (*V.LineW<0.) LIFT(*V.DriveNm<0.);
                }
            }
        }
    }
    void Toggle(Id Button) {Act(Operation::Switch,Button);Time(Frequency);}
    void RoundTrip()
    {
        const auto Before=Bench->View.Seen;
        const auto Energy=Power();
        const int D=Parts().Index(Drum),L=Parts().Index(Limit);
        const double Spin=Parts().Parts[D].Spin;
        const bool Pressed=Parts().Parts[L].Pressed;
        MR::Buffer Data,Pattern;
        const MR::Key Key{6,9,AccessKey.Installation,AccessKey.Binding+100};
        LIFT(MR::Capture(*Bench,AccessKey,Key,Data) && Data.Data[4]==2);
        LIFT(MR::Blueprint(*Bench,AccessKey,Pattern));
        Grant Renew=AccessKey;
        ++Renew.Binding;
        auto Fresh=std::make_unique<Workbench>();
        Fresh->Refresh(Renew);
        int Calls=0;
        bool Spent=false;
        auto Claim=[&](const MR::Key& Host,MR::Bytes File)
        {
            ++Calls;
            if (Spent || Host!=Key ||
                !std::equal(File.begin(),File.end(),Data.View().begin(),Data.View().end())) return false;
            Spent=true;
            return true;
        };
        // Recompute the checksum so these refusals prove physical checks.
        auto Refuse=[&](auto Edit)
        {
            MR::Detail::State S;
            MR::Detail::Fields Decode{Data.View(),nullptr};
            LIFT(Decode.Transfer(S,MR::Detail::Form::Installed));
            Edit(S);
            MR::Buffer Bad;
            MR::Detail::Fields Encode{{},&Bad};
            LIFT(Encode.Transfer(S,MR::Detail::Form::Installed));
            LIFT(!MR::Restore(*Fresh,Renew,Key,Bad.View(),Claim));
            LIFT(!Calls && !Fresh->C.Built.Count && !Fresh->C.Power.StoredJ);
        };
        Refuse([&](auto& S){S.Parts.Parts[L].Pressed=!Pressed;});
        Refuse([](auto& S){S.Ledger.HeightM+=.01;});
        Refuse([](auto& S){S.Ledger.LiftJ+=1.;S.Ledger.InputJ+=1.;});
        if (Pressed) Refuse([&](auto& S){S.Parts.Parts[S.Parts.Index(Load)].PayloadKg=2.;});
        // Model one owner performing the registered consume and swap under
        // exclusion. No source or history can supply a second raised load.
        LIFT(MR::Restore(*Fresh,Renew,Key,Data.View(),Claim) && Spent && Calls==1);
        Bench=std::move(Fresh);
        AccessKey=Renew;
        LIFT(Bench->View.Seen.Binding!=Before.Binding && Bench->View.Seen.Revision==Before.Revision);
        LIFT(Bench->Act(AccessKey,Before,Operation::Switch,Run).Status==Result::Rejected);
        LIFT(Parts().Index(Drum)==D && Parts().Parts[D].Spin==Spin && Parts().Index(Limit)==L);
        LIFT(Parts().Parts[L].Pressed==Pressed && Power().CellId==Pack && !Bench->C.Past && !Bench->C.Future);
        LIFT(Power().HeightM==Energy.HeightM && Power().LiftJ==Energy.LiftJ && Power().StoredJ==Energy.StoredJ);
        LIFT(Power().TensionN==(Pressed ? T().Lift.Weight() : 0.) && std::abs(Power().Balance(T()))<1.e-6);
        auto Duplicate=std::make_unique<Workbench>();
        Duplicate->Refresh(Renew);
        LIFT(!MR::Restore(*Duplicate,Renew,Key,Data.View(),Claim) && Calls==2 && !Duplicate->C.Built.Count);
        const Grant Spare{58,800,Access::Edit};
        Duplicate->Refresh(Spare);
        LIFT(MR::Construct(*Duplicate,Spare,200,Pattern.View()));
        const auto& Copy=Duplicate->C;
        LIFT(!Copy.Power.HeightM && !Copy.Power.LiftJ && !Copy.Power.StoredJ && !Copy.Power.InputJ);
        LIFT(!Copy.Built.Parts[L].Pressed && Copy.Power.CellId>=200 && Copy.Power.CellId!=Pack);
        LIFT(Copy.Network.Lift.Coupled()==T().Lift.Coupled());
        std::printf("machine record bytes=%zu binding=%llu height=%.7f spin=%.7f battery=%.7f lift=%.7f pressed=%d\n",
            Data.Size,static_cast<unsigned long long>(Renew.Binding),Power().HeightM,Spin,Power().StoredJ,Power().LiftJ,int(Pressed));
    }
    void RunCase(int Hz,bool Reduction,double Barrel,double Kg,bool Stall,bool Bypass=false,bool Dual=false)
    {
        Frequency=Hz;
        Bench->Refresh(AccessKey);
        Act(Operation::Starter);
        const Id Gen=Parts().Parts[7].Id;
        auto Add=[&](Kind K,double X,double Y,double Z,int Teeth=20,double Spin=0.)
        {
            Part P=Make(K,Teeth);
            P.Pos={X,Y,Z}; P.Spin=Spin;
            if (K==Kind::Drum) P.BarrelCm=Barrel;
            if (K==Kind::Load) P.PayloadKg=Kg;
            P.Size();
            return Fit(Placement{P});
        };
        const Id Charge=Add(Kind::Switch,33.,25.,232.);
        Pack=Add(Kind::Battery,33.,65.,198.);
        Run=Add(Kind::Switch,33.,112.,215.);
        Fit(Wire{0,Gen,Charge,0,0});
        Fit(Wire{0,Charge,Pack,1,0});
        Fit(Wire{0,Pack,Gen,1,1});
        LIFT(!Power().StoredJ);
        Toggle(Charge);
        Act(Operation::Crank);
        Time((Dual ? 75 : 60)*Hz);
        Toggle(Charge);
        Act(Operation::Crank);
        Time(2*Hz);
        const double Stored=Power().StoredJ,Input=Power().InputJ;
        LIFT(Stored>120. && !Power().Turning && !Power().Electric);
        auto Axle=[&](double Y)
        {
            Add(Kind::Bearing,35.,Y,142.);
            Add(Kind::Shaft,0.,Y,142.);
        };
        Axle(195.);
        Motor=Add(Kind::Motor,-27.,195.,142.);
        const double Centre=Reduction ? 135. : 195.;
        if (Reduction)
        {
            Axle(Centre);
            Add(Kind::Gear,26.,195.,142.);
            Add(Kind::Gear,26.,Centre,142.,40,Tau/80.);
        }
        Drum=Add(Kind::Drum,-15.,Centre,142.);
        const double Guide=Centre+(Reduction ? -Barrel : Barrel);
        Load=Add(Kind::Load,-15.,Guide,35.);
        Fit(Wire{0,Pack,Run,0,0});
        if (Reduction)
        {
            Limit=Add(Kind::Limit,33.,Guide,85.);
            Feed=Fit(Wire{0,Run,Limit,1,0});
            Live=Fit(Wire{0,Limit,Motor,1,0});
        }
        else Fit(Wire{0,Run,Motor,1,0});
        Id Bed=0,V=0,D=0,R=0;
        if (Dual)
        {
            Bed=Add(Kind::Limit,33.,Guide+22.,35.);
            const auto& Lower=Parts().Parts[Parts().Index(Bed)];
            LIFT(Lower.BedRoller() && Lower.Pressed && !Lower.Conducting() && T().Lift.Bed==Parts().Index(Bed));
            LIFT(Lower.Post(0).Y>Lower.Post(1).Y);
            Part Spare=Make(Kind::Limit);
            Spare.Pos=Lower.Pos;
            const auto Original=Bench->View.Seen;
            LIFT(Bench->Preview(AccessKey,Original,Placement{Spare}).State.Status==Result::Rejected);
            LIFT(Bench->View.Seen==Original);
            V=Add(Kind::Switch,33.,145.,215.);
            D=Add(Kind::Switch,33.,165.,245.);
            R=Add(Kind::Switch,33.,205.,215.);
            Fit(Wire{0,Motor,V,1,1});
            Fit(Wire{0,V,Pack,0,1});
            Fit(Wire{0,Pack,D,0,0});
            Fit(Wire{0,D,Bed,1,0});
            Fit(Wire{0,Bed,Motor,1,1});
            Fit(Wire{0,Motor,R,0,1});
            Fit(Wire{0,R,Pack,0,1});
            LIFT(Parts().Wires==13 && !Power().Electric);
        }
        else Return=Fit(Wire{0,Motor,Pack,1,1});
        if (Bypass)
        {
            Act(Operation::Remove,Feed);
            Act(Operation::Remove,Live);
            Fit(Wire{0,Run,Motor,1,0});
        }
        const auto H=T().Lift;
        const bool Resume=Hz==60 && Reduction && Barrel==5. && Kg==4. && !Bypass;
        if (Resume) RoundTrip();
        LIFT(T().Valid && H.Coupled() && H.PerRad>0. && std::abs(H.RollerM-(Reduction ? .38 : 0.))<1.e-8);
        LIFT(T().Ratios[Parts().Index(Drum)]==(Reduction ? -.5 : 1.));
        LIFT(Power().StoredJ==Stored && !Power().HeightM);
        const double StartNm=H.Reflected(true)+T().OutputDrag;
        const auto Rest=Bench->View.Inspect(Drum).Measures;
        LIFT(Rest.StartNm && std::abs(*Rest.StartNm-StartNm)<1.e-9);
        LIFT(!Rest.DriveNm && Rest.LineW && *Rest.LineW==0.);
        if (Dual) Toggle(V);
        Toggle(Run);
        Time(Hz);
        LIFT(Power().InputJ==Input && Power().StoredJ<Stored && Power().WindingJ>0.);
        const auto Check=[&](){return Limit && Parts().Parts[Parts().Index(Limit)].Pressed;};
        LIFT(StartAvailable>0. && (Stall ? StartAvailable<StartNm : StartAvailable>StartNm));
        if (Stall)
        {
            LIFT(Power().Stalled && !Power().HeightM && !Power().RotorRadS && !Power().LiftJ);
            LIFT(Power().TensionN>0. && Power().TensionN<H.Weight() && !Check());
            LIFT(!UpW && !DownW);
            Toggle(Run);
        }
        else
        {
            LIFT(Power().HeightM>0.);
            LIFT(UpW>0.);
            for (int I=0;I<Hz*20 && !Check();++I) Time(1);
            LIFT(Check());
            if (Bypass)
            {
                Time(Hz);
                LIFT(Power().HeightM>H.RollerM+.03 && Power().Electric);
                Toggle(Run);
            }
            else
            {
                Time(2*Hz);
                LIFT(!Power().RotorRadS && !Power().Electric && Power().HeightM>=H.RollerM);
                Toggle(Run);
            }
            Top=Power().HeightM;
            const double Held=Power().StoredJ;
            Time(Hz);
            LIFT(Power().HeightM==Top && Power().StoredJ==Held && !Power().RotorRadS);
            const auto Seen=Bench->View.Seen;
            LIFT(Bench->Act(AccessKey,Seen,Operation::Remove,Drum).Status==Result::Rejected);
            LIFT(Bench->Act(AccessKey,Seen,Operation::Undo).Status==Result::Rejected);
            LIFT(Bench->View.Seen==Seen && Power().StoredJ==Held);
            if (Dual)
            {
                const auto Low=[&](){return Parts().Parts[Parts().Index(Bed)].Pressed;};
                LIFT(Check() && !Low());
                Toggle(V); // open both up contacts before selecting down
                if (Resume) RoundTrip();
                Toggle(R);
                Act(Operation::Switch,D);
                int N=0;
                while (N<22*Hz && !Low()) {Time(1);++N;}
                LIFT(N<22*Hz && Low() && !Check() && !Power().HeightM && !Power().RotorRadS);
                const double Saved=Power().StoredJ,Heat=Power().HeatJ;
                LIFT(Saved>0. && Saved<Held && DownW<0. && !Power().Electric);
                Time(22*Hz);
                LIFT(Power().StoredJ==Saved && Power().HeatJ==Heat && !Power().Electric && Low());
                Toggle(D);
                Toggle(R);
                if (Resume) RoundTrip();
                LIFT(Low() && Power().StoredJ==Saved && Parts().Wires==13);
                Toggle(V);
                Toggle(Run);
                // The upward circuit must lift immediately even while the lower
                // switch still has travel left. It resets after 6 mm of rise.
                LIFT(Power().HeightM>0. && Power().RotorRadS>0. && Power().StoredJ<Saved);
                LIFT(Low()==(Power().HeightM<=.006));
                for (int I=0;I<Hz && Low();++I)
                {
                    Time(1);
                    LIFT(Low()==(Power().HeightM<=.006));
                }
                LIFT(!Low() && Power().HeightM>.006);
                for (int I=0;I<22*Hz && !Check();++I) Time(1);
                LIFT(Check() && Power().HeightM>.37);
                // The contact opens at the crossing. The unpowered rotor
                // can coast for more than one solver step before sleeping.
                const double Again=Power().StoredJ;
                Time(Hz);
                LIFT(Again>0. && Power().StoredJ==Again && !Power().Electric &&
                     !Power().RotorRadS && Check() && Power().HeightM>=H.RollerM);
                Toggle(Run);
                Toggle(V);
                std::printf("two stops hz=%d upperJ=%.8f bedJ=%.8f idle22J=0 secondTopJ=%.8f residual=%.9g\n",
                    Hz,Held,Saved,Again,Error);
                // A physical roller with a jumper across it still opens, but
                // must NOT switch off an unrelated conducting path.
                if (Hz==60)
                {
                    const auto BypassWire=Fit(Wire{0,D,Motor,1,1});
                    Toggle(R);
                    Toggle(D);
                    for (int I=0;I<22*Hz && !Low();++I) Time(1);
                    const double AtBed=Power().StoredJ;
                    LIFT(Low() && !Power().HeightM && Power().Electric && AtBed>0.);
                    Time(Hz/4);
                    LIFT(Power().StoredJ<AtBed);
                    Toggle(D);
                    Toggle(R);
                    Act(Operation::Remove,BypassWire);
                }
            }
            else if (!Bypass)
            {
                if (Resume) RoundTrip();
                Act(Operation::Remove,Feed);
                Act(Operation::Remove,Live);
                Act(Operation::Remove,Return);
                if (Resume) RoundTrip();
                Fit(Wire{0,Run,Motor,1,1});
                Fit(Wire{0,Motor,Pack,0,1});
                LIFT(Power().StoredJ==Held && Power().HeightM==Top && Check());
                Act(Operation::Switch,Run);
                int Frames=0;
                while (Frames<22*Hz && Power().HeightM>0.)
                {
                    Time(1);
                    ++Frames;
                }
                LIFT(!Power().HeightM && !Check() && Power().StoredJ<Held);
                LIFT(DownW<0.);
                const double BedJ=Power().StoredJ;
                const double Heat=Power().HeatJ;
                const bool Late=Barrel==5. && Kg==4.;
                if (Late)
                {
                    // The usual 24 Hz UI route leaves reverse engaged for
                    // 22 seconds. The stationary motor can still draw power.
                    LIFT(Frames<22*Hz && Power().RotorRadS==0.);
                    Time(22*Hz-Frames);
                    LIFT(!Power().LiftJ && !Power().HeightM && !Power().RotorRadS);
                    LIFT(Power().StoredJ<=BedJ && Power().InputJ==Input);
                    LIFT(std::abs((Power().HeatJ-Heat)-(BedJ-Power().StoredJ))<1.e-6);
                }
                const double AtOpen=Power().StoredJ;
                Toggle(Run);
                LIFT(!Power().RotorRadS && std::abs(Power().LiftJ)<1.e-7);
                std::printf("bed hz=%d charge=%.8f held=%.8f upJ=%.8f liftJ=%.8f bedS=%.8f bedJ=%.8f downJ=%.8f openS=%.8f openJ=%.8f idleHeatJ=%.8f isolatedJ=%.8f\n",
                    Hz,Stored,Held,Stored-Held,H.Weight()*Top,double(Frames)/Hz,BedJ,Held-BedJ,
                    Late ? 22. : double(Frames)/Hz,AtOpen,BedJ-AtOpen,Power().StoredJ);
                if (Resume) RoundTrip();
            }
        }
        std::printf("drum estimate=%.6f required=%.6f Nm up=%.6f down=%.6f W\n",
            StartAvailable,StartNm,UpW,DownW);
        std::printf("lift %d Hz reduction=%d R=%.0f cm mass=%.0f kg start=%.6f Nm stalled=%d bypass=%d peak=%.6f m/s %.6f A top=%.6f m debit=%.6f J balance=%.3g J\n",
            Hz,int(Reduction),Barrel,Kg,StartNm,int(Stall),int(Bypass),Peak,PeakA,Top,Stored-Power().StoredJ,Error);
    }
};
int main()
{
    std::make_unique<Trial>()->RunCase(60,false,5.,4.,true);
    std::make_unique<Trial>()->RunCase(60,true,8.,4.,true);
    std::make_unique<Trial>()->RunCase(60,true,8.,2.,false);
    double First=-1.;
    for (int Hz:{30,60,120})
    {
        std::make_unique<Trial>()->RunCase(Hz,true,5.,4.,false,false,true);
        auto Case=std::make_unique<Trial>();
        Case->RunCase(Hz,true,5.,4.,false);
        if (First<0.) First=Case->Top;
        LIFT(std::abs(First-Case->Top)<.003);
    }
    std::make_unique<Trial>()->RunCase(60,true,5.,4.,false,true);
}
