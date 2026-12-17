#pragma once

namespace Unwritten::Meadow
{
// The largest legal retention disk has radius 62 + 19 m. Its disjoint
// 12 m squares fit inside radius 81 + sqrt(72) m, under 175 tile areas.
// Include empty tiles in the cap. Nothing here applies to collision.
inline constexpr int MaxResident = 176;
inline constexpr int MaxAdds = 4;
inline constexpr int MaxRetires = 4;
inline constexpr double TimeUs = 1500.;

struct FWork
{
    int Added = 0, Retired = 0;
    double AddUs = 0., RetireUs = 0., MaxAddUs = 0., MaxRetireUs = 0.;

    void AddedIn(double Duration)
    {
        ++Added;
        AddUs += Duration;
        if (Duration > MaxAddUs) MaxAddUs = Duration;
    }

    void RetiredIn(double Duration)
    {
        ++Retired;
        RetireUs += Duration;
        if (Duration > MaxRetireUs) MaxRetireUs = Duration;
    }
};

// Game thread only. The caller recomputes both sets from the latest view.
// Unissued operations never hold actor, component or iterator references.
// Clock returns elapsed microseconds measured from before the visibility scan.
template<class Clock, class AddOne, class RemoveOne>
FWork Advance(int Resident, int Incoming, int Outgoing, Clock Elapsed, AddOne Add, RemoveOne Remove)
{
    FWork Work;
    while (true)
    {
        const double Start = Elapsed();
        if (!(Start >= 0. && Start < TimeUs)) break;
        // Use only samples from this update. A costly operation cannot
        // suppress the next tick's first attempt or predict another world.
        const bool CanAdd = Work.Added < Incoming && Work.Added < MaxAdds && Resident < MaxResident
            && Start + Work.MaxAddUs <= TimeUs;
        const double RetireEstimate = Work.Retired ? Work.MaxRetireUs : .5 * Work.MaxAddUs;
        const bool CanRemove = Work.Retired < Outgoing && Work.Retired < MaxRetires
            && Start + RetireEstimate <= TimeUs;
        if (!CanAdd && !CanRemove) break;
        // Prioritize missing visible tiles, reclaim first at capacity. Reserve
        // half a measured addition for the first removal when its cost is unknown.
        if (CanAdd)
        {
            Add(Work.Added);
            Work.AddedIn(Elapsed() - Start);
            ++Resident;
        }
        else
        {
            Remove(Work.Retired);
            Work.RetiredIn(Elapsed() - Start);
            --Resident;
        }
    }
    return Work;
}
}
