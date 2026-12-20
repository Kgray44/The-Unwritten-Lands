#pragma once
#include "FallSheet.h"

// Per-existing-wet-vertex attributes for the receiving side of a sheet.
// No mesh or per-vertex water queries. Reuse the owner's resolved pool
// surface and stop at the first dry/disconnected edge on each strand.
namespace Driftwood::Falls
{
struct PoolPoint
{
    P PositionCm;
    double DepthM{};
    std::optional<P> SurfaceMps; // horizontal transport, never wave velocity
    std::optional<P> MeanMps;    // diagnostic only, not a texture velocity
    bool LinkedWet{};
};
struct Texture
{
    P OffsetM[2]{};
    double Mix{},Foam{};
    std::optional<double> Froude;
    bool JumpCandidate{};
};

struct PoolStroke
{
    struct Lane
    {
        P OffsetM[2]{};
        P PreviousMps{};
        bool Valid=false;
    };
    Key Id{};
    double Last=-1.;
    Lane History[Columns]{};

    // A history of upstream brightness per existing wet connection.
    // Record distances carried down the segment, never a water mass or
    // reservoir. Opposing flow moves the detail back toward the impact
    // but cannot feed new impact light down this strand. Old light fades.
    struct Trail
    {
        struct Mark {double Time,Metres,Brightness;};
        static constexpr int Capacity=64;
        std::array<Mark,Capacity> Marks{};
        int First=0,Count=0;
        double Travel=0.,Prior=0.,Born=0.;
        const Mark& at(int n) const {return Marks[(First+n)%Capacity];}

        double receive(double now,double dt,double speed,double step,double light)
        {
            if (!Count)
            {
                // Do not interpolate across the initial empty interval.
                if (!(light>0.)) return 0.;
                Travel=0.;
                Born=now;
            }
            else Travel+=.5*(Prior+speed)*dt;
            Prior=speed;
            const Mark live{now,Travel,light};
            // At most 25 persistent taps per second. Keep the current end
            // sample for sub-frame interpolation even when it is not stored.
            if (!Count || now-at(Count-1).Time>=.04)
            {
                if (Count==Capacity) { First=(First+1)%Capacity;--Count; }
                Marks[(First+Count)%Capacity]=live;
                ++Count;
            }
            else if (now==at(Count-1).Time) Marks[(First+Count-1)%Capacity]=live;
            const double target=Travel-step;
            if (target<at(0).Metres) return 0.;
            int lo=0,hi=Count;
            while (lo+1<hi)
            {
                const int mid=(lo+hi)/2;
                if (at(mid).Metres<=target) lo=mid;
                else hi=mid;
            }
            const Mark& a=at(lo);
            const Mark& b=hi==Count ? live:at(hi);
            if (!(b.Metres>a.Metres)) return 0.;
            const double u=(target-a.Metres)/(b.Metres-a.Metres);
            const double issued=a.Time+u*(b.Time-a.Time);
            const double age=now-issued;
            const double value=a.Brightness+u*(b.Brightness-a.Brightness);
            // Fade the very first arrival and finish before history expires.
            return value*ramp(0.,.08,issued-Born)*(1.-ramp(1.85,2.35,age))*
                std::exp(-.42*step-.59*age);
        }
    };
    Trail Trails[Columns]{};
    int Index=-1;
    void clear()
    {
        Id={};
        Index=-1;
        Last=-1.;
        for (auto& lane:History) lane.Valid=false;
        for (auto& trail:Trails) trail.Count=0;
    }

    // Two overlapping flow coordinates. Reset a coordinate only as its
    // blend weight passes through zero. Integrate signed U,V in seconds,
    // keeping the phase when the discharge changes or flow reverses.
    static constexpr double Cycle=.8;
    static void drift(Lane& lane,double before,double now,P velocity)
    {
        if (!lane.Valid || now<before || now-before>.25)
        {
            lane={};
            lane.Valid=true;
        }
        else if (now>before)
        {
            const double dt=now-before;
            for (int j=0;j<2;++j)
            {
                // Slot zero is visible at phase zero and resets at half.
                const double start=j==0 ? .5:0.;
                const double interval=std::floor(now/Cycle-start);
                const bool crossed=interval>std::floor(before/Cycle-start);
                const double boundary=(interval+start)*Cycle;
                const double span=crossed ? std::clamp(now-boundary,0.,dt):dt;
                const P initial=blend(velocity,lane.PreviousMps,span/dt);
                if (crossed) lane.OffsetM[j]={};
                lane.OffsetM[j]=lane.OffsetM[j]-(initial+velocity)*(.5*span);
            }
        }
        lane.PreviousMps=velocity;
    }

