#pragma once
// Confluence C3 CPU experiment. SI, x downstream, y left, z up.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <vector>

namespace Confluence::Lab
{
inline constexpr double Gravity=9.81, Film=1.e-7;
struct Water
{
    double H=0., X=0., Y=0.; // m, hu and hv in m^2/s
    double U() const { return H>Film ? X/H : 0.; }
    double V() const { return H>Film ? Y/H : 0.; }
    double Signal() const { return std::max(std::abs(U()),std::abs(V()))+std::sqrt(Gravity*H); }
};
struct Cell
{
    Water W;
    double Bed=0., Manning=0.;
    bool Solid=false; // static, impermeable, initially empty
};
struct Controls
{
    double Supply=0.; // total Q (m^3/s) across x=0, zero means closed
    std::optional<double> FeedDepth; // required second datum for supercritical inflow
    std::optional<double> TailStage; // m above datum, absent means closed
    int Gate=-1; // internal x face immediately before this column
    double Opening=1.; // permeable fraction across each face, not a sluice law
};
struct Book
{
    double Net=0., GateTransfer=0., Time=0.; // m^3 into domain, m^3 across gate, s
    double PeakCourant=0.;
    std::size_t Steps=0;
};

class Patch
{
    // Rotate into the positive face normal before solving. Return momentum
    // flux relative to the cell's own hydrostatic pressure on each side.
    struct Face { double Mass, Left, Right, Tangent; };
    static double Pressure(double h) { return .5*Gravity*h*h; }
    static Face Flux(Water a,Water b,double dz)
    {
        const double l=std::max(0.,a.H-std::max(0.,dz));
        const double r=std::max(0.,b.H-std::max(0.,-dz));
        const double u=a.U(), v=b.U(), q=l*u, p=r*v;
        const double speed=std::max(std::abs(u)+std::sqrt(Gravity*l),std::abs(v)+std::sqrt(Gravity*r));
        const double dynamic=.5*(q*u+p*v-speed*(p-q));
        const double step=.5*(Pressure(r)-Pressure(l));
        return {.5*(q+p-speed*(r-l)),dynamic+step,dynamic-step,
                .5*(q*a.V()+p*b.V()-speed*(r*b.V()-l*a.V()))};
    }
    static double Wall(Water a,double sign)
    {
        const double u=a.U();
        return a.H*u*(u+sign*(std::abs(u)+std::sqrt(Gravity*a.H)));
    }
    static double InletH(Water a,double q,const Controls& c)
    {
        return c.FeedDepth.value_or(std::max(a.H,std::cbrt(q*q/Gravity)));
    }
    static Water Tail(const Cell& a,double stage)
    {
        const double h=std::max(0.,stage-a.Bed);
        return {h,h*a.W.U(),h*a.W.V()};
    }
    const int Nx, Ny;
    const double Dx;
    std::vector<Cell> Cells;
    std::vector<Water> Delta;
    static int Size(int x,int y,double dx)
    {
        if (x<2 || y<1 || x>256 || y>128 || !(dx>0. && std::isfinite(dx)))
            throw std::invalid_argument("C3 grid bounds");
        return x*y;
    }
public:
    Book Ledger;
    Patch(int x,int y,double dx):Nx(x),Ny(y),Dx(dx),Cells(Size(x,y,dx)),Delta(Cells.size()) {}
    Cell& At(int x,int y) { return Cells.at(y*Nx+x); }
    double Volume() const
    {
        double sum=0.;
        for (const auto& a:Cells) sum+=a.W.H;
        return sum*Dx*Dx;
    }

