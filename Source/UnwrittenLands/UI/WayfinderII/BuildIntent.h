#pragma once

#if __has_include("../../Homestead/HomeIntent.h")
#include "../../Homestead/HomeIntent.h"
#else
#include "HomeIntent.h"
#endif

namespace WayfinderII::Workshop
{
// The authority advances its session on the first remove press. An armed
// snapshot alone is never permission to skip the local confirmation step.
template<class Target>
class RemovalChoice
{
    Target Pending{};
    bool Waiting=false;
public:
    void Clear()
    {
        Waiting=false;
        Pending={};
    }
    bool Armed() const { return Waiting; }
    bool Begin(Target Displayed,const Target& Answer)
    {
        Clear();
        if (!Answer.RemovalArmed || Displayed.EditBlock!=EHomeBlock::None ||
            Answer.EditBlock!=EHomeBlock::None || Answer.Session==Displayed.Session) return false;
        Displayed.Session=Answer.Session;
        if (!HomeIntent::SameTarget(Displayed,Answer)) return false;
        Pending=Answer;
        return Waiting=true;
    }
    bool Observe(const Target& Now,bool Visible)
    {
        if (!Waiting) return false;
        if (!Visible || !Now.RemovalArmed || Now.EditBlock!=EHomeBlock::None ||
            !HomeIntent::SameTarget(Pending,Now)) Clear();
        return Waiting;
    }
    bool Consume(const Target& Shown,bool Visible)
    {
        const bool Confirm=Observe(Shown,Visible);
        Clear();
        return Confirm;
    }
};
}
