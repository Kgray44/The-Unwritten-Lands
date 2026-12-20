#pragma once
#include "Hydrology/ProvinceCascade.h"
#include <cassert>

// Borrow the existing terrain once. Water rows and trajectories are fixtures.
namespace CascadeFixture
{
namespace C=Confluence::Cascade;
namespace F=Driftwood::Falls;
using V=F::P;
struct Id { unsigned Value; bool IsValid() const {return Value!=0;} bool operator==(const Id&) const=default; };
template<class T> struct Field
{
    T Data;
    bool Known=true;
    bool IsSet() const {return Known;}
    const T& operator*() const {return Data;}
};
enum class Kind { Channel,Coast };
struct Reading
{
    Id World;
    double ServerSeconds;
    Kind Body;
    Field<double> SurfaceM;
    double BedM,DepthM;
    Field<V> Normal,CombinedParticleMps;
};
struct Contact {bool Valid,IsCreek; V Normal,ParticleVelocity; double SurfaceZ;};
struct Sample {F::Key Frame; V PositionCm; Reading Query; Contact Water;};

inline void Check(const Terra::Province::Ground& Ground,const C::Spray::Strike& S)
{
    C::Frame Now{{7,Ground.ChartSignature(),Ground.Digest(),18,S.Reach},9,3.,{2350.,-9150.,750.}};
    const auto Centre=[&](C::Spray::Point P){return Now.OriginCm+V{P.X,P.Y,P.Z}*100.;};
    const V A=Centre(S.LipM),B=Centre(S.HitM),D=B-A;
    const double Flight=std::sqrt(-2.*D.Z/981.);
    const V Right=V{D.Y,-D.X,0.}*(35./std::hypot(D.X,D.Y));
    const V Release{D.X/Flight,D.Y/Flight,0.};
    F::Feed Flow{Now.Key,Now.Seconds,S.RateM3s,Flight,{A+Right,A-Right},{B+Right,B-Right},
        Release,Release+V{0.,0.,-981.*Flight},true,true,true};
    Id World{42};
    Contact Toe{true,true,{0.,0.,1.},{12.,0.,0.},B.Z};
    Sample Rows[2][F::Columns]{};
    for (int R=0;R<2;++R)
    for (int I=0;I<F::Columns;++I)
    {
        const auto& Edge=R ? Flow.Impact:Flow.Lip;
        const V P=F::blend(Edge.MinusCm,Edge.PlusCm,double(I)/F::Across);
        Rows[R][I]={Now.Key,P,{World,Now.Seconds,Kind::Channel,{P.Z*.01},P.Z*.01-.8,.8,
            {Toe.Normal},{R ? Toe.ParticleVelocity*.01 : Release*.01}},
            {true,true,Toe.Normal,R ? Toe.ParticleVelocity : Release,P.Z}};
    }
    using Result=C::Outcome;
    auto Run=[&](bool Install,bool Travel,unsigned Count)
    {
        unsigned Calls=0,Emits=0;
        const auto SavedFrame=Now;
        const auto SavedWorld=World;
        bool Seen[2][F::Columns]{};
        unsigned Reads=0;
        const auto Out=C::Present(Ground,Now,World,Flow,B,S.Humidity,
            [&](bool Upper,int I)->const Sample&
            {
                const int R=Upper ? 0:1;
                assert(I>=0 && I<F::Columns && !Seen[R][I]);
                Seen[R][I]=true;
                ++Reads;
                return Rows[R][I];
            },
            [&](const C::Frame& Frame,Id W)
            {
                return W==World && Frame.Serial==9 && Frame.Key==Now.Key;
            },
            [&](const C::Frame&,const F::Sheet& Mesh)
            {
                assert(Reads==2*F::Columns);
                assert(Mesh.Ready && Mesh.Source==Now.Key && Mesh.Seconds==Now.Seconds);
                ++Calls;
                // Mimic a host installing the page and changing its own
                // selected frame/world in place during the callback.
                if (Travel) {++World.Value; ++Now.Key.WaterRevision;}
                return Install;
            },
            [&](double Time,V,V Lip,V Hit,V Incoming,double Rate,double,const Contact& Pool)
            {
                assert(!Travel && Install && Calls==1 && Time==Now.Seconds);
                assert((Lip-A).length()<1.e-6 && (Hit-B).length()<1.e-6);
                assert((Incoming-Flow.IncomingCmS).length()<1.e-6 && Rate==S.RateM3s);
                assert(std::abs(Pool.SurfaceZ-B.Z)<1.e-6 && Pool.ParticleVelocity.X==Toe.ParticleVelocity.X);
                ++Emits;
                return Count;
            });
        Now=SavedFrame;
        World=SavedWorld;
        assert(Calls<=1 && Emits==unsigned(Calls && Install && !Travel));
        return Out;
    };
    assert(Run(true,false,2)==Result::Spraying);
    assert(Run(true,false,0)==Result::Surface);
    assert(Run(true,true,2)==Result::Surface);
    assert(Run(false,false,2)==Result::Refused);
    const auto Reject=[&] {assert(Run(true,false,2)==Result::Refused);};
    auto& Q=Rows[1][F::Across/2].Query;
    auto& ContactAtToe=Rows[1][F::Across/2].Water;
    ContactAtToe.IsCreek=false; Reject(); ContactAtToe.IsCreek=true;
    ++ContactAtToe.SurfaceZ; Reject(); --ContactAtToe.SurfaceZ;
    Q.Normal.Known=false; Reject(); Q.Normal.Known=true;
    Q.CombinedParticleMps.Data.X+=1.; Reject(); Q.CombinedParticleMps.Data.X-=1.;
    ++Rows[0][0].Query.World.Value; Reject(); --Rows[0][0].Query.World.Value;
    Rows[1][7].Query.Body=Kind::Coast; Reject(); Rows[1][7].Query.Body=Kind::Channel;
    ++Rows[1][8].Frame.WaterRevision; Reject(); --Rows[1][8].Frame.WaterRevision;
    ++Now.Serial; Reject(); --Now.Serial;
    Now.OriginCm.X+=2000.; Reject(); Now.OriginCm.X-=2000.;
    assert(Run(true,false,2)==Result::Spraying);
}
}
