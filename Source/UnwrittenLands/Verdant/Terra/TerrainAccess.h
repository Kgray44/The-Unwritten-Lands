#pragma once
#include <memory>

namespace Terra::Valley
{
struct Site;
namespace Terrain
{
// Optional editor trial. No ownership of an island, player, vegetation,
// or water state. Stored only on the new immutable World at publication.
struct Contacts
{
    virtual ~Contacts()=default;
    virtual bool Adjust(double x,double y,Site& site) const=0;
    virtual bool Preserved(double x,double y,double radius) const=0;
    virtual bool Roots(double x,double y,double radius,double grade) const=0;
};
}
}
