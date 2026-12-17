#pragma once
// Isolated Confluence C2 study. SI units. Positive along-channel flux points
// downstream. Cross-channel coordinates and curvature are positive left.
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <stdexcept>
#include <vector>

namespace Confluence::ReachLab
{
inline constexpr double G=9.81;
struct Section
{
    double Width=2., Bed=0., N=.035;
    double H=0., Lateral=0.; // m, signed tributary / spring / withdrawal in m^3/s
    double Stage() const { return Bed+H; }
    double Radius(double depth) const { return Width*depth/(Width+2.*depth); }
    double Conveyance(double depth) const { return Width*depth*std::pow(Radius(depth),2./3.)/N; }
    double Rating(double depth,double slope) const
    {
        return std::copysign(Conveyance(depth)*std::sqrt(std::abs(slope)),slope);
    }
    double Normal(double q,double slope) const
    {
        if (!(q>=0. && slope>0. && N>0. && Width>0.) || q>Rating(100.,slope))
            throw std::invalid_argument("normal depth outside C2 bracket");
        double lo=0.,hi=100.;
        for (int k=0;k<64;++k)
        {
            const double mid=.5*(lo+hi);
            if (Rating(mid,slope)<q) lo=mid; else hi=mid;
        }
        return .5*(lo+hi);
    }
    // dh/dx in a steady, prismatic channel. Keep off the critical branch.
    double Gradient(double depth,double q,double slope) const
    {
        const double u=q/(Width*depth), f2=u*u/(G*depth);
        if (!(depth>0. && f2<.95)) throw std::domain_error("C2 subcritical GVF only");
        const double r=q/Conveyance(depth);
        return (slope-r*std::abs(r))/(1.-f2);
    }
};
struct Forcing
{
    double Supply=0.; // m^3/s, zero closes the upstream face
    std::optional<double> Tail; // stage at the next downstream station, absent closes it
    double Rain=0.; // effective rainfall minus infiltration over plan width in m/s
};

class Reach
{
    // Local inertia at staggered faces. Gravity accelerates signed Q in time.
    // The convective momentum derivative is absent, so keep to mild reaches.
    static double Flux(const Section& a,const Section& b,double q,double dt,double dx)
    {
        const double sill=std::max(a.Bed,b.Bed);
        const double h=.5*(std::max(0.,a.Stage()-sill)+std::max(0.,b.Stage()-sill));
        if (h<=1.e-8) return 0.;
        const double width=std::min(a.Width,b.Width), area=h*width;
        const double n=.5*(a.N+b.N), r=area/(width+2.*h);
        const double resistance=G*n*n*std::abs(q)/(area*std::pow(r,4./3.));
        return (q+dt*G*area*(a.Stage()-b.Stage())/dx)/(1.+dt*resistance);
    }
    static int Bound(int n,double dx)
    {
        if (n<2 || n>512 || !(dx>0. && std::isfinite(dx))) throw std::invalid_argument("C2 size");
        return n;
    }
    std::vector<double> Face, Source, Limit;
public:
    const int Count;
    const double Dx;
    std::vector<Section> Cells;
    std::vector<double> Q;
    double Net=0., Time=0., PeakFr=0.;
    int Steps=0, Limited=0;
    Reach(int n,double dx):Face(Bound(n,dx)+1),Source(n),Limit(n),Count(n),Dx(dx),Cells(n),Q(n+1) {}
    double Storage() const
    {
        double v=0.;
        for (const auto& a:Cells) v+=a.Width*Dx*a.H;
        return v;
    }
    double Step(double remaining,const Forcing& f)
    {
        if (!(remaining>0. && std::isfinite(remaining) && f.Supply>=0. && std::isfinite(f.Supply)
            && std::isfinite(f.Rain)) || (f.Tail && !std::isfinite(*f.Tail)))
            throw std::invalid_argument("C2 forcing");
        double speed=0.;
        for (int i=0;i<Count;++i)
        {
            const auto& a=Cells[i];
            if (!(a.Width>0. && a.N>0. && a.H>=0. && std::isfinite(a.H) && std::isfinite(a.Bed)
                && std::isfinite(a.Lateral))) throw std::invalid_argument("C2 section");
            const double wave=std::sqrt(G*a.H);
            const double u=a.H>1.e-6 ? std::max(std::abs(Q[i]),std::abs(Q[i+1]))/(a.Width*a.H) : 0.;
            if (wave>0.) PeakFr=std::max(PeakFr,u/wave);
            speed=std::max(speed,wave+u);
        }
        Section tail=Cells.back();
        if (f.Tail)
        {
            tail.H=std::max(0.,*f.Tail-tail.Bed);
            speed=std::max(speed,std::sqrt(G*tail.H));
        }
        const double dt=std::min({remaining,.5,.35*Dx/std::max(1.e-6,speed)});
        if (!(dt>0.)) throw std::runtime_error("C2 stalled");
        Face[0]=f.Supply;
        for (int i=1;i<Count;++i) Face[i]=Flux(Cells[i-1],Cells[i],Q[i],dt,Dx);
        Face.back()=f.Tail ? Flux(Cells.back(),tail,Q.back(),dt,Dx) : 0.;
        // One scale for each donor. Apply it to the unique face transfer so
        // neighbouring volumes agree even when a withdrawal empties a cell.
        for (int i=0;i<Count;++i)
        {
            const auto& a=Cells[i];
            Source[i]=a.Lateral+f.Rain*Dx*a.Width;
            const double out=std::max(0.,-Face[i])+std::max(0.,Face[i+1])+std::max(0.,-Source[i]);
            const double available=Dx*a.Width*a.H;
            Limit[i]=1.;
            if (dt*out>0. && dt*out>=available)
            {
                Limit[i]=(1.-1.e-12)*available/(dt*out);
                ++Limited;
            }
            if (Source[i]<0.) Source[i]*=Limit[i];
        }
        for (int i=0;i<=Count;++i)
        {
            if (Face[i]>0. && i>0) Face[i]*=Limit[i-1];
            if (Face[i]<0. && i<Count) Face[i]*=Limit[i];
        }
        double net=Face.front()-Face.back();
        for (int i=0;i<Count;++i)
        {
            auto& a=Cells[i];
            net+=Source[i];
            a.H+=dt*(Face[i]-Face[i+1]+Source[i])/(Dx*a.Width);
            if (!(a.H>=0. && std::isfinite(a.H))) throw std::runtime_error("C2 invalid depth");
        }
        Q.swap(Face);
        Net+=dt*net;
        Time+=dt;
        ++Steps;
        return dt;
    }
};

// Station-to-station diagnostic for a positive-Q snapshot. This does not
// feed back into storage. The caller provides one common signed profile
// (including separation) for both the memory and memory-free comparisons.
inline constexpr int Lanes=48;
struct Strip
{
    double Depth=0., N=.035, Along=0., Left=0., Mixing=0.;
};
struct Jet
{
    double Y=0., Angle=0.; // m and rad relative to the previous station
};
struct Profile
{
    std::array<Strip,Lanes> Line{};
    double Width=0., Curvature=0., Ds=0.;
    double Offset(int i) const { return ((i+.5)/Lanes-.5)*Width; }
    double Discharge() const
    {
        double sum=0.;
        for (const auto& a:Line) sum+=a.Depth*a.Along;
        return sum*Width/Lanes;
    }
    double Fastest() const
    {
        int best=0;
        for (int i=1;i<Lanes;++i) if (Line[i].Along>Line[best].Along) best=i;
        return Offset(best);
    }
    Jet Redistribute(double target,Jet incoming,bool memory)
    {
        double h=0., n=0.;
        for (const auto& a:Line) { h+=a.Depth/Lanes; n+=a.Depth*a.N/Lanes; }
        if (!(h>0. && Width>0. && target>0. && Ds>0.)) throw std::domain_error("C2 positive-Q profile");
        n/=h;
        const double mean=target/(Width*h);
        const double r=Width*h/(Width+2.*h);
        // Hypothesis to falsify against 2D data. Direction relaxes on a
        // cross-wave travel time and a Manning momentum decay time.
        const double decay=std::sqrt(G*h)/(Width*mean)+G*n*n/std::pow(r,4./3.);
        const double carry=memory ? std::exp(-Ds*decay) : 0.;
        const double beta=std::clamp(incoming.Angle-Curvature*Ds,-.7,.7);
        const double centre=std::clamp(incoming.Y+Ds*std::tan(beta),-.48*Width,.48*Width);
        double momentum=0., position=0., lateral=0.;
        for (int i=0;i<Lanes;++i)
        {
            auto& a=Line[i];
            if (!(a.Depth>0. && a.N>0.)) { a.Along=a.Left=0.; continue; }
            const double y=Offset(i), eta=2.*y/Width;
            const double k=std::pow(a.Depth/h,2./3.)*n/a.N;
            // A displaced parabolic core fades at both banks. Preserve the
            // signs of the common profile, including any reverse pockets.
            const double offset=2.*(y-centre)/Width;
            const double w=k*((1.-carry)+carry*std::exp(-2.*offset*offset));
            a.Left=w*(a.Left+a.Along*carry*std::tan(beta)*(1.-eta*eta));
            a.Along*=w;
            if (a.Along<=0.) continue;
            const double j=a.Depth*a.Along*a.Along;
            momentum+=j; position+=j*y; lateral+=a.Depth*a.Along*a.Left;
        }
        const double raw=Discharge();
        if (!(momentum>0. && raw>0.)) throw std::domain_error("C2 disconnected profile");
        for (auto& a:Line) { a.Along*=target/raw; a.Left*=target/raw; }
        return {position/momentum,std::atan2(lateral,momentum)};
    }
};
}
