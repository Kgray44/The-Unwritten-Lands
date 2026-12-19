#pragma once

namespace WayfinderII
{
enum class FitControl
{
    Tab, Category, Variant, Outfit, Preset, Frame, Save, Rename, Replace,
    Undo, Shuffle, Reset, Previous, Discard, Apply, SaveName, CancelName, Light
};
struct FitKey
{
    FitControl Control;
    int Item=-1;
    int Slot=-1;
    bool operator==(const FitKey&) const=default;
};

// Rebuilding after TryOn inserts Rename and Replace. Resolve the actual
// choice again, never the old button index. No destructive fallback.
struct FitFocus
{
    FitKey Wanted;
    int Best=-1;
    int Score=0;
    template<class Choices,class Predicate>
    void Remember(const Choices& Buttons,Predicate HasFocus)
    {
        for (const auto& Choice:Buttons)
            if (HasFocus(Choice)) { Wanted=Choice.Key; break; }
    }
    void Offer(int Index,FitKey Key,bool Chosen,bool Enabled)
    {
        if (!Enabled) return;
        int Rank=0;
        if (Wanted==Key) Rank=6;
        else if (Wanted.Control==Key.Control && Wanted.Slot==Key.Slot &&
            (Key.Control==FitControl::Outfit || Key.Control==FitControl::Preset ||
             Key.Control==FitControl::Variant)) Rank=Chosen ? 5 : 4;
        else if (Chosen && Key.Control==FitControl::Category) Rank=3;
        else if (Key.Control==FitControl::Tab && Chosen) Rank=2;
        else if (Key.Control==FitControl::Save) Rank=Wanted.Control==FitControl::Outfit ? 3 : 1;
        if (Rank>Score) { Score=Rank; Best=Index; }
    }
};

inline bool FitActionCurrent(bool Closed,unsigned long long Version,unsigned long long Painted)
{
    return !Closed && Version==Painted;
}
}
