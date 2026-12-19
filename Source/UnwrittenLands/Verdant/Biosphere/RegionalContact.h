#pragma once
#include "Succession.h"
#include <limits>

namespace Verdant::Biosphere::Regional
{
// Dynamic water safety is a final veto on the prepared transaction.
// It never changes the score, stable slot, eligibility of neighbours or
// the owner's edit record. A missing sample and known water are distinct.
enum class Admission { Ready, Missing, Wet, Ground, Stale, Profile };
struct Contact
{
    double Z,Grade;
    bool Dry;
};

template<class Probe>
Admission CheckDisk(double x,double y,double z,double radius,double tolerance,double maxGrade,
                    const Probe& sample)
{
    const auto at=[&](double u,double v,double limit){
        const auto q=sample(u,v);
        if (!q || !std::isfinite(q->Z) || !(q->Grade>=0. && std::isfinite(q->Grade))) return Admission::Missing;
        if (!q->Dry) return Admission::Wet;
        return std::abs(q->Z-z)<=limit && q->Grade<=maxGrade ? Admission::Ready : Admission::Ground;
    };
    const auto center=at(x,y,.01);
    if (center!=Admission::Ready) return center;
    for (int k=0;k<8;++k)
    {
        const double angle=k*.7853981633974483;
        const auto rim=at(x+radius*std::cos(angle),y+radius*std::sin(angle),tolerance);
        if (rim!=Admission::Ready) return rim;
    }
    return Admission::Ready;
}

// Extra guard on top of the immutable full-disk masks, never a substitute
// for support. Use the same anchor and scale as the original proposal.
template<class Probe>
Admission Check(const Tree& p,const Probe& sample)
{
    const auto* f=LibraryTree::Find(p.Form);
    if (!f || f->Intent!=p.Intent || f->Class!=p.Class || p.Intent==Collision::RequiresAuthority ||
        p.Id!=TrunkId(p.I,p.J) || !(p.Scale>=f->MinScale && p.Scale<=f->MaxScale) ||
        p.Root!=p.Scale*f->RootM || p.Crown!=p.Scale*f->CrownM || p.Relief!=p.Scale*f->ReliefM ||
        p.Grade!=f->MaxGrade || p.Radius!=p.Scale*f->TrunkRadiusM || p.Height!=p.Scale*f->TrunkHeightM)
        return Admission::Profile;
    return CheckDisk(p.X,p.Y,p.Z,p.Root,p.Relief,p.Grade,sample);
}

template<class Probe>
Admission Check(const Plant& p,const Probe& sample)
{
    // The stock seat already tested support and fit on the root pad.
    // At the outer vegetation spacing ring only test dry coverage.
    if (int(p.Kind)<0 || int(p.Kind)>=SpeciesCount || !(p.Space>=p.Pad && p.Pad>0.)) return Admission::Profile;
    constexpr double any=std::numeric_limits<double>::max();
    return CheckDisk(p.X,p.Y,p.Z,p.Space,any,any,sample);
}
}
