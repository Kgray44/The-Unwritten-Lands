#pragma once
#include <algorithm>
#include <cmath>

// Wren hair guides. Displacements and lengths are in head-local cm.
// Velocities of moving attachment points are measured in world cm/s.
// The hairline follows its moving roots. The exposed surface, including
// the top row, is free to flex around those roots.
namespace ExplorerLocks
{
struct Vec
{
    double X=0., Y=0., Z=0.;
    Vec operator+(Vec B) const { return {X+B.X,Y+B.Y,Z+B.Z}; }
    Vec operator-(Vec B) const { return {X-B.X,Y-B.Y,Z-B.Z}; }
    Vec operator*(double K) const { return {X*K,Y*K,Z*K}; }
    double Dot(Vec B) const { return X*B.X+Y*B.Y+Z*B.Z; }
    double Squared() const { return Dot(*this); }
    bool Finite() const { return std::isfinite(X)&&std::isfinite(Y)&&std::isfinite(Z); }
    Vec Limit(double Cap) const
    {
        const double Q=Squared();
        return Q>Cap*Cap ? *this*(Cap/std::sqrt(Q)) : *this;
    }
};

struct Pose
{
    Vec Origin, Front{1.,0.,0.}, Right{0.,1.,0.}, Up{0.,0.,1.};
    Vec Offset(Vec P) const { return Front*P.X+Right*P.Y+Up*P.Z; }
    Vec Local(Vec V) const { return {V.Dot(Front),V.Dot(Right),V.Dot(Up)}; }
    bool Valid() const
    {
        return Origin.Finite() && Front.Finite() && Right.Finite() && Up.Finite() &&
               std::abs(Front.Squared()-1.)<.001 && std::abs(Right.Squared()-1.)<.001 &&
               std::abs(Up.Squared()-1.)<.001;
    }
};

// Preserve the actual elapsed time through the first-person camera.
// Only the local hidden head can tick more slowly. On a return to the
// exterior view consume the fractional remainder on the very first tick.
struct Cadence
{
    double Held=0.;
    double Consume(double Delta,bool Hidden)
    {
        Held+=Delta;
        if (Hidden && Held<1./30.-1.e-6) return 0.;
        const double Dt=Held;
        Held=0.;
        return Dt;
    }
};

struct Rig
{
    // One texture row for each ring. The inner and outer rows share the
    // same angular spacing so rain can gather neighboring layers together.
    static constexpr int Width=24, Rings=7, Layer=Width*Rings, Count=2*Layer;
    struct Anchor
    {
        Vec Rest, Normal;
        double Flex=0., Windage=0., Lift=0., FreeTip=0.;
        double Along=0., Across=0., Part=0., Side=0.;
    };
    struct Guide
    {
        Vec Shift, Velocity;
    };
    struct Inputs
    {
        Pose Head;
        Vec Wind[3]; // Nape and both temples, from the shared island sample.
        double Moisture=0., Clump=.76, Response=1., Bounce=.86, Gravity=.86;
    };

    Anchor Shape[Count];
    Guide Nodes[Count];
    Pose Previous;
    Vec PreviousSpeed[Layer];
    int Samples=0;
    Vec Crown;
    Vec UpperMean[2];
    double AirTravel=0., CrossTravel=0.;

    // Longitude is undefined on the axis. Share the moving pole across
    // the top row of both layers, then interpolate to independent locks.
    Vec SurfacePoint(int I) const
    {
        const int R=I%Layer/Width;
        if (!R) return Crown;
        const int J=I%Width;
        Vec P=Nodes[I].Shift;
        if (R==1)
        {
            // Short arcs near the part otherwise amplify even a small
            // difference between adjacent sectors in a crosswind.
            const Vec L=Nodes[J ? I-1 : I+Width-1].Shift;
            const Vec H=Nodes[J+1<Width ? I+1 : I+1-Width].Shift;
            return (L+P*2.+H)*.15+UpperMean[I/Layer]*.40;
        }
        // The cheek is flatter than the skull. A forward gust can slide
        // around the radial limit and still push a temple lock inward.
        // Restrict just that component on the lower front quarter, fading
        // at the hairline and ear. Tangential movement stays unimpeded.
        const int Sector=std::min(J,Width-J);
        if (R>=3 && Sector>=1 && Sector<=6)
        {
            constexpr double Cheek[]={0.,.25,.8,1.,1.,.8,.25};
            const double Side=J<Width/2 ? 1. : -1.;
            const double Strength=Cheek[Sector]*(R==3 ? .5 : 1.);
            P.Y+=Side*Strength*std::max(0.,-P.Y*Side-.32);
        }
        return P;
    }

