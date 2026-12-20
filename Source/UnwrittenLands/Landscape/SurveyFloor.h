#pragma once
#include "../Verdant/Arbor/Brushwood.h"
#include "../Verdant/Arbor/Litter.h"
#include "../Verdant/Biosphere/Vale.h"
#include <algorithm>
#include <array>
#include <cstddef>
#include <type_traits>
#include <iterator>
#include <cstdint>
#include <optional>
#include <span>

// Transport only. The V3 plan owns every choice, pose, hold and rejection.
// Preserve the original row order through registration and GPU readback.
namespace Living::SurveyFloor
{
inline constexpr unsigned Capacity=72;
struct Form
{
    unsigned Code;
    const char* Package;
    int StemClass,NearCm,EndCm;
};
inline constexpr Form Palette[]={
    {114,"Arbor/SM_Brushwood_FiveNeedle",1,3200,4100},
    {314,"Arbor/SM_Brushwood_Goldstem",1,3200,4100},
    {503,"Biosphere/SM_Vale_CopperCurl",3,2400,3200},
    {504,"Biosphere/SM_Vale_ForkedFan",3,2400,3200},
    {401,"Arbor/SM_Litter_MapleCurl",0,1200,1800},
    {403,"Arbor/SM_Litter_BirchGold",0,1200,1800},
    {405,"Arbor/SM_Litter_NeedleCast",0,1200,1800}
};
inline constexpr unsigned Kinds=unsigned(std::size(Palette));

constexpr bool Supported()
{
    for (const auto& f:Palette)
    {
        if (f.StemClass==1)
        {
            const auto* p=Verdant::Arbor::Brushwood::Find(f.Code);
            if (!p || p->StemClass!=1 || !p->Decorative) return false;
        }
        else if (f.StemClass==3)
        {
            const auto* p=Verdant::Biosphere::Vale::Find(f.Code);
            if (!p || p->StemClass!=3) return false;
        }
        else if (f.StemClass || !Verdant::Arbor::Litter::Find(f.Code)) return false;
    }
    return true;
}
static_assert(Supported());

struct Slot
{
    std::uint64_t Id,Parent;
    unsigned Group,Item;
};
struct List
{
    std::array<Slot,Capacity> Ordinal{};
    std::array<unsigned,Kinds> Counts{};
    unsigned Size=0;
};

// Group without sorting, altering poses, clipping excess or rerolling a
// duplicate. The caller distinguishes a legitimate empty stand from failure.
template<class Plant>
std::optional<List> Group(std::span<const Plant> rows)
{
    if (rows.size()>Capacity) return {};
    List list;
    for (const auto& p:rows)
    {
        unsigned k=0;
        while (k<Kinds && p.Code!=Palette[k].Code) ++k;
        if (k==Kinds || !p.Id || !p.Parent || !(p.SupportM>0. && p.RadiusM>0. &&
            p.RadiusM<=1. && p.SupportM<=1.)) return {};
        for (unsigned i=0;i<list.Size;++i) if (list.Ordinal[i].Id==p.Id) return {};
        list.Ordinal[list.Size++]={p.Id,p.Parent,k,list.Counts[k]++};
    }
    return list;
}

// A read returns an optional measured frame. In the native arm omit
// the packed reader entirely. Never furnish a proposal or a GT transform
// as proof of the renderer's independent transform.
template<class Plan,class Key,class Read,class Dry,class Packed=std::nullptr_t>
bool Check(const Plan& plan,const Key& key,const List& list,const Read& read,
           const Dry& dry,const Packed& packed=nullptr)
{
    if (!plan.Current(key) || list.Size>Capacity) return false;
    const auto rows=plan.Read();
    if (rows.size()!=list.Size) return false;
    std::array<unsigned,Kinds> seen{};
    for (unsigned i=0;i<list.Size;++i)
    {
        const auto& s=list.Ordinal[i];
        const auto& p=rows[i];
        if (s.Group>=Kinds || s.Item!=seen[s.Group]++ || s.Id!=p.Id ||
            s.Parent!=p.Parent || Palette[s.Group].Code!=p.Code) return false;
        const auto gt=read(i,s);
        if (!gt) return false;
        if constexpr (std::is_same_v<Packed,std::nullptr_t>)
        {
            if (!plan.Aligned(key,i,s.Id,p.Code,*gt)) return false;
        }
        else
        {
            const auto gpu=packed(i,s);
            if (!gpu || !plan.Validate(key,i,s.Id,p.Code,*gt,*gpu) || !dry(p,*gpu)) return false;
        }
        if (!dry(p,*gt)) return false;
    }
    return seen==list.Counts && plan.Current(key);
}
}
