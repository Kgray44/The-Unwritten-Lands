#pragma once
#include "Verdant/Arbor/SpurGrove.h"
#include <cstdio>
#include <cstring>

// Paired offline check for the real retained SurveyGrove. No alternate
// population solver, terrain or runtime instrumentation. Call before unload.
namespace Verdant::Arbor::RiverProbe
{
namespace S=SpurGrove;
namespace T=TreeModel;
namespace R=RiverSpruce;

inline bool Same(T::Point a,T::Point b)
{
    return a.X==b.X && a.Y==b.Y && a.Z==b.Z;
}

inline bool Inside(const T::Vertex& v)
{
    for (float f:std::bit_cast<std::array<float,15>>(v))
        if (!T::Seed::Finite(f)) return false;
    const bool moving=v.A>0.f || v.Z>=435.f;
    const double r=std::hypot(double(v.X),double(v.Y))+(moving ? 49.5 : 0.);
    return v.A>=0.f && v.A<=1.f && r<=291. && v.Z>=-85.f &&
        v.Z+(moving ? 8. : 0.)<=1124. &&
        (!moving || (v.Z-8.>=147. && v.Z-8.>=.52*r+2.));
}

template<class Gate>
bool Compare(const S::V::Window& area,const Gate& gate,const S::L::Roster& owner,std::size_t i)
{
    const auto a=S::Bind(area,gate,S::Art::Full);
    const auto b=S::Bind(area,gate,S::Art::River);
    if (!a || !b || a->Signature!=b->Signature || *a==*b) return false;
    const auto batch=owner.Read();
    if (!batch.Binding(i)) return false;
    const auto& row=batch.Rows[i];
    const auto* plan=batch.SpruceAt(i);
    unsigned changed=0;
    double strength=0.;
    if (plan && row.Bank)
    {
        const auto opening=R::Read(gate.Land,row.Tree.X,row.Tree.Y,*plan);
        if (!opening) return false;
        strength=opening->Release;
        const auto before=GrowthHistory::Grow(*plan);
        auto after=before;
        changed=R::Release(after,*plan,*opening);
        if (before.Count!=after.Count || before.Fork!=after.Fork ||
            before.Snapped!=after.Snapped || before.Dead!=after.Dead) return false;
        unsigned moved=0;
        for (unsigned j=0;j<before.Count;++j)
        {
            const auto& p=before.Arms[j];
            const auto& q=after.Arms[j];
            if (p.Bud!=q.Bud || p.Parent!=q.Parent || p.Lost!=q.Lost || p.Reach!=q.Reach ||
                !Same(p.P[0],q.P[0]) || !Same(p.P[1],q.P[1]) ||
                (p.P[4].Z<424.)!=(q.P[4].Z<424.)) return false;
            if (!Same(p.P[4],q.P[4]))
            {
                if (p.Lost || p.Parent || p.P[0].Z>=535. ||
                    T::Growth::Dot(q.P[4]-p.P[4],opening->Local)<=0.) return false;
                ++moved;
            }
        }
        if (moved!=changed) return false;
    }
    T::Mesh control,trial;
    for (unsigned level=0;level<4;++level)
    {
        const auto old=S::Emit(area,gate,*a,owner,i,level,control);
        const auto next=S::Emit(area,gate,*b,owner,i,level,trial);
        if (!old || !next || old->Material!=next->Material || old->Phase!=next->Phase ||
            control.Id!=trial.Id || control.Key!=trial.Key || control.Indices!=trial.Indices ||
            control.Vertices.size()!=trial.Vertices.size()) return false;
        unsigned shifted=0;
        double farthest=0.;
        for (std::size_t k=0;k<control.Vertices.size();++k)
        {
            const auto& u=control.Vertices[k];
            const auto& v=trial.Vertices[k];
            if (plan && !Inside(v)) return false;
            if (std::memcmp(&u,&v,sizeof v)==0) continue;
            // Nonbank trees, other species, rigid wood and the entire
            // basal zone must survive byte-for-byte including grip normals.
            if (!changed || u.A!=v.A || u.U!=v.U || u.Z<147.f || v.Z<147.f ||
                (u.A==0.f && u.U<5.f)) return false;
            const double delta=std::hypot(double(u.X)-v.X,double(u.Y)-v.Y,double(u.Z)-v.Z);
            if (delta>0.) ++shifted;
            farthest=std::max(farthest,delta);
        }
        if (bool(changed)!=bool(shifted)) return false;
        if (plan && row.Bank)
            std::printf("RIVER id=%llu model=%016llx lod=%u release=%.4f arms=%u moved=%u max_cm=%.3f\n",
                static_cast<unsigned long long>(trial.Id),static_cast<unsigned long long>(trial.Key),
                level,strength,changed,shifted,farthest);
    }
    auto stale=*b;
    ++stale.Generation;
    return !S::Emit(area,gate,stale,owner,i,1,trial) && !trial.Id && !trial.Key &&
        trial.Vertices.empty() && trial.Indices.empty();
}
}