    // A single strand cell for each column at one existing pool row.
    // Store one PoolStroke per row. Upstream points to the preceding row
    // in this same call sequence. First row touches the sheet toe exactly.
    struct Row
    {
        Key Id{};
        double Time=-1.;
        int Index=0;
        struct Cell
        {
            Texture Film{};
            P PositionCm{};
            double DepthM{},DistanceM{};
            bool Valid=false;
        };
        std::array<Cell,Columns> Cells{};
    };
    struct Water
    {
        Key Id{};
        double Seconds=-1.;
        std::array<PoolPoint,Columns> Cells{};
    };

    // The sheet and pool must be produced for this same active key and time.
    // Advance each row once in order. A duplicate call leaves history intact.
    bool paint(const Key& key,double now,const Feed& f,const Sheet& sheet,
               const Water& wet,const Row* upstream,Row& out)
    {
        if (upstream==&out) return false;
        if (!key.valid() || f.Id!=key || now!=f.Seconds || !std::isfinite(now) || now<0. ||
            !sheet.Ready || sheet.Source!=key || sheet.Seconds!=now ||
            wet.Id!=key || wet.Seconds!=now || !(sheet.NormalWattsPerM>0.) ||
            (upstream && (upstream->Id!=key || upstream->Time!=now || upstream->Index<0 || upstream->Index>=11)))
        { out={};clear();return false; }
        const int index=upstream ? upstream->Index+1:0;
        if (Id!=key || now<Last || now-Last>.25 || index!=Index) clear();
        out={};
        Id=out.Id=key;
        out.Time=now;
        Index=out.Index=index;
        // A second material pass may see a newly disconnected lane.
        // Always recheck wetness but never accumulate the frame twice.
        const double phase=now/Cycle-std::floor(now/Cycle);
        const double mix=.5-.5*std::cos(6.283185307179586*phase);
        bool any=false;
        for (int i=0;i<Columns;++i)
        {
            const auto& p=wet.Cells[i];
            auto& history=History[i];
            const auto& toe=sheet.Vertices[Down*Columns+i];
            const auto* prev=upstream ? &upstream->Cells[i]:nullptr;
            const P delta=p.PositionCm-(prev ? prev->PositionCm:toe.PositionCm);
            const double step=delta.length()*.01;
            if (!p.LinkedWet || !(p.DepthM>.005 && p.DepthM<=500.) || !p.PositionCm.finite() ||
                !p.SurfaceMps || !p.SurfaceMps->finite() || std::abs(p.SurfaceMps->Z)>1.e-6 ||
                !(p.SurfaceMps->length()<=25.) || (!prev && step>.000001) ||
                (prev && (!prev->Valid || !(step>0. && step<=1.))))
            { history.Valid=false; Trails[i].Count=0; continue; }
            auto& cell=out.Cells[i];
            cell.DistanceM=step+(prev ? prev->DistanceM:0.);
            if (cell.DistanceM>=6.) {history.Valid=false; Trails[i].Count=0;continue;}
            cell.PositionCm=p.PositionCm;
            cell.DepthM=p.DepthM;
            cell.Valid=true;
            any=true;
            drift(history,Last,now,*p.SurfaceMps);
            auto& film=cell.Film;
            for (int band=0;band<2;++band) film.OffsetM[band]=history.OffsetM[band];
            film.Mix=mix;
            // Keep the exact sheet toe. Downstream sampling follows
            // local surface transport, independent of the mean speed.
            const P course=prev ? delta:f.Impact.centre()-f.Lip.centre();
            const double run=std::hypot(course.X,course.Y);
            const P axis=run>.01 ? P{course.X/run,course.Y/run,0.}:P{};
            const double carry=std::max(0.,p.SurfaceMps->dot(axis));
            film.Foam=prev ? Trails[i].receive(now,now-Last,carry,step,prev->Film.Foam)
                             *(1.-ramp(4.5,6.,cell.DistanceM)):toe.Foam;
            if (p.MeanMps && p.MeanMps->finite() && std::abs(p.MeanMps->Z)<1.e-6 &&
                p.MeanMps->length()<=25. && run>.01)
            {
                film.Froude=p.MeanMps->dot(axis)/std::sqrt(9.81*p.DepthM);
                // Diagnostic only. A depth increase and regime change
                // alone do not establish a hydraulic jump.
                film.JumpCandidate=prev && prev->Film.Froude && *prev->Film.Froude>1. &&
                    *film.Froude>0. && *film.Froude<1. && p.DepthM>prev->DepthM;
            }
        }
        Last=now;
        return any;
    }
};
}
