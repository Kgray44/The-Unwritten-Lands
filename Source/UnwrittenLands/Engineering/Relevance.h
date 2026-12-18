#pragma once

#include "Machine.h"
#if __has_include("Performance/Perception/Expansion.h")
#include "Performance/Perception/Expansion.h"

namespace Ingenuity
{
// Optional O11 bridge. Owner resolves the world epoch and complete device
// GUID, then supplies a conservative world-space bound including stroke and
// attachments. No observer decision is an input to Machine::Advance.
inline Unwritten::Perception::Expansion::FSubject Subject(
    const Machine& M, Unwritten::Perception::Expansion::FRevision Key,
    Unwritten::Perception::FBounds Metres, bool Connected, bool Editing, bool Committed)
{
    using namespace Unwritten::Perception::Expansion;
    FSubject S;
    S.Key=Key;
    S.Kind=ESubject::Machinery;
    S.Bounds=Metres;
    S.State.Known=Key.Valid() && Metres.Valid() && M.Valid();
    S.State.Connected=Connected;
    S.State.Moving=M.Speed>0. || M.Meter.Electric.MotorJ>0.;
    S.State.Editing=Editing;
    S.State.EventDue=M.Wind || M.Debt>=M.Step;
    S.State.Committed=Committed;
    S.State.MayAdvanceAbstractly=S.State.Known && !Connected && !Editing && M.Quiet();
    S.State.Sleeping=S.State.MayAdvanceAbstractly;
    S.State.CollisionRequired=M.Parts>0;
    return S;
}
}
#endif
