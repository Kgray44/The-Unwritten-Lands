#pragma once
#include "Forge.h"
#include "Copper.h"
#include "MotorCircuit.h"
#include "GuidedWinch.h"
namespace Ingenuity::Forge
{
// One player turning one handle. Rebuild only after a layout change or
// when the player selects another source. A stopped jig holds its phase.
struct Train
{
    struct Link {int A=0,B=0; double Ratio=0.,MaxNm=0.,Efficiency=1.; int Path=-1;};
    std::array<Link,MaxParts*2> Links{};
    std::array<double,MaxParts> Ratios{},Efficiency{},Rating{};
    std::array<int,MaxParts> Mount{},Order{},Parent{};
    std::array<bool,MaxParts> Supported{};
    std::array<Track,MaxRoutes> Tracks{};
    int Count=0,Used=0,Root=-1;
    bool Valid=false;
    const char* Why="Fit a hand crank";
    double J=0.,Drag=0.,Resistance=0.,Generator=0.;
    // Coefficients per local shaft speed squared, except Lamps which are
    // reflected to crank speed. An empty jack selects the built-in load.
    std::array<double,MaxParts> LoadsNm{},Lamps{},Amps{};
    std::array<bool,MaxParts> Plugged{};
    // Build once on layout or contact changes. The instrument only needs
    // the current angular speed to scale these signed branch coefficients.
    std::array<bool,MaxWires> Metered{};
    std::array<double,MaxWires> LeadAmps{};
    const char* CircuitStatus=nullptr;
    bool Tripped=false;
    MotorCircuit Motor;
    GuidedWinch Lift;
    std::array<bool,MaxParts> Output{};
    double OutputJ=0.,OutputDrag=0.,OutputResistance=0.;
    // The field host measures the run through its supports. Routed cores
    // are electrical branches only. They never become straight jig cables.
    static constexpr int MaxCores=MaxWires;
    static constexpr std::uint32_t CoreBase=0xffffffe0u;
    static bool ValidCores(const Layout& L,std::span<const Wire> Routed)
    {
        if (Routed.empty()) return true;
        if (Routed.size()>std::size_t(MaxCores) || L.Wires<0 || L.Wires>MaxWires-int(Routed.size()) ||
            L.Count<0 || L.Count>MaxParts || L.Routes<0 || L.Routes>MaxRoutes) return false;
        int Sources=0;
        for (int I=0;I<L.Count;++I)
        {
            const auto& P=L.Parts[I];
            if (P.Type>=Kind::Motor || !P.Fits() || P.Id>=L.Next || L.Index(P.Id)!=I) return false;
            if (P.Type==Kind::Generator) ++Sources;
        }
        if (Sources!=1) return false;
        for (int I=0;I<int(Routed.size());++I)
        {
            const auto& W=Routed[I];
            if (W.Id<=CoreBase || W.Id>CoreBase+MaxCores || L.Index(W.Id)>=0 ||
                W.A==W.B || W.From<0 || W.From>1 || W.To<0 || W.To>1 ||
                W.Stock>Copper::Grade::Heavy || !Copper::FiniteValue(W.CutCm) ||
                W.CutCm<.1 || W.CutCm>100000.) return false;
            const int A=L.Index(W.A),B=L.Index(W.B);
            if ((IsJoint(W.A) ? W.From!=0 || A>=0 : A<0 || !WireDetail::Accessible(L.Parts[A])) ||
                (IsJoint(W.B) ? W.To!=0 || B>=0 : B<0 || !WireDetail::Accessible(L.Parts[B]))) return false;
            if (A>=0 && B>=0 && (L.Parts[A].Post(W.From)-L.Parts[B].Post(W.To)).Norm()>W.CutCm+1.e-7) return false;
            for (int J=0;J<L.Routes;++J) if (L.Paths[J].Id==W.Id) return false;
            for (int J=0;J<L.Wires+I;++J)
            {
                const auto& Other=J<L.Wires ? L.Cables[J] : Routed[J-L.Wires];
                if (Other.Id==W.Id || (Other.Uses(W.A,W.From) && Other.Uses(W.B,W.To))) return false;
            }
        }
        return true;
    }
    bool Dynamo(const Layout& L,int I,std::span<const Wire> Routed={})
    {
        if (I<0 || I>=L.Count || L.Count>MaxParts || L.Wires<0 || L.Wires>MaxWires ||
            (!Routed.empty() && !ValidCores(L,Routed))) return false;
        const int Total=L.Wires+int(Routed.size());
        const double Speed=std::abs(Ratios[I]);
        const double Square=Speed*Speed;
        std::array<Copper::Lead,MaxWires> Cords{};
        // Each distinct crimp gets a single floating node. Pack two
        // independent nodes into the isolated sides of one Open device.
        std::array<std::uint32_t,2*MaxCores> Nodes{};
        int JointCount=0;
        auto Pin=[&](std::uint32_t Item,int Terminal,bool FieldLead)
        {
            const int K=L.Index(Item);
            if (K>=0) return 2*K+Terminal;
            if (!FieldLead || !IsJoint(Item) || Terminal!=0) return -1;
            int N=0;
            while (N<JointCount && Nodes[N]!=Item) ++N;
            if (2*L.Count+N>=2*MaxParts || N>=int(Nodes.size())) return -1;
            if (N==JointCount) Nodes[JointCount++]=Item;
            return 2*L.Count+N;
        };
        for (int N=0;N<Total;++N)
        {
            const auto& W=N<L.Wires ? L.Cables[N] : Routed[N-L.Wires];
            const int A=Pin(W.A,W.From,N>=L.Wires),B=Pin(W.B,W.To,N>=L.Wires);
            if (A<0 || B<0) return false;
            Cords[N]={A,B,N<L.Wires ? L.LengthM(W) : W.CutCm*.01,W.Stock};
            if (A/2==I || B/2==I) Plugged[I]=true;
        }
        if (!Plugged[I])
        {
            LoadsNm[I]=.85;
            Lamps[I]=.68*Square;
            Generator+=Lamps[I];
            return true;
        }
        using D=Copper::Device;
        std::array<D,MaxParts> Devices{};
        for (int K=0;K<L.Count;++K)
        {
            const auto& P=L.Parts[K];
            Devices[K]=P.Type==Kind::Generator ? D::Generator : P.Type==Kind::Lamp ? D::Lamp :
                (P.Type==Kind::Switch || P.Type==Kind::Limit) ? (P.Conducting() ? D::Closed : D::Open) : D::Other;
        }
        const int DeviceCount=L.Count+(JointCount+1)/2;
        for (int K=L.Count;K<DeviceCount;++K) Devices[K]=D::Open;
        const auto Circuit=Copper::Solve(std::span<const D>(Devices.data(),DeviceCount),
            std::span<const Copper::Lead>(Cords.data(),Total),I);
        CircuitStatus=Circuit.Why;
        if (!Circuit.Valid) return false;
        if (Circuit.Trip || Circuit.Amps*Copper::RatedRadS*Speed>Copper::LimitA)
        {
            Tripped=true;
            CircuitStatus="Overcurrent   Check wiring";
            return true;
        }
        for (int W=0;W<Total;++W) if (Circuit.Metered[W])
        {
            Metered[W]=true;
            LeadAmps[W]=Circuit.LeadAmps[W]*Speed;
        }
        Amps[I]=Circuit.Amps*Speed;
        LoadsNm[I]=Circuit.Drag/.8;
        Generator+=Circuit.Light*Square;
        for (int K=0;K<L.Count;++K) Lamps[K]+=Circuit.Lamps[K]*Square;
        return true;
    }
    bool Build(const Layout& L,int Source=-1,int WheelShaft=-1,std::span<const Wire> Routed={})
    {
        *this=Train{};
        if (L.Count<0 || L.Count>MaxParts || L.Routes<0 || L.Routes>MaxRoutes ||
            L.Wires<0 || L.Wires>MaxWires) {Why="Invalid assembly"; return false;}
        if (!Routed.empty() && (WheelShaft>=0 || !ValidCores(L,Routed)))
        { Why="Check measured field wiring"; return false; }
        for (int W=0;W<L.Wires;++W)
            if (!L.WireClear(L.Cables[W])) {Why="Check cable clearance";return false;}
        for (int W=0;W<L.Wires;++W)
        {
            const auto& Cable=L.Cables[W];
            for (const auto Id:{Cable.A,Cable.B})
            {
                const int I=L.Index(Id);
                if (I<0) {Why="Missing post";return false;}
                if (L.Parts[I].Type==Kind::Generator) Plugged[I]=true;
                if (L.Parts[I].Type!=Kind::Motor) continue;
                if (Motor.Rotor>=0 && Motor.Rotor!=I) {Why="Use one wired motor";return false;}
                Motor.Rotor=I;
            }
        }
        Mount.fill(-1);
        Parent.fill(-1);
        for (int I=0;I<L.Count;++I)
        {
            const auto& A=L.Parts[I];
            if (WheelShaft>=0 && A.Type==Kind::Crank)
            { Why="Separate the hand crank from the water drive";return false; }
            if (I==WheelShaft && A.Type==Kind::Shaft) Root=I;
            if (A.Type==Kind::Battery)
            {
                if (Motor.Cell>=0) { Why="Use one battery on this bench"; return false; }
                Motor.Cell=I;
            }
            if (A.Type==Kind::Crank && (Root<0 || I==Source)) Root=I;
            if (A.Type==Kind::Shaft) { Mount[I]=I; continue; }
            for (int K=0;K<L.Count;++K)
            {
                const auto& B=L.Parts[K];
                if (B.Type!=Kind::Shaft || !Compare(A,B).Connected()) continue;
                if (Mount[I]>=0) { Why="Conflicting axles"; return false; }
                Mount[I]=K;
                // The plate supports a dual-row bearing from its rear flange.
                if (A.Type==Kind::Bearing && A.OnStand==B.OnStand &&
                    std::abs(A.Pos.X+5.-(B.OnStand ? B.Pos.X : 0.)-40.)<=.01 && A.Axis().X>.999999)
                    Supported[K]=true;
            }
        }
        auto Add=[&](int I,int K,double Ratio,double MaxNm,double Eff,int Path=-1)
        {
            if (Count>=int(Links.size())) { Why="Too many constraints"; return false; }
            Links[Count++]={I,K,Ratio,MaxNm,Eff,Path};
            return true;
        };
        std::array<bool,MaxParts> Jam{};
        for (int I=0;I<L.Count;++I)
        {
            const auto& A=L.Parts[I];
            if (A.Type!=Kind::Bearing && A.Type!=Kind::Shaft && Mount[I]>=0)
                if (!Add(Mount[I],I,1.,125.,1.)) return false;
            if (A.Type!=Kind::Gear) continue;
            for (int K=I+1;K<L.Count;++K)
            {
                const auto& B=L.Parts[K];
                if (B.Type!=Kind::Gear) continue;
                const auto R=Compare(A,B);
                if (!R.Connected() && R.Contact.Overlap>0. && R.Radial<A.Outside()+B.Outside())
                    Jam[I]=Jam[K]=true;
                if (R.Connected())
                {
                    const double PitchM=.01*R.Radial*A.Teeth.Count/(A.Teeth.Count+B.Teeth.Count);
                    if (!Add(I,K,R.Ratio,PitchM*R.Contact.ForceN,.97)) return false;
                }
            }
        }
        for (int R=0;R<L.Routes;++R)
        {
            const auto& Path=L.Paths[R];
            auto& T=Tracks[R];
            T=L.EvaluatePath(Path);
            if (!T.Valid || !T.Engaged) continue;
            for(int K=1;K<Path.Count;++K)
                if (!Add(L.Index(Path.Wheel[0]),L.Index(Path.Wheel[K]),T.Ratio[K],
                         T.TorqueNm(),T.Efficiency,R)) return false;
        }
        if (Root<0 && Motor.Cell<0) return false;
        if (Root>=0)
        {
            Order[Used++]=Root;
            Ratios[Root]=Efficiency[Root]=1.;
            Rating[Root]=1.e9;
        }
        // Both roots use the same keyed, rated links. Meeting the other
        // root would constrain the motor to its own mechanical supply.
        if (Motor.Rotor>=0)
        {
            const int I=Motor.Rotor;
            Order[Used++]=I;
            Ratios[I]=Efficiency[I]=1.;
            Rating[I]=1.e9;
            Output[I]=true;
        }
        for(int Q=0;Q<Used;++Q)
        {
            const int I=Order[Q];
            if (Jam[I]) { Why="Intermittent teeth obstruct travel"; return false; }
            if (Mount[I]<0 || !Supported[Mount[I]])
            { Why="Needs shaft and rear bearing"; return false; }
            const auto& P=L.Parts[I];
            const double Ratio=Ratios[I],Square=Ratio*Ratio;
            (Output[I] ? OutputJ : J)+=Square*P.Moment();
            auto& Loss=Output[I] ? OutputResistance : Resistance;
            if (P.Type==Kind::Shaft)
            {
                (Output[I] ? OutputDrag : Drag)+=.18*std::abs(Ratio)/Efficiency[I];
                Loss+=.035*Square/Efficiency[I];
            }
            if (P.Type==Kind::Brake) Loss+=3.*Square/Efficiency[I];
            if (P.Type==Kind::Generator)
            {
                if (Motor.Rotor>=0 || Motor.Cell>=0)
                {
                    if (Output[I] || Motor.Gen>=0) {Why="Use one crank-driven generator";return false;}
                    Motor.Gen=I;
                }
                // A detached generator retains the built-in pilot load.
                if ((Motor.Rotor<0 && Motor.Cell<0) || !Plugged[I])
                {
                    if (!Dynamo(L,I,Routed)) { Why="Check generator wiring"; return false; }
                    Resistance+=LoadsNm[I]*Square/Efficiency[I];
                }
            }
            for(int K=0;K<Count;++K)
            {
                const auto& E=Links[K];
                if (K==Parent[I] || (E.A!=I && E.B!=I)) continue;
                const bool Direct=E.A==I;
                const int Child=Direct ? E.B : E.A;
                if (Ratios[Child]!=0.)
                {
                    Why=Output[I]!=Output[Child] ? "Separate motor and input shafts" : "Closed drive loop";
                    return false;
                }
                const double R=Direct ? E.Ratio : 1./E.Ratio;
                const double MaxNm=Direct ? E.MaxNm : E.MaxNm/std::abs(E.Ratio);
                if (!(MaxNm>0. && E.Efficiency>0. && E.Efficiency<=1. &&
                    std::abs(Ratio*R)>=.01 && std::abs(Ratio*R)<=12.))
                { Why="Drive ratio or rating invalid"; return false; }
                Order[Used++]=Child;
                Output[Child]=Output[I];
                Ratios[Child]=Ratio*R;
                Efficiency[Child]=Efficiency[I]*E.Efficiency;
                Rating[Child]=MaxNm*std::abs(Ratio)/Efficiency[I];
                Parent[Child]=K;
            }
        }
        if (!Routed.empty())
            for (int I=0;I<L.Count;++I)
                if (L.Parts[I].Type==Kind::Generator && !Ratios[I])
                { Why="Connect the field generator"; return false; }
        if (!Lift.Build(L,*this)) {Why=Lift.Note;return false;}
        OutputJ+=Lift.Inertia();
        if (Motor.Rotor>=0 || Motor.Cell>=0)
        {
            const int G=Motor.Gen;
            if ((Motor.Cell<0 && G<0) || (Motor.Rotor>=0 && OutputJ<=0.))
            {Why="Attach a generator to the input shaft";return false;}
            for (int I=0;I<L.Count;++I) if (I!=G && L.Parts[I].Type==Kind::Generator)
                for (int K=0;K<L.Wires;++K)
                    if (L.Cables[K].A==L.Parts[I].Id || L.Cables[K].B==L.Parts[I].Id)
                    {Why="Separate the second generator";return false;}
            if (!Motor.Build(L,G>=0 ? Ratios[G] : 0.,G>=0 ? Efficiency[G] : 1.,G>=0 && Plugged[G]))
            {Why="Check electrical circuit";return false;}
            for (int W=0;W<L.Wires;++W)
            {
                const int Pin=2*L.Index(L.Cables[W].A)+L.Cables[W].From;
                for (int Node:{G,Motor.Rotor,Motor.Cell}) if (Node>=0 && Motor.Island[Pin]==Motor.Island[2*Node])
                    Metered[W]=true;
            }
            CircuitStatus=Motor.Cell>=0 ? "Battery fitted" :
                std::abs(Motor.MotorA(1.,0.))>1.e-9 ? "Motor connected" : "Open motor circuit";
        }
        Why=Generator>0. ? "Crank driving light" : CircuitStatus ? CircuitStatus : "No connected generator";
        Valid=J>0. || Motor.Cell>=0;
        return Valid;
    }
};

struct Motion
{
    double Omega=0.,InputJ=0.,HeatJ=0.,LightJ=0.,OutputW=0.,Debt=0.;
    double RotorRadS=0.,WindingJ=0.,LoadJ=0.;
    using Pack=Copper::PackDC;
    // Energy belongs to an installed ID, never to an undo snapshot or a slot.
    std::uint32_t CellId=0;
    double StoredJ=0.,ExportedJ=0.;
    double HeightM=0.,LiftJ=0.,TensionN=0.;
    bool Stalled=false;
    bool Electric=false;
    bool Keeps(const Layout& L) const
    {
        if (!StoredJ) return true;
        const int At=L.Index(CellId);
        return CellId && At>=0 && L.Parts[At].Type==Kind::Battery;
    }
    void Connect(const Layout& L,const Train& T)
    {
        CellId=0;
        for (int I=0;I<L.Count;++I) if (L.Parts[I].Type==Kind::Battery) CellId=L.Parts[I].Id;
        Electric=!Trip && CellId && T.Valid && (RotorRadS!=0. ||
            T.Motor.Mode(Omega,RotorRadS,StoredJ).CellA(Omega,RotorRadS)!=0.);
    }
    std::array<double,MaxParts> LampPower{};
    bool Overcurrent=false;
    bool Turning=false,Trip=false,Braking=false,Released=false;
    std::array<double,MaxRoutes> PullN{};
    void Brake() {Braking=Turning;}
    double Kinetic(const Train& T) const {return .5*(T.J*Omega*Omega+T.OutputJ*RotorRadS*RotorRadS);}
    // Display and the in-game power log use the same paid interval.
    double LightWatts(const Train& T,int I) const
    {
        if (!T.Valid || I<0 || I>=MaxParts) return 0.;
        if (T.Motor.Rotor>=0 || T.Motor.Cell>=0) return LampPower[I];
        return T.Generator>0. ? OutputW*(T.Lamps[I]/T.Generator) : 0.;
    }
    double Balance(const Train& T) const {return InputJ-Kinetic(T)-HeatJ-LightJ-StoredJ-LiftJ-ExportedJ;}
    void Stop(const Train& T)
    {
        HeatJ+=Kinetic(T);
        Omega=RotorRadS=OutputW=Debt=0.;
        LampPower={};
        Overcurrent=false;
        Electric=Turning=Braking=Released=false;
        Stalled=false;
        TensionN=HeightM>0. ? T.Lift.Weight() : 0.;
        PullN={};
    }
    // Solve the second train's midpoint torque balance analytically at a
    // proposed crank speed. Dry friction sticks at zero. A reversal spends
    // one step at rest instead of applying friction in the wrong direction.
    double RotorEnd(const Train& T,const MotorCircuit& D,double W,double Dt,double* MovingS=nullptr) const
    {
        if (MovingS) *MovingS=Dt;
        if (D.Rotor<0) return 0.;
        double Loss=T.OutputResistance-MotorCircuit::K*(D.MotorA(0.,1.)-D.MotorA(0.,0.));
        double Applied=MotorCircuit::K*D.MotorA(W,0.);
        double Dry=T.OutputDrag;
        const auto& H=T.Lift;
        if (H.Coupled())
        {
            // Spring brake engages on loss of excitation. A pawl catches
            // a stalled lift. Opposite polarity releases it for descent.
            const bool Down=Applied*H.PerRad<0.;
            if (RotorRadS==0. && (!Applied || (Down ? HeightM<=0. : HeightM>=H.MaxM))) return 0.;
            const bool Rising=(RotorRadS ? RotorRadS : Applied)*H.PerRad>0.;
            Applied-=H.Reflected(Rising);
            if (!Down && RotorRadS==0. && Applied*H.PerRad<=0.) return 0.;
            if (!D.MotorA(W,0.)) Dry+=H.BrakeNm*std::abs(H.PerRad)/H.PitchM;
            if (!Rising) Loss+=.65; // descent governor, N m per motor rad/s
        }
        const double P=(T.OutputJ-.5*Dt*Loss)*RotorRadS+Dt*Applied;
        const double Next=std::copysign(std::max(0.,std::abs(P)-Dt*Dry),P)/(T.OutputJ+.5*Dt*Loss);
        const double End=Next*RotorRadS<0. ? 0. : Next;
        if (MovingS && End==0. && RotorRadS!=0. && H.Coupled() &&
            !D.MotorA(W,0.) && !D.MotorA(W,RotorRadS))
        {
            // Open motor, spring brake engaged. Solve the same midpoint
            // equation at exactly zero speed. The pawl holds for the rest
            // of the tick, with no further travel or lifting work.
            const double Speed=std::abs(RotorRadS);
            const double Resist=Dry-(RotorRadS>0. ? Applied : -Applied)+.5*Loss*Speed;
            if (Resist>0.) *MovingS=std::min(Dt,T.OutputJ*Speed/Resist);
        }
        return End;
    }
    // Midpoint work on a rigid train, all torques reflected to the hand
    // crank. Brake on overload before accepting a turn or emitting light.
    void Step(Layout& L,const Train& T,double Dt)
    {
        if (!T.Valid || (T.Root<0 ? T.Motor.Cell<0 : L.Parts[T.Root].Type!=Kind::Crank)) return;
        const double Torque=!Turning || T.Root<0 ? 0. : Braking ? -24.*T.J : Released ? 0. : std::max(0.,12.-1.2*Omega);
        DrivenStep(L,T,Dt,Torque);
    }
private:
    friend class WaterDrive;
    void DrivenStep(Layout& L,const Train& T,double Dt,double Torque)
    {
        if (!T.Valid || (!Turning && !Electric) || Trip || !(Dt>0.)) return;
        double Alpha=T.J>0. ? (Torque-T.Drag-T.Resistance*Omega)/(T.J+.5*Dt*T.Resistance) : 0.;
        double Final=std::max(0.,Omega+Dt*Alpha);
        const bool Bank=T.Motor.Cell>=0;
        if (Bank && (!CellId || L.Parts[T.Motor.Cell].Id!=CellId || !Copper::FiniteValue(StoredJ) ||
                     StoredJ<0. || StoredJ>Pack::CapacityJ)) { Stop(T); Trip=true; return; }
        const bool Active=T.Motor.Rotor>=0 || Bank;
        double ChangeJ=0.;
        auto Mode=[&](double W)->const MotorCircuit&
        {
            const auto& Initial=T.Motor.Mode(W,RotorRadS,StoredJ);
            if (!Bank || Initial.Rotor<0) return Initial;
            const double Mid=.5*(RotorRadS+RotorEnd(T,Initial,W,Dt));
            return T.Motor.Mode(W,Mid,StoredJ);
        };
        double RotorFinal=0.,RotorMean=0.,Reaction=0.,Amps=0.,MovingS=Dt;
        if (Active)
        {
            // Passive windings give nonnegative incremental resistance.
            // Bracket the crank speed by zero and the unloaded solution.
            // The cached affine response needs no new network solves.
            auto Residual=[&](double End)
            {
                const double W=.5*(Omega+End);
                const auto& Circuit=Mode(W);
                const double M=.5*(RotorRadS+RotorEnd(T,Circuit,W,Dt));
                return T.J*(End-Omega)+Dt*(T.Drag+T.Resistance*W+Circuit.Reaction(W,M)-Torque);
            };
            if (Residual(0.)>=0.) Final=0.;
            else if (Residual(Final)>1.e-12)
            {
                double Lo=0.,Hi=Final;
                for (int I=0;I<44;++I)
                {
                    const double Mid=.5*(Lo+Hi);
                    if (Residual(Mid)>0.) Hi=Mid; else Lo=Mid;
                }
                Final=.5*(Lo+Hi);
            }
            Alpha=(Final-Omega)/Dt;
        }
        const double Mean=.5*(Omega+Final);
        const auto& D=Mode(Mean);
        if (Active)
        {
            const double W=Mean;
            RotorFinal=RotorEnd(T,D,W,Dt,&MovingS);
            if (!(MovingS>0. && MovingS<=Dt)) {Stop(T); Trip=true; return;}
            RotorMean=.5*(RotorFinal+RotorRadS);
            Amps=D.MotorA(W,RotorMean);
            Reaction=D.Reaction(W,RotorMean);
            const double A=D.CellA(W,RotorMean),EndA=D.CellA(Final,RotorFinal);
            if (std::max(A,EndA)>Pack::ChargeA || std::min(A,EndA)<-Pack::DischargeA ||
                std::max({std::abs(Amps),std::abs(D.InputA(W,RotorMean)),
                          std::abs(D.MotorA(Final,RotorFinal)),std::abs(D.InputA(Final,RotorFinal))})>Copper::LimitA)
            { Stop(T); Trip=Overcurrent=true; return; }
            ChangeJ=std::min(Pack::CapacityJ-StoredJ,Pack::Volts*A*Dt*(A>0. ? Pack::ChargeEfficiency : 1.));
            if (ChangeJ < -StoredJ)
            {
                // Undervoltage cutoff before committing any motion. Bleed
                // the final partial quantum (<0.6 J at 120 Hz) into heat,
                // then solve the same tick with the pack disconnected.
                if (!StoredJ) { Stop(T); Trip=true; return; }
                HeatJ+=StoredJ;
                StoredJ=0.;
                DrivenStep(L,T,Dt,Torque);
                return;
            }
        }
        const double Turn=Mean*Dt;
        const auto& H=T.Lift;
        const double Destination=HeightM+H.PerRad*RotorMean*MovingS;
        const double Height=H.Coupled() ? std::clamp(Destination,0.,H.MaxM) : HeightM;
        const bool StopHit=Height!=Destination;
        const double Raise=H.Coupled() ? H.Weight()*(Height-HeightM) : 0.;
        const double DrumTurn=StopHit ? (Height-HeightM)/H.PerRad : RotorMean*MovingS;
        double PullLoad=0.;
        if (H.Coupled())
        {
            const double Force=H.Weight()+H.Kg*H.PerRad*(RotorFinal-RotorRadS)/MovingS;
            if (Force<0. || Force>H.RatingN) {Stop(T);Trip=true;return;}
            // At breakaway the shaft bearings use the same dry torque
            // budget as RotorEnd. The bed supports the remaining weight.
            const double Sense=H.PerRad>0. ? 1. : -1.;
            const double UsefulNm=Sense*MotorCircuit::K*Amps-T.OutputDrag;
            PullLoad=Height>0. ? Force :
                std::clamp(UsefulNm*H.Efficiency/std::abs(H.PerRad),0.,H.Weight());
        }
        std::array<double,MaxParts> Loads{};
        std::array<double,MaxRoutes> Utilization{};
        std::array<double,MaxRoutes> Pull{};
        double BrakeW=0.;
        for(int Q=T.Used-1;Q>0;--Q)
        {
            const int I=T.Order[Q];
            if (I==D.Rotor) continue;
            const auto& P=L.Parts[I];
            const double R=T.Ratios[I];
            const bool Axle=P.Type==Kind::Shaft;
            const double B=Axle ? .035 : P.Type==Kind::Generator ? T.LoadsNm[I] : P.Type==Kind::Brake ? 3. : 0.;
            const double Speed=T.Output[I] ? RotorMean : Mean;
            const double Accel=T.Output[I] ? (RotorFinal-RotorRadS)/MovingS : Alpha;
            const double Dry=Axle ? .18*std::abs(R) : 0.;
            Loads[I]+=P.Moment()*R*R*Accel+((T.Output[I] && Speed==0. ? 0. :
                std::copysign(Dry,Speed))+B*R*R*Speed)/T.Efficiency[I];
            if (I==D.Gen) Loads[I]+=Reaction;
            if (I==H.Drum && H.Coupled())
                Loads[I]+=PullLoad*H.PerRad*(Speed*H.PerRad>=0. ? 1./H.Efficiency : H.Efficiency);
            if (P.Type==Kind::Brake && T.Output[I]) BrakeW+=B*R*R*Speed*Speed;
            const auto& Edge=T.Links[T.Parent[I]];
            const double Share=std::abs(Loads[I])/T.Rating[I];
            // One traction budget per loop, shared by all driven branches.
            if (Share>1. || (Edge.Path>=0 && (Utilization[Edge.Path]+=Share)>1.))
            { Stop(T); Trip=true; return; }
            if (Edge.Path>=0)
            {
                const auto& Track=T.Tracks[Edge.Path];
                const int Driver=L.Index(L.Paths[Edge.Path].Wheel[0]);
                if (Driver>=0)
                    Pull[Edge.Path]+=std::copysign(Share*Track.ForceN,
                        Loads[I]*T.Ratios[Driver]*(Driver==I ? -1. : 1.));
            }
            Loads[Edge.A==I ? Edge.B : Edge.A]+=Loads[I];
        }
        if (Turning && Final==0. && !Braking && !Released) { Stop(T); Trip=true; return; }
        PullN=Pull;
        const double Work=std::max(0.,Torque*Turn);
        double Useful=T.Generator*Mean*Turn;
        const double Prior=Kinetic(T);
        if (Active)
        {
            if (D.Gen>=0) LampPower[D.Gen]=T.Generator*Mean*Mean;
            for (int I=0;I<L.Count;++I) if (L.Parts[I].Type==Kind::Lamp)
            {
                const double A=D.Current(D.Device[I],Mean,RotorMean);
                LampPower[I]=Copper::LampOhm*A*A;
                Useful+=LampPower[I]*Dt;
            }
            // End buffers absorb the last substep's excess rotation. Clamp
            // displayed turn and credit only the height actually reached.
            if (StopHit) RotorFinal=0.;
            const double Next=.5*(T.J*Final*Final+T.OutputJ*RotorFinal*RotorFinal);
            const double Loss=Prior+Work-Next-Useful-ChangeJ-Raise;
            const double Winding=MotorCircuit::Ohms*Amps*Amps*Dt;
            if (!Copper::FiniteValue(Loss) || Loss+1.e-8<Winding+BrakeW*MovingS)
            { Stop(T); Trip=true; return; }
            WindingJ+=Winding;
            LoadJ+=BrakeW*MovingS;
        }
        RotorRadS=RotorFinal;
        HeightM=Height;
        LiftJ=HeightM>0. ? LiftJ+Raise : 0.;
        TensionN=H.Coupled() && Height>0. && !RotorFinal && !Amps ? H.Weight() : PullLoad;
        Stalled=H.Coupled() && !RotorRadS && Amps*H.PerRad>0. && HeightM<H.MaxM;
        Omega=Final;
        InputJ+=Work;
        OutputW=Useful/Dt;
        LightJ+=Useful;
        HeatJ+=Work-Useful+Prior-Kinetic(T)-ChangeJ-Raise;
        StoredJ+=ChangeJ;
        for (int Q=0;Q<T.Used;++Q)
        {
            const int I=T.Order[Q];
            auto& P=L.Parts[I];
            P.Spin=std::remainder(P.Spin+(T.Output[I] ? DrumTurn : Turn)*T.Ratios[I],Tau);
        }
        if (Bank)
        {
            if (Final==0.) Turning=Braking=Released=false;
            Electric=RotorFinal!=0. || ChangeJ!=0.;
        }
        else if (Final==0. && RotorFinal==0.) Stop(T);
    }
public:
    template<class AfterStep>
    bool Advance(Layout& L,const Train& T,double Seconds,AfterStep Completed)
    {
        if (!(Seconds>=0. && Seconds<=3600.-Debt)) return false;
        if ((!Turning && !Electric) || !T.Valid || Trip) return true;
        Debt+=Seconds;
        constexpr double Dt=1./120.;
        for (int N=0; N<32 && Debt>=Dt-1.e-12; ++N)
        {
            Debt=std::max(0.,Debt-Dt);
            Step(L,T,Dt);
            Completed(Dt);
        }
        if (!Turning && !Electric) Debt=0.;
        return true;
    }
    bool Advance(Layout& L,const Train& T,double Seconds)
    {
        return Advance(L,T,Seconds,[](double){});
    }
};
}
