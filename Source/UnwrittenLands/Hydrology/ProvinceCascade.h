#pragma once

#include "../Driftwood/FallSheet.h"
#include "../Verdant/Zephyr/FallContact.h"

namespace Confluence::Cascade
{
namespace Sheet=Driftwood::Falls;
namespace Spray=Verdant::Zephyr::Plunge;

// One selected waterfall on a translation-only island. The caller owns the
// two cached rows, world identity, live flow and obstacle checks. Current
// binds all of these and the island transform to this exact presentation.
// Publish must accept the complete sheet before any impact spray is sent.
struct Frame
{
    Sheet::Key Key;
    std::uint64_t Serial;
    double Seconds;
    Sheet::P OriginCm;
};

enum class Outcome { Refused, Surface, Spraying };

template<class Guid,class Native,class Read,class Current,class Publish,class Emit>
Outcome Present(const Terra::Province::Ground& Ground,const Frame Now,const Guid World,
                const Sheet::Feed Flow,Native Eye,double Humidity,
                const Read& Pin,const Current& Live,const Publish& Install,const Emit& Plunge)
{
    using V=Sheet::P;
    if (!Now.Serial || !Now.OriginCm.finite() || !World.IsValid() || !Now.Key.valid() ||
        Now.Key!=Flow.Id || Now.Seconds!=Flow.Seconds || !(Humidity>=0. && Humidity<=1.) ||
        !V{Eye.X,Eye.Y,Eye.Z}.finite() || !Live(Now,World)) return Outcome::Refused;
    const auto Site=Sheet::locate(Ground,Now.Key.Reach,Now.Key.World,Now.Key.WaterRevision,
        [&](double X,double Y,double Z){return Now.OriginCm+V{X,Y,Z}*100.;});
    if (!Site || Site->Id!=Now.Key) return Outcome::Refused;

    // Contact and mesh must come from the same central wet vertex. A
    // nearby pool sample with the right height is insufficient.
    // Pin returns a frozen vertex record with Query and Water from one
    // FIslandSample. Snapshot the centre once even for a scratch-backed reader.
    const auto Centre=Pin(false,Sheet::Across/2);
    const auto& Toe=Centre.Water;
    const auto& Query=Centre.Query;
    const auto Rows=[&](bool Upper,int I)
    {
        if (!Upper && I==Sheet::Across/2) return Centre;
        return Pin(Upper,I);
    };
    if (!Query.Normal.IsSet() || !Query.CombinedParticleMps.IsSet() || !Query.SurfaceM.IsSet())
        return Outcome::Refused;
    const auto Vec=[](const auto& P){return V{P.X,P.Y,P.Z};};
    if (!(std::abs(100.*(*Query.SurfaceM)-Toe.SurfaceZ)<=.01 &&
          (Vec(*Query.Normal)-Vec(Toe.Normal)).length()<=.00001 &&
          (Vec(*Query.CombinedParticleMps)*100.-Vec(Toe.ParticleVelocity)).length()<=.01))
        return Outcome::Refused;

    Sheet::Sheet Mesh;
    Outcome Result=Outcome::Refused;
    const auto Accept=[&](double Time,Native View,Native Lip,Native Hit,Native Velocity,
                          double Rate,double Moisture,const auto& Pool)
    {
        const auto Metres=[](V P){return Spray::Point{P.X*.01,P.Y*.01,P.Z*.01};};
        const auto N=Vec(Pool.Normal);
        const Spray::Strike Strike{Now.Key.Terrain,Now.Serial,Now.Key.Reach,Site->Upper,Site->Lower,
            Metres(Vec(Lip)-Now.OriginCm),Metres(Vec(Hit)-Now.OriginCm),Metres(Vec(Velocity)),
            Rate,Moisture,(Pool.SurfaceZ-Now.OriginCm.Z)*.01,{N.X,N.Y,N.Z},
            Metres(Vec(Pool.ParticleVelocity)),Flow.LipWet,Flow.PoolWet,Pool.IsCreek};
        if (!Spray::FromFall(Ground,Now.Serial,Strike) || !Live(Now,World) ||
            !Install(Now,Mesh)) return;
        Result=Outcome::Surface;
        // Native Spindrift expects world cm. Never displace a velocity or
        // start another plume at the downstream pool station.
        if (Live(Now,World) && Plunge(Time,View,Lip,Hit,Velocity,Rate,Moisture,Pool)>0)
            Result=Outcome::Spraying;
    };
    if (!Sheet::presentWet(*Site,Now.Key,Now.Seconds,Flow,Toe,Mesh,Eye,Humidity,Accept,World,Rows))
        return Outcome::Refused;
    return Result;
}
}
