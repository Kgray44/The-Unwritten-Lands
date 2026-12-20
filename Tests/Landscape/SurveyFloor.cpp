#include "Landscape/SurveyFloor.h"
#include <cassert>
#include <limits>

// Stand-in for the V3 read interface only. Distinct fake measurements
// ensure that an absent upload or a native frame reused as one must fail.
namespace L=Living::SurveyFloor;
struct Plant
{
    std::uint64_t Id,Parent;
    unsigned Code;
    double RadiusM,SupportM;
};
struct Frame {unsigned Ordinal; bool GPU;};
struct Trial
{
    std::span<const Plant> Rows;
    bool Live=true;
    bool Current(int key) const {return key==27 && Live;}
    auto Read() const {return Rows;}
    bool Aligned(int key,unsigned i,std::uint64_t id,unsigned code,Frame x) const
    {
        return Current(key) && Rows[i].Id==id && Rows[i].Code==code && i==x.Ordinal && !x.GPU;
    }
    bool Validate(int key,unsigned i,std::uint64_t id,unsigned code,Frame x,Frame y) const
    {
        return Aligned(key,i,id,code,x) && y.Ordinal==i && y.GPU;
    }
};

int main()
{
    std::array<Plant,L::Capacity+1> plants{};
    for (unsigned i=0;i<plants.size();++i)
        plants[i]={0x52000000ull+i,0x51000001ull,L::Palette[(5*i+2)%L::Kinds].Code,.45,.08};
    const auto first=[&](unsigned n){return std::span<const Plant>(plants.data(),n);};
    const auto native=[](unsigned i,const auto&){return std::optional<Frame>{{i,false}};};
    const auto packed=[](unsigned i,const auto&){return std::optional<Frame>{{i,true}};};
    const auto water=[](const auto&,Frame){return true;};
    for (unsigned n=0;n<=L::Capacity;++n)
    {
        Trial plan{first(n)};
        const auto list=L::Group(plan.Read());
        assert(list && list->Size==n);
        std::array<unsigned,L::Kinds> next{};
        for (unsigned i=0;i<n;++i)
        {
            const auto& s=list->Ordinal[i];
            assert(s.Group==(5*i+2)%L::Kinds && s.Item==next[s.Group]++);
        }
        assert(next==list->Counts);
        assert(L::Check(plan,27,*list,native,water));
        assert(L::Check(plan,27,*list,native,water,packed));
        assert(!L::Check(plan,28,*list,native,water,packed));
        if (!n) continue;
        assert(!L::Check(plan,27,*list,native,water,native));
        auto broken=*list;
        ++broken.Ordinal[n-1].Item;
        assert(!L::Check(plan,27,broken,native,water));
        broken=*list;
        ++broken.Ordinal[n-1].Parent;
        assert(!L::Check(plan,27,broken,native,water));
        const auto missing=[&](unsigned i,const auto& s){
            return i==n-1 ? std::optional<Frame>{} : packed(i,s);
        };
        assert(!L::Check(plan,27,*list,native,water,missing));
        for (bool gpu:{false,true})
        {
            const auto wet=[&](const auto&,Frame f){return f.GPU!=gpu || f.Ordinal!=n-1;};
            assert(!L::Check(plan,27,*list,native,wet,packed));
        }
        const auto revoke=[&](const auto&,Frame f){
            if (!f.GPU && f.Ordinal==n-1) plan.Live=false;
            return true;
        };
        assert(!L::Check(plan,27,*list,native,revoke,packed));
    }
    assert(!L::Group(first(L::Capacity+1)));
    plants[1].Id=plants[0].Id;
    assert(!L::Group(first(2)));
    plants[0].RadiusM=std::numeric_limits<double>::quiet_NaN();
    assert(!L::Group(first(1)));
    plants[0].RadiusM=.4;
    plants[0].Code=518;
    assert(!L::Group(first(1)));
}