    Rig()
    {
        constexpr double Span[]={2.6,8.6,11.,11.45,10.45,9.35,7.85};
        constexpr double Free[]={.23,.34,.46,.61,.78,.92,1.};
        for (int I=0; I<Count; ++I)
        {
            const int J=I%Width, R=I%Layer/Width;
            const double A=6.283185307179586*J/Width;
            const double X=std::cos(A),Y=std::sin(A);
            const bool Outer=I>=Layer;
            const double Variation=std::sin(3.*A+R*.70)*.09+std::cos(7.*A-R*.53)*.07;
            const double Length=Free[R]*(Outer ? 1.08 : .91)*(1.+Variation);
            // A breeze crosses the part and can get under the back of the cut.
            // Fade the extra travel out before the temple and jaw contacts.
            const double Nape=std::max(0.,-X)*std::clamp((R-2)/3.,0.,1.);
            const double Lift=.39*std::max(0.,1.-.4*R)+Nape*(Outer ? 1.85 : .65);
            // Offset the pressure around the part and down the cut.
            const double Phase=1.2*Y-.65*X+.69*R+.22*std::sin(3.*A);
            Shape[I]={{X*Span[R],Y*Span[R],17.-4.*R},{X,Y,0.},Length,
                      (Outer ? 1.08 : .91)*(1.+.75*Variation),Lift,Outer ? Nape : 0.,std::cos(Phase),std::sin(Phase),
                      std::max(0.,1.-.29*R),Y*Y*Y*Y*std::clamp((R-1)*.5,0.,1.)};
        }
    }

    void Clear()
    {
        Samples=0;
        AirTravel=CrossTravel=0.;
        Crown={};
        UpperMean[0]=UpperMean[1]={};
        for (auto& Node : Nodes) Node={};
    }

    static int Substeps(double Dt)
    {
        // TickComponent receives float seconds. Stay at two substeps
        // for 60 Hz and five at 24 Hz after promotion to double.
        return std::max(1,int(std::ceil(Dt*120.-1.e-6)));
    }