    // Exactly one substep, returning simulated seconds. Caller owns the
    // time debt and resamples the reach state at every control event.
    double Step(double remaining,const Controls& c)
    {
        if (!(remaining>0. && std::isfinite(remaining) && c.Opening>=0. && c.Opening<=1.
              && c.Supply>=0. && std::isfinite(c.Supply))
            || (c.FeedDepth && !(*c.FeedDepth>Film && std::isfinite(*c.FeedDepth)))
            || (c.TailStage && !std::isfinite(*c.TailStage))
            || (c.Gate!=-1 && (c.Gate<=0 || c.Gate>=Nx)))
            throw std::invalid_argument("C3 boundary data");
        double speed=0.;
        for (const auto& a:Cells)
        {
            if (!(a.W.H>=0. && a.Manning>=0.) || (a.Solid && a.W.H!=0.))
                throw std::invalid_argument("C3 geometry or depth");
            speed=std::max(speed,a.W.Signal());
        }
        const double q=c.Supply/(Ny*Dx);
        for (int y=0;y<Ny;++y)
        {
            const Cell& a=At(0,y);
            const Cell& b=At(Nx-1,y);
            if ((a.Solid && q>0.) || (b.Solid && c.TailStage))
                throw std::invalid_argument("C3 blocked open boundary");
            if (q>0.)
            {
                const double h=InletH(a.W,q,c);
                speed=std::max(speed,q/h+std::sqrt(Gravity*h));
            }
            if (c.TailStage) speed=std::max(speed,Tail(b,*c.TailStage).Signal());
        }
        const double dt=speed>0. ? std::min(remaining,.20*Dx/speed) : remaining;
        if (!(dt>0.)) throw std::runtime_error("C3 stalled timestep");
        std::fill(Delta.begin(),Delta.end(),Water{});
        double boundary=0., gate=0.;
        const double scale=dt/Dx;
        for (int axis=0;axis<2;++axis)
        {
            const int width=axis ? Ny : Nx, lines=axis ? Nx : Ny, stride=axis ? Nx : 1;
            for (int j=0;j<lines;++j)
            for (int i=0;i<=width;++i)
            {
                const int b=(axis ? j : j*Nx)+i*stride, a=b-stride;
                const bool left=i>0 && !Cells[a].Solid, right=i<width && !Cells[b].Solid;
                if (!left && !right) continue;
                Water l=left ? Cells[a].W : Water{}, r=right ? Cells[b].W : Water{};
                if (axis) { std::swap(l.X,l.Y); std::swap(r.X,r.Y); }
                Face f{};
                if (left && right)
                {
                    f=Flux(l,r,Cells[b].Bed-Cells[a].Bed);
                    if (!axis && i==c.Gate)
                    {
                        const double w=c.Opening;
                        f={w*f.Mass,w*f.Left+(1.-w)*Wall(l,1.),w*f.Right+(1.-w)*Wall(r,-1.),w*f.Tangent};
                        gate+=f.Mass;
                    }
                }
                else if (!axis && i==0 && q>0.)
                {
                    const double h=InletH(r,q,c);
                    f={q,0.,q*q/h+Pressure(h)-Pressure(r.H),0.};
                    boundary+=q;
                }
                else if (!axis && i==Nx && c.TailStage)
                {
                    f=Flux(l,Tail(Cells[a],*c.TailStage),0.);
                    boundary-=f.Mass; // backflow adds storage
                }
                else f={0.,Wall(l,1.),Wall(r,-1.),0.};
                auto add=[&](Water& d,double sign,double normal)
                {
                    d.H+=sign*scale*f.Mass;
                    d.X+=sign*scale*(axis ? f.Tangent : normal);
                    d.Y+=sign*scale*(axis ? normal : f.Tangent);
                };
                if (left) add(Delta[a],-1.,f.Left);
                if (right) add(Delta[b],1.,f.Right);
            }
        }
        for (std::size_t i=0;i<Cells.size();++i)
        {
            const Cell& a=Cells[i];
            Water& w=Delta[i];
            w.H+=a.W.H; w.X+=a.W.X; w.Y+=a.W.Y;
            if (!(w.H>=0. && std::isfinite(w.H) && std::isfinite(w.X) && std::isfinite(w.Y)))
                throw std::runtime_error("C3 invalid conserved state");
            if (w.H<=Film) w.X=w.Y=0.; // retain even sub-film water
            else if (a.Manning>0.)
            {
                const double drag=dt*Gravity*a.Manning*a.Manning*std::hypot(w.U(),w.V())/std::pow(w.H,4./3.);
                w.X/=1.+drag; w.Y/=1.+drag;
            }
        }
        for (std::size_t i=0;i<Cells.size();++i) Cells[i].W=Delta[i];
        Ledger.Net+=boundary*Dx*dt;
        Ledger.GateTransfer+=gate*Dx*dt;
        Ledger.Time+=dt;
        Ledger.PeakCourant=std::max(Ledger.PeakCourant,speed*scale);
        ++Ledger.Steps;
        return dt;
    }
};
}
