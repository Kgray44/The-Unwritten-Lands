#pragma once
#include "Valley.h"
#include "../../CoastDischarge.h"

namespace Terra::Valley::Arrival
{
// Bounded preflight for Core's NEW solo trials. This does not admit a
// save, select a different seed, or change the meaning of recipe 8.
struct Trial
{
    Coast::U32 Seed,Digest;
    int CoursePoints,FittedPoints,Sections,AreaM2;
    double OutletM3s; // regression bound for this exact supported-stone trial
};
inline constexpr Trial Candidates[]={
    {1166u,0x13780f7cu,46,130,595,84064,.51519402},
    {31u,  0xd18624afu,47,129,590,65600,.56369600},
    {109u, 0x0aeba0a3u,49,137,630,125824,.38030235}
};

inline constexpr const Trial* Find(const Coast::Field& field,int version)
{
    if (version!=Recipe || field.Radius!=Half || field.Relief!=84.) return nullptr;
    for (const auto& t:Candidates) if (t.Seed==field.Seed) return &t;
    return nullptr;
}

inline constexpr bool Matches(const Coast::Field& field,int version,Coast::U32 producer,Coast::U32 digest)
{
    const auto* t=Find(field,version);
    return t && producer==CoveRevision && digest==t->Digest;
}

struct Passage
{
    double OriginM,WalkEndM;
    double LowestM,HighestM,MaxGrade;
    double BankClearanceM;
    double SpringM3s,OutletM3s;
    bool operator==(const Passage&) const=default;
};

// The complete 4 m cells touch all eight inland starts, the +X walk,
// the lateral waymark at (47.718,3.463) and the 8.84 m continuation.
// Also enclose the 44 cm capsule radius. Core still traces and sweeps
// against the live stand, actual capsule, water and authored objects.
inline constexpr int West=-8,East=60,South=-4,North=4;
inline constexpr int NodeAt(int x,int y){return Index(128+x/Step,128+y/Step);}

namespace Checks
{
inline bool Strip(const World& w,Passage& p)
{
    p.OriginM=.01*w.HeightCm(NodeAt(0,0));
    p.WalkEndM=.01*w.HeightCm(NodeAt(48,0));
    p.HighestM=p.LowestM=p.OriginM;
    for (int y=South;y<North;y+=Step)
    for (int x=West;x<East;x+=Step)
    {
        const int k=NodeAt(x,y);
        for (int n:{k,k+Width+1})
        {
            const double z=w.HeightCm(n);
            p.LowestM=std::min(p.LowestM,z*.01);
            p.HighestM=std::max(p.HighestM,z*.01);
            p.MaxGrade=std::max(p.MaxGrade,
                std::hypot(w.HeightCm(k+1)-z,w.HeightCm(k+Width)-z)/(100.*Step));
        }
    }
    // Include the two corners that are never a triangle's right angle.
    for (int n:{NodeAt(West,North),NodeAt(East,South)})
    {
        p.LowestM=std::min(p.LowestM,w.HeightCm(n)*.01);
        p.HighestM=std::max(p.HighestM,w.HeightCm(n)*.01);
    }
    // Water.cpp's inland threshold, Landing's 20 m trace and .85 normal,
    // plus a conservative vertical bound over the entire capsule disk.
    return p.LowestM>1.2 && p.HighestM<20. && 1./std::hypot(1.,p.MaxGrade)>=.85 &&
        .44*p.MaxGrade<1.12-1.;
}

inline bool Drainage(const World& w,const Trial& trial)
{
    if (w.Course.Count!=trial.CoursePoints) return false;
    auto digest=Coast::Scramble(w.Field.Seed^Recipe);
    for (const auto& n:w.Nodes) digest=Coast::Scramble(digest^Coast::U32(n.Cm));
    if (digest!=trial.Digest) return false;
    const auto height=[&](int k){return w.HeightCm(k);};
    const auto path=Coast::TraceCreek(w.Field,DrainageVersion,true,height);
    if (path.Count!=w.Course.Count) return false;
    for (int i=0;i<path.Count;++i)
    {
        const auto& a=path.Points[i];
        const auto& b=w.Course.Points[i];
        if (a.Index!=b.Index || a.Fraction!=b.Fraction || a.DistanceM!=b.DistanceM) return false;
        if (i && w.Nodes[path.Points[i-1].Index].Receiver!=a.Index) return false;
    }
    return w.Nodes[path.Points[path.Count-2].Index].AreaM2==trial.AreaM2;
}

// A matching outlet does not prove that the signed profile was fitted
// around the rock. Verify only sections within ChannelRock::Divert reach.
// Use the original Coast sampler, including its signed return currents.
inline bool Obstacle(const World& w,const Coast::Rill& river,const Coast::Discharge& q)
{
    const auto& rock=river.Rocks.front();
    const auto ground=[&](double x,double y)
    {
        const auto f=Coast::RillFace(x/Step,y/Step);
        const int k=Index(f.X+128,f.Y+128);
        return .01*f.At(w.HeightCm(k),w.HeightCm(k+f.Step),w.HeightCm(k+Width*f.Step));
    };
    int checked=0;
    for (int k=0;k<q.End*q.Subdivisions;++k)
    {
        const int i=k/q.Subdivisions;
        const double u=double(k%q.Subdivisions)/q.Subdivisions;
        const auto& a=river.Path[i];
        const auto& b=river.Path[i+1];
        const double range=3.6*std::max(rock.A,rock.B)+Coast::Mix(river.Width[i],river.Width[i+1],u)+.1;
        const double dx=Coast::Mix(a.X,b.X,u)-rock.X,dy=Coast::Mix(a.Y,b.Y,u)-rock.Y;
        if (dx*dx+dy*dy>range*range) continue;
        const auto section=Coast::Discharge::Sample(w.Field,river,ground,i,u);
        const double flux=section.Flow(q.Gains[k])*q.VelocityUnit;
        if (!(std::abs(flux-q.Supply[k])<.0001)) return false;
        ++checked;
    }
    return checked>0;
}

inline bool Fitted(const World& w,const Trial& t,const Coast::Rill& river,
                   const Coast::Discharge& budget,Passage& p)
{
    if (river.Count!=t.FittedPoints || river.Cell!=Step || river.Pitch!=.25 ||
        !river.Shelves || !river.SmoothBed || river.Rocks.size()!=1 ||
        budget.End!=t.Sections/Coast::Discharge::Subdivisions || budget.Supply.size()!=size_t(t.Sections) ||
        budget.AreaM2!=t.AreaM2 || budget.Spring!=budget.Supply.front() ||
        budget.Rate!=budget.Supply.back() || !(budget.Spring>0. && budget.Rate>budget.Spring &&
        std::isfinite(budget.Rate))) return false;
    // Do not admit the open-channel retry in place of a supported stone.
    const auto& rock=river.Rocks.front();
    if (!(std::isfinite(rock.X+rock.Y+rock.Top+rock.A+rock.B) && rock.A>=.12 && rock.B>=.12 &&
        std::abs(std::hypot(rock.U,rock.V)-1.)<1.e-6 &&
        std::abs(budget.Rate-t.OutletM3s)<.0001 && budget.VelocityUnit==1.8)) return false;
    double last=0.;
    for (int i=0;i<t.Sections;++i)
    {
        const double q=budget.Supply[i];
        if (!(q>=last && std::isfinite(q) && budget.Gains[i]>0. && std::isfinite(budget.Gains[i])))
            return false;
        last=q;
    }
    const auto& source=w.Course.Points[0];
    const auto& tip=w.Course.Points[t.CoursePoints-1];
    const auto& before=w.Course.Points[t.CoursePoints-2];
    const auto& mouth=river.Path[river.Count-1];
    if (river.Path[0].X!=X(source.Index) || river.Path[0].Y!=Y(source.Index) ||
        !(std::abs(mouth.X-Coast::Mix(X(before.Index),X(tip.Index),tip.Fraction))<1.e-7 &&
          std::abs(mouth.Y-Coast::Mix(Y(before.Index),Y(tip.Index),tip.Fraction))<1.e-7 &&
          std::abs(mouth.Z)<1.e-7)) return false;

    p.BankClearanceM=Half;
    for (int i=0;i<river.Count;++i)
    {
        const auto& b=river.Path[i];
        if (!(std::abs(b.X)<480. && std::abs(b.Y)<480. && std::isfinite(b.Z) &&
            std::isfinite(b.Along) && river.Width[i]>0. && river.Width[i]<=Coast::Rill::MaxWidth &&
            river.Apron[i]>=0. && std::isfinite(river.Apron[i]))) return false;
        if (!i) continue;
        const auto& a=river.Path[i-1];
        const double length=std::hypot(b.X-a.X,b.Y-a.Y);
        if (!(length>.01 && std::abs(length-(b.Along-a.Along))<1.e-7 && a.Z>=b.Z)) return false;
        // Enclose the exact BuildCreek padded rectangles and a whole
        // coarse cell for their boundary. Check the worst 24 tidal
        // steps in any direction before Core appends the actual tail.
        const double pad=std::max(river.Width[i-1],river.Width[i])+.09+
            std::min(3.,1.54*std::max(river.Apron[i-1],river.Apron[i])+.11)+1.36+river.Pitch+Step;
        const double dx=std::max(std::min(a.X,b.X)-East,West-std::max(a.X,b.X));
        const double dy=std::max(std::min(a.Y,b.Y)-North,South-std::max(a.Y,b.Y));
        p.BankClearanceM=std::min(p.BankClearanceM,std::max(dx,dy)-pad);
    }
    const double pad=Coast::Rill::MaxWidth+.09+3.+1.36+river.Pitch+Step;
    const double dx=std::max({West-mouth.X-pad,mouth.X-East-pad,0.});
    const double dy=std::max({South-mouth.Y-pad,mouth.Y-North-pad,0.});
    if (!(p.BankClearanceM>0. && std::hypot(dx,dy)>24.*1.25)) return false;
    p.SpringM3s=budget.Spring;
    p.OutletM3s=budget.Rate;
    return Obstacle(w,river,budget);
}
}

// Call on the existing terrain and signed fit just before BuildCreek
// extends the tidal outlet. Keep the native collision/occupancy checks.
// No retained world, additional solve or allocation on this path.
inline std::optional<Passage> Inspect(const Coast::Field& field,int version,const World& w,
                                     const Coast::Rill& river,const Coast::Discharge& budget)
{
    const auto* trial=Find(field,version);
    if (!trial || w.Field.Seed!=field.Seed || w.Field.Radius!=field.Radius ||
        w.Field.Relief!=field.Relief || !w.Valid() || w.Producer!=CoveRevision || w.Digest!=trial->Digest)
        return {};
    Passage p{};
    if (!Checks::Drainage(w,*trial) || !Checks::Strip(w,p) || !Checks::Fitted(w,*trial,river,budget,p))
        return {};
    return p;
}
}
