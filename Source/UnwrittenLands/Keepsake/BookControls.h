#pragma once
#include "Reading.h"

namespace Keepsake
{
// The owner provides contextual commands. No button creates an object,
// changes seat state or mutates an album before an acknowledgement.
enum class Intent { Previous, Next, Work, Alternate, Share, Leave, Count };
enum class Choice { None, Back, Forward, Press, Pause, Resume, Release, MountHere, MoveHere, Offer, Exit };

struct Desk
{
    PageView Page{};
    Stage State{};
    bool Previous{}, Next{}, Ready{}, MayPlace{}, MayInvite{}, Busy{};
    bool operator==(const Desk&) const = default;
};

inline Choice Command(const Desk& D, Intent I)
{
    if (I == Intent::Leave) return Choice::Exit;
    if (!D.Page.Open || !D.Page.Own || D.Busy) return Choice::None;
    switch (I)
    {
    case Intent::Previous: return D.Previous ? Choice::Back : Choice::None;
    case Intent::Next: return D.Next ? Choice::Forward : Choice::None;
    case Intent::Share: return D.MayInvite ? Choice::Offer : Choice::None;
    case Intent::Alternate:
        return D.State == Stage::Pressing || D.State == Stage::Paused ? Choice::Release : Choice::None;
    case Intent::Work:
        switch (D.State)
        {
        case Stage::Loose: return Choice::Press;
        case Stage::Paused: return Choice::Resume;
        case Stage::Pressing: return !D.Ready ? Choice::Pause :
            D.MayPlace ? Choice::MountHere : Choice::None;
        case Stage::Mounted: return D.MayPlace && D.Page.Specimen != Mount::Original ?
            Choice::MoveHere : Choice::None;
        }
        break;
    default: break;
    }
    return Choice::None;
}

inline Intent Focus(const Desk& D, Intent From, int Direction)
{
    constexpr int N = int(Intent::Count);
    if (!Direction)
    {
        // A vanished work action must never put Share or Take out under
        // the same confirm button. Only deliberate navigation selects them.
        if (Command(D,From) != Choice::None) return From;
        if (Command(D,Intent::Next) != Choice::None) return Intent::Next;
        if (Command(D,Intent::Previous) != Choice::None) return Intent::Previous;
        return Intent::Leave;
    }
    int I = int(From);
    for (int Step = 0; Step < N; ++Step)
    {
        I = (I + (Direction < 0 ? N-1 : 1)) % N;
        if (Command(D,Intent(I)) != Choice::None) return Intent(I);
    }
    return Intent::Leave;
}

inline bool WorkRequest(Choice C, const Memory& M, Id OpenPage, Id Operation, Request& Out)
{
    if (!Operation || !OpenPage) return false;
    Action A;
    switch (C)
    {
    case Choice::Press: A = Action::Start; break;
    case Choice::Pause: A = Action::Interrupt; break;
    case Choice::Resume: A = Action::Resume; break;
    case Choice::Release: A = Action::Cancel; break;
    case Choice::MountHere: A = Action::Mount; break;
    case Choice::MoveHere: A = Action::Move; break;
    default: return false;
    }
    Out = {Operation,M.Revision,M.Origin.Book.Owner,M.Origin.Book.Album,M.Origin.Root.Item,
           (A == Action::Mount || A == Action::Move) ? OpenPage : 0,A};
    return true;
}

// Travel is a paper edge across the spread. Retain only the crease during a
// reversal. Previous page content is dropped before the first animated frame.
struct Turn
{
    float Travel = 1.f, Goal = 1.f;
    bool Moving() const { return Travel != Goal; }
    void Begin(int Direction, bool Reduced)
    {
        if (!Direction || Reduced) { Travel = Goal; return; }
        const float End = Direction > 0 ? 0.f : 1.f;
        if (!Moving() || End == Goal) Travel = 1.f - End;
        Goal = End;
    }
    void Advance(float Seconds)
    {
        const float Delta = std::clamp(Seconds,0.f,.26f) / .26f;
        Travel += std::clamp(Goal-Travel,-Delta,Delta);
    }
    float Edge() const { return Travel*Travel*(3.f-2.f*Travel); }
};
}
