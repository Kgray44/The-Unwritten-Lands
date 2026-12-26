#pragma once
#include <algorithm>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace CompassNative::PrimaryBinding
{
// The existing Horizon writer can perform one primary binding write or one
// two-action swap atomically. Pure planning prevents accidental side effects
// on a different action before calling that writer; native owner still validates
// actual physical keys and the protected recovery/system keys.
struct Mapping {std::string Action,Physical;};
struct Plan {bool Valid=false;std::string Reason;std::optional<Mapping> Write;};
inline Plan Reject(std::string Why){return {false,std::move(Why),std::nullopt};}
inline Plan Make(const std::vector<Mapping>& Current,const std::vector<Mapping>& Requested)
{
    if(Current.empty()||Requested.empty()||Requested.size()>2)
        return Reject("Apply one binding or one explicit two-key swap at a time.");
    std::map<std::string,std::string> ByAction,ByPhysical;
    for(const auto& P:Current)
        if(P.Action.empty()||P.Physical.empty()||!ByAction.emplace(P.Action,P.Physical).second||!ByPhysical.emplace(P.Physical,P.Action).second)
            return Reject("Current owner keymap is not a unique primary mapping. Restore it in the native binding page.");
    std::set<std::string> Actions,Physical;
    std::vector<Mapping> Changed;
    for(const auto& R:Requested)
    {
        auto I=ByAction.find(R.Action);
        if(I==ByAction.end()||R.Physical.empty()||!Actions.insert(R.Action).second)
            return Reject("Unknown or duplicate binding action.");
        if(!Physical.insert(R.Physical).second)return Reject("Two actions would use the same physical key.");
        if(I->second!=R.Physical)Changed.push_back(R);
    }
    if(Changed.empty())return {true,{},std::nullopt};
    if(Changed.size()==1)
    {
        auto I=ByPhysical.find(Changed.front().Physical);
        if(I!=ByPhysical.end()&&I->second!=Changed.front().Action)
            return Reject("That key belongs to another action. Use native capture to confirm a swap.");
    }
    else if(Changed[0].Physical!=ByAction.at(Changed[1].Action)||Changed[1].Physical!=ByAction.at(Changed[0].Action))
        return Reject("Apply independent changes separately; the owner can atomically confirm one swap only.");
    return {true,{},Changed.front()};
}
}
