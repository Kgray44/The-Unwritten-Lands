#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>

// Cosmetic indexed sheet. World cm, cm/s, server seconds, m3/s.
// No new component, water query, reservoir, asset or simulation state.
namespace Driftwood::Falls
{
struct P
{
    double X{},Y{},Z{};
    P operator+(P b) const {return {X+b.X,Y+b.Y,Z+b.Z};}
    P operator-(P b) const {return {X-b.X,Y-b.Y,Z-b.Z};}
    P operator*(double k) const {return {X*k,Y*k,Z*k};}
    double dot(P b) const {return X*b.X+Y*b.Y+Z*b.Z;}
    P cross(P b) const {return {Y*b.Z-Z*b.Y,Z*b.X-X*b.Z,X*b.Y-Y*b.X};}
    double length() const {return std::sqrt(dot(*this));}
    bool finite() const {return std::isfinite(X) && std::isfinite(Y) && std::isfinite(Z);}
};

struct Key
{
    std::uint64_t World{},Chart{},Terrain{},WaterRevision{};
    int Reach=-1;
    bool operator==(const Key&) const=default;
    bool valid() const {return World && Chart && Terrain && WaterRevision && Reach>=0 && Reach<3;}
};
struct Site
{
    Key Id;
    int Upper{},Lower{},Pool{},Tail{};
    P LipAxis,FootAxis,PoolAxis,TailAxis; // plan only, no height or wetness authority
    double MinusCm{},PlusCm{};
};

// Terra 124dfc1e or compatible. Transform accepts island metres and
// returns world centimetres. Never promote design StageM to water.
template<class Ground,class Transform>
std::optional<Site> locate(const Ground& g,int r,std::uint64_t world,
                           std::uint64_t waterRevision,Transform toWorld)
{
    if (!g.Valid() || r<0 || r>2) return {};
    const auto fall=g.Drop(r);
    const auto line=g.Course(r);
    if (!fall || fall->Upper<0 || fall->Lower!=fall->Upper+1 ||
        fall->Pool<=fall->Lower || fall->Tail<=fall->Pool || fall->Tail>=int(line.size())) return {};
    const auto& a=line[fall->Upper];
    const auto axis=[&](int i){return toWorld(line[i].X,line[i].Y,0.);};
    const Site s{{world,g.ChartSignature(),g.Digest(),waterRevision,r},
                 fall->Upper,fall->Lower,fall->Pool,fall->Tail,
                 axis(fall->Upper),axis(fall->Lower),axis(fall->Pool),axis(fall->Tail),
                 100.*a.RightM,100.*a.LeftM};
    if (!s.Id.valid() || !s.LipAxis.finite() || !s.FootAxis.finite() ||
        !s.PoolAxis.finite() || !s.TailAxis.finite() || !(s.MinusCm>0. && s.PlusCm>0.)) return {};
    return s;
}

struct Edge
{
    P MinusCm,PlusCm;
    P centre() const {return (MinusCm+PlusCm)*.5;}
};
struct Feed
{
    Key Id;
    double Seconds{},RateM3s{},FlightSeconds{};
    Edge Lip,Impact; // shared seam vertices in increasing (-dy,dx) order
    P ReleaseCmS,IncomingCmS;
    // Only the world owner can confirm both strips, the intervening
    // free space, the lower water sample and this frame's world key.
    bool LipWet{},PoolWet{},CorridorClear{};
};
struct Vertex
{
    P PositionCm,Normal;
    double U{},AgeSeconds{},ThicknessCm{},Foam{},Opacity{};
};
constexpr int Across=8,Down=20,Columns=Across+1;
struct Sheet
{
    std::array<Vertex,(Down+1)*Columns> Vertices{};
    double NormalWattsPerM{};
    bool Ready=false;
    Key Source{};
    double Seconds=-1.;
    // Static topology. Ordered downstream then across. The receiver
    // can cache these indices and update only the vertices.
    template<class Triangle>
    static void indices(Triangle send)
    {
        for (int j=0;j<Down;++j) for (int i=0;i<Across;++i)
        {
            const int a=j*Columns+i,b=a+Columns;
            send(a,b,b+1);
            send(a,b+1,a+1);
        }
    }
};
inline double ramp(double lo,double hi,double x)
{
    const double u=std::clamp((x-lo)/(hi-lo),0.,1.);
    return u*u*(3.-2.*u);
}
inline P blend(P a,P b,double k){return k==1. ? b:a+(b-a)*k;}

// The public wet-edge adapter below borrows positions from two existing
// surface rows at the same XY vertices. Keep the centre sample exact for
// the handoff to spray. No extra query, smoothing or bank extrapolation.
struct Relief
{
    std::array<P,Columns> Lip{},Toe{};
};

// A cubic can stay monotone yet silently add a strong lateral impulse
// halfway down the fall. This two-tangent view supports no such impulse.
// Qualify both signed horizontal components at the exact interior extremum.
// A more complex trajectory requires additional measured stations.
inline bool bounded(double v0,double v1,double average)
{
    const double a=3.*(v0+v1-2.*average),b=6.*average-4.*v0-2.*v1;
    constexpr double toleranceCmS=2.;
    const double low=std::min(v0,v1)-toleranceCmS;
    const double high=std::max(v0,v1)+toleranceCmS;
    if (!(average>=low && average<=high)) return false;
    if (std::abs(a)<1.e-9) return true;
    const double t=-b/(2.*a);
    if (t<=0. || t>=1.) return true;
    const double velocity=v0+t*(b+t*a);
    return velocity>=low && velocity<=high;
}

// Pool is the matching FCoastalWater at the middle of the toe, the same
// one handed to Zephyr. The caller supplies the active id and server time.
template<class Water>
bool build(const Site& s,const Key& active,double now,const Feed& f,const Water& pool,Sheet& out,
           const Relief* seams=nullptr)
{
    out.Ready=false;
    if (!active.valid() || !(s.Id==active && f.Id==active) || !std::isfinite(now) ||
        now!=f.Seconds || !(now>=0. && now<1.e10) || !f.LipWet || !f.PoolWet || !f.CorridorClear ||
        !pool.Valid || !pool.IsCreek || !(f.RateM3s>0. && f.RateM3s<=1.e5) ||
        !(f.FlightSeconds>.04 && f.FlightSeconds<6.) ||
        !f.ReleaseCmS.finite() || !f.IncomingCmS.finite() || !(f.IncomingCmS.Z<0.)) return false;
    const auto& w=pool.ParticleVelocity;
    const P velocity{w.X,w.Y,w.Z},normal{pool.Normal.X,pool.Normal.Y,pool.Normal.Z};
    P a=f.Lip.centre(),b=f.Impact.centre();
    if (seams)
    {
        a=seams->Lip[Across/2];
        b=seams->Toe[Across/2];
    }
    if (!a.finite() || !b.finite() || !velocity.finite() || !normal.finite() ||
        !(a.Z-b.Z>35. && std::abs(pool.SurfaceZ-b.Z)<=2. && normal.Z>.1 &&
          std::abs(normal.dot(normal)-1.)<.05)) return false;
    const double closing=(velocity-f.IncomingCmS).dot(normal);
    const P delta=s.FootAxis-s.LipAxis;
    const double run=std::hypot(delta.X,delta.Y);
    if (!(closing>0. && closing<20000. && run>1. && run<=1200.)) return false;
    const P axis{delta.X/run,delta.Y/run,0.},side{-axis.Y,axis.X,0.};
    for (const P unit:{axis,side})
        if (!bounded(f.ReleaseCmS.dot(unit),f.IncomingCmS.dot(unit),(b-a).dot(unit)/f.FlightSeconds))
            return false;
    const double landing=(b-s.LipAxis).dot(axis);
    if (!(std::abs((a-s.LipAxis).dot(axis))<=100. && landing>0. &&
          std::abs((b-s.FootAxis).dot(side))<std::max(s.MinusCm,s.PlusCm)+run &&
          (s.PoolAxis-s.FootAxis).dot(axis)>0. &&
          landing<=(s.TailAxis-s.LipAxis).dot(axis) && f.ReleaseCmS.dot(axis)>0. &&
          f.IncomingCmS.dot(axis)>=0.)) return false;
    // Transforming metre stations to world cm and projecting back can
    // add a few ulps at a shared bank. One micrometre absorbs that error.
    constexpr double roundoffCm=.0001;
    if (!((f.Lip.MinusCm-s.LipAxis).dot(side)>=-s.MinusCm-roundoffCm &&
          (f.Lip.PlusCm-s.LipAxis).dot(side)<=s.PlusCm+roundoffCm)) return false;
    const P top=f.Lip.PlusCm-f.Lip.MinusCm,base=f.Impact.PlusCm-f.Impact.MinusCm;
    if (!(top.dot(side)>1. && base.dot(side)>1. && top.length()<=6000. && base.length()<=6000.)) return false;
    // Sides are shared, ordered cross-sections on the wet surface.
    // A sheared or inverted pair can otherwise fold the corner triangles.
    if (std::abs(top.dot(axis))>.20*top.length() || std::abs(base.dot(axis))>.20*base.length() ||
        std::abs(top.Z)>.25*top.length() || std::abs(base.Z)>.25*base.length()) return false;
    // Pin all strands, including bowed rows and uneven spacing. The
    // owner supplies one common velocity pair. Extra horizontal speed
    // from changing width peaks at 1.5 * relative offset / duration.
    // Limit this optical approximation to 20% of centreline speed.
    // More divergent fans require independent strand kinematics.
    Relief linear;
    if (!seams)
    {
        for (int i=0;i<Columns;++i)
        {
            linear.Lip[i]=blend(f.Lip.MinusCm,f.Lip.PlusCm,double(i)/Across);
            linear.Toe[i]=blend(f.Impact.MinusCm,f.Impact.PlusCm,double(i)/Across);
        }
        seams=&linear;
    }
    const double distance=std::hypot(b.X-a.X,b.Y-a.Y);
    double impactWidth=0.;
    for (int i=0;i<Columns;++i)
    {
        const P lip=seams->Lip[i],toe=seams->Toe[i],step=toe-lip;
        const P spread=step-(b-a);
        if (!(step.Z< -35. && 1.5*std::hypot(spread.X,spread.Y)<=.20*distance &&
              (lip-s.LipAxis).dot(side)>=-s.MinusCm-roundoffCm &&
              (lip-s.LipAxis).dot(side)<=s.PlusCm+roundoffCm)) return false;
        if (!i) continue;
        const P topStep=lip-seams->Lip[i-1],bottomStep=toe-seams->Toe[i-1];
        for (const P d:{topStep,bottomStep})
        {
            const double width=d.dot(side);
            if (!(width>.1 && std::abs(d.dot(axis))<=.21*width &&
                  std::abs(d.Z)<=.26*width)) return false;
        }
        impactWidth+=bottomStep.length();
    }
    const double speed=closing*.01;
    const double load=500.*f.RateM3s*speed*speed/(impactWidth*.01);
    const double white=load/(load+1800.);
    const double duration=f.FlightSeconds;
    const P start=f.ReleaseCmS*duration,end=f.IncomingCmS*duration;
    // Cubic Hermite interpolation exactly matches both measured seams
    // and endpoint tangents. Reject a folded strip rather than clamp it.
    for (int j=0;j<=Down;++j)
    {
        const double t=double(j)/Down,h=t*t*(3.-2.*t);
        const P offset=start*(t*(1.-t)*(1.-t))-end*(t*t*(1.-t));
        const P slope=start*((1.-t)*(1.-3.*t))+end*(t*(3.*t-2.));
        std::array<P,Columns> row;
        for (int i=0;i<Columns;++i) row[i]=blend(seams->Lip[i],seams->Toe[i],h)+offset;
        const double age=t*duration;
        // Follow the time each strand crossed the lip. Two non-locking
        // bands travel through the fall instead of sliding across it.
        // Keep both frequencies below half a cycle per interval,
        // across the lip and along even the longest accepted flight.
        const double phase=now-age;
        const double broken=ramp(.06,.96,t);
        for (int i=0;i<=Across;++i)
        {
            const double u=double(i)/Across;
            const P p=row[i],tangent=(seams->Toe[i]-seams->Lip[i])*(6.*t*(1.-t))+slope;
            const int left=std::max(0,i-1),right=std::min(Across,i+1);
            const P across=(row[right]-row[left])*(double(Across)/(right-left));
            const auto front=tangent.cross(across);
            const double scale=front.length();
            if (!(tangent.Z<=1.e-6 && tangent.dot(axis)>=-1.e-6 && scale>1. && std::isfinite(scale))) return false;
            const double streak=.5+.29*std::sin(12.*u+5.1*phase)+.21*std::sin(19.*u-8.7*phase+.5*active.Reach);
            // Q divided by local speed and transverse width describes
            // a clear-water core. It never changes the source discharge.
            const double thick=1.e6*f.RateM3s*duration/scale;
            const double foam=white*(.08+.92*broken)*(.34+.66*streak);
            const double opacity=ramp(0.,.18,thick)*(.64+.25*streak+.11*broken);
            out.Vertices[j*Columns+i]={p,front*(1./scale),u,age,thick,foam,opacity};
        }
    }
    bool valid=true;
    Sheet::indices([&](int i,int j,int k)
    {
        const auto& a0=out.Vertices[i];
        const P face=(out.Vertices[j].PositionCm-a0.PositionCm).cross(out.Vertices[k].PositionCm-a0.PositionCm);
        valid=valid && face.dot(a0.Normal)>0. && face.dot(out.Vertices[j].Normal)>0. &&
              face.dot(out.Vertices[k].Normal)>0.;
    });
    if (!valid) return false;
    out.NormalWattsPerM=load;
    out.Source=active;
    out.Seconds=now;
    out.Ready=true;
    return true;
}

// Call on the single selected nearby fall. Combine geometry and handoff
// so a stale or dry sheet cannot launch spray. Native is FVector in UE.
// The callback receives the physical inputs for PlungeSpray. The host supplies the source identity.
// Budget, humidity response, random state and particles all remain V7's.
template<class Native,class Water,class Submit>
bool present(const Site& s,const Key& active,double now,const Feed& f,const Water& pool,
             Sheet& out,Native eye,double humidity,Submit submit,const Relief* seams=nullptr)
{
    if (!build(s,active,now,f,pool,out,seams)) return false;
    if (humidity>=0. && humidity<=1.)
    {
        const auto cm=[](P p){return Native{p.X,p.Y,p.Z};};
        submit(now,eye,cm(out.Vertices[Across/2].PositionCm),
               cm(out.Vertices[Down*Columns+Across/2].PositionCm),cm(f.IncomingCmS),f.RateM3s,humidity,pool);
    }
    return true;
}

// Read(upper,index) borrows the cached pin at the owner's mesh vertex.
// Pin.Frame is the signed site key. Pin.PositionCm is that vertex and
// Pin.Query is the matching Confluence::FWaterQuery. Query.Reach is a
// station number, not the Terra branch id. World is the full FGuid.
// Consume only already-linked wet cross sections approved by the owner.
template<class Native,class Water,class Submit,class Guid,class Read>
bool presentWet(const Site& s,const Key& active,double now,const Feed& f,const Water& pool,
                Sheet& out,Native eye,double humidity,Submit submit,const Guid& world,Read read)
{
    out.Ready=false;
    if (!world.IsValid() || !active.valid() || s.Id!=active || f.Id!=active || now!=f.Seconds ||
        !f.LipWet || !f.PoolWet || !f.CorridorClear) return false;
    Relief edges;
    for (int row=0;row<2;++row)
    {
        const Edge& e=row ? f.Impact:f.Lip;
        auto& pins=row ? edges.Toe:edges.Lip;
        for (int i=0;i<Columns;++i)
        {
            const auto& pin=read(!row,i);
            const auto& q=pin.Query;
            const P xyz=pin.PositionCm,delta=xyz-blend(e.MinusCm,e.PlusCm,double(i)/Across);
            if (pin.Frame!=active || q.World!=world || q.ServerSeconds!=now ||
                q.Body!=decltype(q.Body)::Channel || !q.SurfaceM.IsSet() || !xyz.finite() ||
                !(q.DepthM>.005 && q.DepthM<=500.) ||
                !(std::abs(xyz.Z-100.*(*q.SurfaceM))<=.01 &&
                  std::abs(xyz.Z-100.*(q.BedM+q.DepthM))<=.01)) return false;
            if ((i==0 || i==Across) && delta.length()>.01) return false;
            pins[i]=xyz;
        }
    }
    return present(s,active,now,f,pool,out,eye,humidity,submit,&edges);
}
}
