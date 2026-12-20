#pragma once
#include "ProvinceBankLimit.h"
#include "Verdant/Terra/ProvincePassage.h"

namespace Terra::Province::BankProof
{
struct Pair
{
    Audit GroundBed,SectionBed;
};

namespace Detail
{
template<class Section>
struct Packed
{
    const Section& Read;
    std::optional<Triangle> operator()(Upper::Key k,const Triangle& t) const
    {
        const auto a=Passage::Locate(t);
        if (!a) return {};
        const std::optional<Passage::Registered> p=Read(k,*a);
        if (!p || !Passage::Matches(*p,k,t)) return {};
        // Section uses A,C,B. The clipper expects A,B,C.
        const auto& z=p->HeightCm;
        return Triangle{t.X,t.Y,t.Step,.01*z[0],.01*z[2],.01*z[1]};
    }
};
}

// Diagnostic only. Use an immutable registration snapshot, the same current
// key and absolute bounds covering BOTH beds for the entire interval. Read
// must veto replaced parents. Section must verify collision per Passage.
// Never recenter, change pitch, lift a low pad or borrow either successful
// half after a veto. Lane, body, occupancy and boat rights remain external.
template<class Section,class Read,class Current>
std::optional<Pair> InspectRegistered(const Ground& g,Upper::Key k,const B::Request& axis,
    double z,double pitch,const Section& section,const Read& read,const Current& current)
{
    const auto bed=Inspect(g,k,axis,z,pitch,read,current);
    if (!bed) return {};
    const auto packed=Detail::InspectOn(g,k,axis,z,pitch,read,current,Detail::Packed<Section>{section});
    if (!packed || current(k)!=true) return {};
    return Pair{*bed,*packed};
}
}
