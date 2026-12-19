#pragma once
#include "Forge.h"
#include "Copper.h"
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
    bool Dynamo(const Layout& L,int I)
    {
        const double Speed=std::abs(Ratios[I]);
        const double Square=Speed*Speed;
        std::array<Copper::Lead,MaxWires> Cords{};
        for (int N=0;N<L.Wires;++N)
        {
            const auto& W=L.Cables[N];
            const int A=L.Index(W.A),B=L.Index(W.B);
            if (A<0 || B<0) return false;
            Cords[N]={A*2+W.From,B*2+W.To,L.LengthM(W)};
            if (A==I || B==I) Plugged[I]=true;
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
                P.Type==Kind::Switch ? (P.Closed ? D::Closed : D::Open) : D::Other;
        }
        const auto Circuit=Copper::Solve(std::span<const D>(Devices.data(),L.Count),
            std::span<const Copper::Lead>(Cords.data(),L.Wires),I);
        CircuitStatus=Circuit.Why;
        if (!Circuit.Valid) return false;
        if (Circuit.Trip || Circuit.Amps*Copper::RatedRadS*Speed>Copper::LimitA)
        {
            Tripped=true;
            CircuitStatus="Overcurrent   Check wiring";
            return true;
        }
        for (int W=0;W<L.Wires;++W) if (Circuit.Metered[W])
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
    bool Build(const Layout& L,int Source=-1)
    {
        *this=Train{};
        if (L.Count<0 || L.Count>MaxParts || L.Routes<0 || L.Routes>MaxRoutes ||
            L.Wires<0 || L.Wires>MaxWires) {Why="Invalid assembly"; return false;}
        for (int W=0;W<L.Wires;++W)
            if (!L.WireClear(L.Cables[W])) {Why="Check cable clearance";return false;}
        Mount.fill(-1);
        Parent.fill(-1);
        for (int I=0;I<L.Count;++I)
        {
            const auto& A=L.Parts[I];
            if (A.Type==Kind::Crank && (Root<0 || I==Source)) Root=I;
            if (A.Type==Kind::Shaft) { Mount[I]=I; continue; }
            for (int K=0;K<L.Count;++K)
            {
                const auto& B=L.Parts[K];
                if (B.Type!=Kind::Shaft || !Compare(A,B).Connected()) continue;
                if (Mount[I]>=0) { Why="Conflicting axles"; return false; }
                Mount[I]=K;
                // The plate supports a dual-row bearing from its rear flange.
                if (A.Type==Kind::Bearing && std::abs(A.Pos.X+5.-40.)<=.01 && A.Axis().X>.999999)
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
        if (Root<0) return false;
        Order[Used++]=Root;
        Ratios[Root]=Efficiency[Root]=1.;
        Rating[Root]=1.e9;
        // Walk only the driven island. A second path is a redundant or
        // conflicting hard constraint. Hold that drive at rest.
        for(int Q=0;Q<Used;++Q)
        {
            const int I=Order[Q];
            if (Jam[I]) { Why="Intermittent teeth obstruct travel"; return false; }
            if (Mount[I]<0 || !Supported[Mount[I]])
            { Why="Needs shaft and rear bearing"; return false; }
            const auto& P=L.Parts[I];
            const double Ratio=Ratios[I],Square=Ratio*Ratio;
            J+=Square*P.Moment();
            if (P.Type==Kind::Shaft)
            {
                Drag+=.18*std::abs(Ratio)/Efficiency[I];
                Resistance+=.035*Square/Efficiency[I];
            }
            if (P.Type==Kind::Brake) Resistance+=3.*Square/Efficiency[I];
            if (P.Type==Kind::Generator)
            {
                if (!Dynamo(L,I)) { Why="Check generator wiring"; return false; }
                Resistance+=LoadsNm[I]*Square/Efficiency[I];
            }
            for(int K=0;K<Count;++K)
            {
                const auto& E=Links[K];
                if (K==Parent[I] || (E.A!=I && E.B!=I)) continue;
                const bool Direct=E.A==I;
                const int Child=Direct ? E.B : E.A;
                if (Ratios[Child]!=0.) { Why="Closed drive loop"; return false; }
                const double R=Direct ? E.Ratio : 1./E.Ratio;
                const double MaxNm=Direct ? E.MaxNm : E.MaxNm/std::abs(E.Ratio);
                if (!(MaxNm>0. && E.Efficiency>0. && E.Efficiency<=1. &&
                    std::abs(Ratio*R)>=.01 && std::abs(Ratio*R)<=12.))
                { Why="Drive ratio or rating invalid"; return false; }
                Order[Used++]=Child;
                Ratios[Child]=Ratio*R;
                Efficiency[Child]=Efficiency[I]*E.Efficiency;
                Rating[Child]=MaxNm*std::abs(Ratio)/Efficiency[I];
                Parent[Child]=K;
            }
        }
        Why=Generator>0. ? "Crank driving light" : CircuitStatus ? CircuitStatus : "No connected generator";
        Valid=J>0.;
        return Valid;
    }
};

struct Motion
{
    double Omega=0.,InputJ=0.,HeatJ=0.,LightJ=0.,OutputW=0.,Debt=0.;
    bool Turning=false,Trip=false,Braking=false,Released=false;
    std::array<double,MaxRoutes> PullN{};
    void Brake() {Braking=Turning;}
    double Kinetic(const Train& T) const {return .5*T.J*Omega*Omega;}
    double Balance(const Train& T) const {return InputJ-Kinetic(T)-HeatJ-LightJ;}
    void Stop(const Train& T)
    {
        HeatJ+=Kinetic(T);
        Omega=OutputW=Debt=0.;
        Turning=Braking=Released=false;
        PullN={};
    }
    // Midpoint work on a rigid train, all torques reflected to the hand
    // crank. Brake on overload before accepting a turn or emitting light.
    void Step(Layout& L,const Train& T,double Dt)
    {
        if (!T.Valid || !Turning || Trip) return;
        const double Torque=Braking ? -24.*T.J : Released ? 0. : std::max(0.,12.-1.2*Omega);
        const double Alpha=(Torque-T.Drag-T.Resistance*Omega)/(T.J+.5*Dt*T.Resistance);
        const double Final=std::max(0.,Omega+Dt*Alpha);
        const double Mean=.5*(Omega+Final);
        const double Turn=Mean*Dt;
        std::array<double,MaxParts> Loads{};
        std::array<double,MaxRoutes> Utilization{};
        std::array<double,MaxRoutes> Pull{};
        for(int Q=T.Used-1;Q>0;--Q)
        {
            const int I=T.Order[Q];
            const auto& P=L.Parts[I];
            const double R=T.Ratios[I];
            const bool Axle=P.Type==Kind::Shaft;
            const double B=Axle ? .035 : P.Type==Kind::Generator ? T.LoadsNm[I] : P.Type==Kind::Brake ? 3. : 0.;
            Loads[I]+=P.Moment()*R*R*Alpha+((Axle ? .18*std::abs(R) : 0.)+B*R*R*Mean)/T.Efficiency[I];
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
        if (Final==0. && !Braking && !Released) { Stop(T); Trip=true; return; }
        PullN=Pull;
        const double Work=std::max(0.,Torque*Turn),Useful=T.Generator*Mean*Turn;
        const double Prior=Kinetic(T);
        Omega=Final;
        InputJ+=Work;
        OutputW=Useful/Dt;
        LightJ+=Useful;
        HeatJ+=Work-Useful+Prior-Kinetic(T);
        for (int Q=0;Q<T.Used;++Q)
        {
            const int I=T.Order[Q];
            auto& P=L.Parts[I];
            P.Spin=std::remainder(P.Spin+Turn*T.Ratios[I],Tau);
        }
        if (Final==0.) Stop(T);
    }
    template<class AfterStep>
    bool Advance(Layout& L,const Train& T,double Seconds,AfterStep Completed)
    {
        if (!(Seconds>=0. && Seconds<=3600.-Debt)) return false;
        if (!Turning || !T.Valid || Trip) return true;
        Debt+=Seconds;
        constexpr double Dt=1./120.;
        for (int N=0; N<32 && Debt>=Dt-1.e-12; ++N)
        {
            Debt=std::max(0.,Debt-Dt);
            Step(L,T,Dt);
            Completed(Dt);
        }
        return true;
    }
    bool Advance(Layout& L,const Train& T,double Seconds)
    {
        return Advance(L,T,Seconds,[](double){});
    }
};
}