    bool Advance(const Inputs& In,double Dt,bool Restart)
    {
        if (!(Dt>=.0001 && Dt<=.11) || !In.Head.Valid() ||
            !std::isfinite(In.Moisture+In.Clump+In.Gravity+In.Response+In.Bounce) ||
            !In.Wind[0].Finite() || !In.Wind[1].Finite() || !In.Wind[2].Finite())
        {
            Clear();
            return false;
        }
        const Vec Travel=In.Head.Origin-Previous.Origin;
        const double RotationTrace=In.Head.Front.Dot(Previous.Front)+In.Head.Up.Dot(Previous.Up)+
                                   In.Head.Right.Dot(Previous.Right);
        if (Restart || !Samples || Travel.Squared()>10000. || RotationTrace<2.41421356)
        {
            Clear();
            Previous=In.Head;
            Samples=1;
            return false;
        }
        const double Wet=std::clamp(In.Moisture,0.,1.);
        const double Joined=Wet*std::clamp(In.Clump,0.,1.);
        const double Amount=std::clamp(In.Response,0.,2.);
        const double Bounce=std::clamp(In.Bounce,0.,1.);
        const double Catch=Amount*(1.-.57*Wet);
        const double Loose=1.-Joined;
        const Vec Down=In.Head.Local({0.,0.,-1.});
        // Subtract the gravity already combed into the upright rest pose.
        const Vec Gravity=(Down+Vec{0.,0.,1.})*(std::clamp(In.Gravity,0.,1.)*(1.-.46*Joined));
        const int Steps=Substeps(Dt);
        const double H=Dt/Steps;
        // Moving air sheds an alternating load across the free ends.
        // Integrate distance, including head translation. Use the same
        // substep clock as elasticity so a slow frame cannot alias a gust.
        const Vec Stream=(In.Wind[0]+In.Wind[1]+In.Wind[2])*(1./3.)-Travel*(.01/Dt);
        const double TravelRate=std::min(18.,1.63*std::sqrt(Stream.Squared()));
        struct Drive { Vec Force; double Stiffness, Drag, Limit, Lift, Spill; };
        Drive Loads[Count];
        for (int I=0; I<Layer; ++I)
        {
            const auto& A=Shape[I];
            const Vec Sweep=In.Head.Offset(A.Rest)-Previous.Offset(A.Rest);
            const Vec Speed=(Travel+Sweep)*(1./Dt);
            const Vec Accel=Samples<2 ? Vec{} :
                In.Head.Local((PreviousSpeed[I]-Speed)*(1./Dt)).Limit(2500.);
            PreviousSpeed[I]=Speed;
            const double Back=std::clamp(.2-.85*A.Normal.X,0.,1.);
            const double Side=.5+.5*A.Normal.Y;
            const Vec Breeze=In.Wind[0]*Back+(In.Wind[1]*(1.-Side)+In.Wind[2]*Side)*(1.-Back);
            const Vec Air=In.Head.Local(Breeze-Speed.Limit(1500.)*.01).Limit(28.);
            const double Exposure=std::clamp(.86-.046*Air.Dot(A.Normal),.47,1.25);
            // Pressure from air moving across the head, half lift at 7 m/s.
            // A wind straight into the nape still lifts the ends when the
            // skull limits horizontal travel. No forcing in still air.
            const double CrossFlow=Air.X*Air.X+Air.Y*Air.Y;
            const double Lift=Catch*Loose*CrossFlow/(49.+CrossFlow);
            const double Spill=Catch*(1.-.25*Joined)*CrossFlow/(52.+CrossFlow);
            for (int K : {I,I+Layer})
            {
                const auto& B=Shape[K];
                const double F=B.Flex;
                const double Tip=B.FreeTip*Loose;
                const double Omega=(30.-12.*F)*(1.-.24*Wet)*(K>=Layer ? .96 : 1.06);
                const double Elastic=Omega*Omega;
                const double Cap=(2.55-1.02*Wet)*F;
                // Air drag, bent rest shape, gravity and head acceleration
                // act on *every* node. More exposed ends catch more air.
                Vec Goal=Air*((.26+.075*Tip)*F*B.Windage*Catch*Exposure);
                Goal=Goal+(Gravity*(F*(2.75-.88*Back))).Limit(1.65);
                Goal.Z+=Lift*B.Lift-.36*Wet*F;
                // Loose ends trail changes in head speed. Saturated locks
                // couple back to the inner layer through the existing links.
                const Vec Inertia=Accel*((.56+.26*Tip)*F*Bounce*(1.-.65*Joined));
                Loads[K]={Goal.Limit(Cap)*Elastic+Inertia,Elastic,
                          (1.42+.68*Joined-.32*Tip)*Omega,Cap,
                          Elastic*Lift*(.34+1.26*B.FreeTip)*F*std::max(0.,.48-.62*B.Normal.X),
                          Elastic*Spill*F*B.Windage};
            }
        }
        Previous=In.Head;
        Samples=2;

        // Tether each guide to the moving scalp and couple it to the next
        // ring, neighbors and corresponding inner/outer lock. Stage the
        // velocities before advancing positions to avoid a sweep bias.
        for (int Step=0; Step<Steps; ++Step)
        {
            const double Pulse=std::sin(AirTravel), Roll=std::cos(AirTravel);
            // The broad flow over the part varies more slowly than
            // the wake at the tips. Advance both by relative air travel.
            const double Ripple=std::cos(CrossTravel), Surge=std::sin(CrossTravel);
            CrossTravel+=H*TravelRate*.657;
            if (CrossTravel>=6.283185307179586) CrossTravel-=6.283185307179586;
            AirTravel+=H*TravelRate;
            if (AirTravel>=6.283185307179586) AirTravel-=6.283185307179586;
            Vec Top;
            for (int J=0; J<Width; ++J) Top=Top+Nodes[J].Shift+Nodes[J+Layer].Shift;
            Top=Top*(.5/Width);
            for (int I=0; I<Count; ++I)
            {
                auto& Node=Nodes[I];
                const auto& Load=Loads[I];
                const int J=I%Width, R=I%Layer/Width;
                const int Left=J ? I-1 : I+Width-1;
                const int Right=J+1<Width ? I+1 : I+1-Width;
                const Vec D=Node.Shift;
                const Vec Circ=Nodes[Left].Shift+Nodes[Right].Shift-D*2.;
                const Vec Axial=(R ? Nodes[I-Width].Shift : Vec{})+
                    (R+1<Rings ? Nodes[I+Width].Shift : D)-D*2.;
                const Vec Pair=Nodes[I<Layer ? I+Layer : I-Layer].Shift-D;
                Vec Force=Load.Force-D*Load.Stiffness+Circ*(95.+125.*Joined)+
                          Axial*138.+Pair*(82.+250.*Joined);
                const auto& B=Shape[I];
                const double Sweep=Load.Lift*(Pulse*B.Along-Roll*B.Across);
                // Scatter pressure along the comb and across the nape,
                // never straight into the skull. Wet clumps share drag.
                Force.X-=B.Normal.Y*Sweep;
                Force.Y+=B.Normal.X*Sweep;
                Force.Z+=Load.Lift*(Roll*B.Along+Pulse*B.Across)*.74;
                // A tangent alone runs fore and aft at the ears. Air
                // spilling over the part also pushes the sides out and
                // lets them fall back. Wet ends move as heavier groups.
                const double Gust=Load.Spill*(Ripple*B.Along+Surge*B.Across);
                Force.Z+=Load.Spill*B.Part*(1.15*Surge+.84*Roll);
                Force.Y+=Gust*(1.72*B.Side+1.56*Joined*B.FreeTip*B.FreeTip);
                if (R==0) Force=Force+(Top-D)*540.;
                // Center damping across the two half-step velocities.
                // Backward damping alone adds a frame-rate dependent lag
                // to the periodic load on the tip.
                const double Friction=.5*Load.Drag*H;
                Node.Velocity=((Node.Velocity*(1.-Friction)+Force*H)*(1./(1.+Friction))).Limit(65.);
            }
            for (int I=0; I<Count; ++I)
            {
                auto& Node=Nodes[I];
                const auto& A=Shape[I];
                Vec P=(Node.Shift+Node.Velocity*H).Limit(Loads[I].Limit);
                // The skull blocks inward motion. Slide along it instead.
                const double Into=P.Dot(A.Normal);
                const double Depth=-.34*A.Flex;
                if (Into<Depth)
                {
                    P=P+A.Normal*(Depth-Into);
                    Node.Velocity=Node.Velocity-A.Normal*std::min(0.,Node.Velocity.Dot(A.Normal));
                }
                Node.Shift=P;
            }
        }
        Crown={};
        for (int I=0; I<Width; ++I)
            Crown=Crown+Nodes[I].Shift+Nodes[I+Layer].Shift;
        Crown=Crown*(.5/Width);
        for (int K=0; K<2; ++K)
        {
            Vec Sum;
            for (int I=0; I<Width; ++I)
                Sum=Sum+Nodes[K*Layer+Width+I].Shift;
            UpperMean[K]=Sum*(1./Width);
        }
        return true;
    }
};
}
