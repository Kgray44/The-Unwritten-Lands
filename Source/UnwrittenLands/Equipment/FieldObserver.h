#pragma once

#include "../Wildlife/LivingWilds.h"
#include "CollisionQueryParams.h"

namespace FieldKit
{
// Use only the current presentation. Neither slot nor model/LOD identifies a
// member. A valid 32-bit member can be zero, repeat in another species or
// collide within one species. Never break a collision by array order.
inline const FWildSubject* UniqueSubject(TConstArrayView<FWildSubject> Subjects,
                                         const FGuid& World,uint32 Member,FName Species,
                                         bool* TemporarilyMissing=nullptr)
{
    if (TemporarilyMissing) *TemporarilyMissing=false;
    if (!World.IsValid() || Species.IsNone()) return nullptr;
    const FWildSubject* Found=nullptr;
    for (const auto& Body : Subjects)
    {
        if (Body.Id!=Member || Body.Species!=Species || Body.World!=World) continue;
        if (Found) return nullptr;
        Found=&Body;
    }
    // An empty presentation can be a single dropped LOD update. Do not
    // grant this grace to a duplicate key or a known world transition.
    if (TemporarilyMissing && !Found)
        *TemporarilyMissing=Subjects.IsEmpty() || Subjects[0].World==World;
    return Found;
}

// Track retention already has an identity. Fresh autofocus and manual
// guidance must not choose by the current display order of the animals.
struct SubjectChoice
{
    const FWildSubject* Pick=nullptr;
    double Depth=0.;
    bool Tied=false;

    bool Consider(const FWildSubject& Animal,double Along)
    {
        if (!(Along>=30. && Along<=25000.) || (Pick && Along>Depth)) return false;
        Tied=Pick && Along==Depth;
        Pick=&Animal;
        Depth=Along;
        return !Tied;
    }
    const FWildSubject* Resolve(TConstArrayView<FWildSubject> Subjects) const
    {
        if (!Pick || Tied || UniqueSubject(Subjects,Pick->World,Pick->Id,Pick->Species)!=Pick)
            return nullptr;
        return Pick;
    }
};

// Use the presenter's own visibility test, ignoring the photographer.
inline bool VisibleMember(const UWildlifeWorld& Wild,const FVector& Eye,
                          const FWildSubject& Body,const AActor* Owner)
{
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(FieldWildlife),true,Owner);
    FWildSubject Front{};
    return Wild.Observe(Eye,Body.Center-Eye,Front,Query) && Front.World==Body.World &&
        Front.Id==Body.Id && Front.Species==Body.Species;
}
}
