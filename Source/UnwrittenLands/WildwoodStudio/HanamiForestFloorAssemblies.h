#pragma once
#include "StudioGroundLife.h"

namespace WildwoodStudio::GroundLife::Assemblies
{
// Optional source preparation only. One structural parent, its sheltered
// organic apron, and independently seated authentic loose children.
// Existing leaf/twig contact meshes are NOT cherry petals, flowers or stone.
// Structural roots/wood/stone are existing accepted scene objects, not duplicates.
inline constexpr unsigned TileCap=120,ClusterCap=8,MembersPerCluster=24;
inline constexpr double MaxApronM=1.15;
struct Stats {unsigned Candidates=0,Clusters=0,Children=0,Leaf=0,Wood=0,DryRejected=0,SupportRejected=0,SpacingRejected=0,DirectionalParents=0,Redirected=0;};
struct Bed {DriftShelter Parent;std::uint64_t Id;double X,Y,Yaw,Score;};
inline double Random(std::uint64_t key,unsigned salt){return double(Mix64(key^salt)>>11)*(1./9007199254740992.);}
template<class Site> bool Suitable(const Site& h)
{
    return DriftHabitat(h)&&h.Biome.Active&&h.Biome.HanamiFloor>=.28&&h.CanopyPotential>=.36&&h.Biome.Grass<=.74;
}
// Samples actual shared terrain and proposed structural parent roster.
// Native caller must independently verify exact accepted parent ID and
// anchor transform, all physical seats, collision response and owner state.
template<class Sample,class Clear>
Stats Append(std::uint64_t seed,int tx,int ty,const Sample& sample,const Clear& clear,
    const std::vector<DriftShelter>& parents,std::vector<Litter>& items,bool Directional=false,std::vector<std::uint64_t>* RedirectedIds=nullptr)
{
    Stats out;std::vector<Bed> beds;
    const double minX=16.*tx,maxX=minX+16.,minY=16.*ty,maxY=minY+16.;
    for(const auto& p:parents){
        if(!p.Id||p.Kind<1||p.Kind>3||!std::isfinite(p.X+p.Y+p.Yaw+p.HalfLength+p.HalfWidth)||
            p.HalfLength<=0.||p.HalfWidth<=0.||p.HalfLength>7.||p.HalfWidth>7.)continue;
        // Advance along both sides of actual woody or rock edge. Lean into
        // local low terrain rather than a circular camera-oriented blob.
        const double co=std::cos(p.Yaw),si=std::sin(p.Yaw);
        for(unsigned n=0;n<6;++n){
            const auto id=Mix64(seed^p.Id^Mix64(0xa2206ddbd8914201ull+n));if(!id)continue;
            const double side=n%2?1.:-1.,along=((n/2)-1.)*.53*p.HalfLength+.25*(Random(id,1)-.5);
            const double across=side*(p.HalfWidth+.64+.35*Random(id,2));
            const double x=p.X+co*along-si*across,y=p.Y+si*along+co*across;
            if(x<minX+.20||x>=maxX-.20||y<minY+.20||y>=maxY-.20)continue;
            auto h=sample(x,y);if(!Suitable(h)||!clear(x,y,.08))continue;
            const auto parentGround=sample(p.X,p.Y);if(!parentGround.Valid)continue;
            const double depression=DriftConcavity(x,y,sample);if(depression<-.025)continue;
            const double down=Sat(.5+3.*(parentGround.HeightM-h.HeightM));
            const double score=.34*h.CanopyPotential+.22*(1.-h.Exposure)+.20*h.Moisture+.14*down+.10*Random(id,3)+std::clamp(depression*4.,-.08,.10);
            beds.push_back({p,id,x,y,p.Yaw,score});
        }
    }
    std::sort(beds.begin(),beds.end(),[](const Bed&a,const Bed&b){return a.Score!=b.Score?a.Score>b.Score:a.Id<b.Id;});
    std::vector<Bed> seated;bool DirectionalKind[4]={false,false,false,false};
    for(const auto& bed:beds){
        if(out.Clusters>=ClusterCap||out.Children>=TileCap)break;
        if(std::any_of(seated.begin(),seated.end(),[&](const Bed& a){return a.Parent.Id==bed.Parent.Id||std::hypot(a.X-bed.X,a.Y-bed.Y)<1.15;}))continue;
        ++out.Candidates;std::vector<Litter> children;unsigned leaves=0,wood=0;
        const double co=std::cos(bed.Yaw),si=std::sin(bed.Yaw);
        for(unsigned n=0;n<MembersPerCluster;++n){
            const auto id=Mix64(bed.Id^Mix64(0xd71c6b519aa18f32ull+n));if(!id)continue;
            // Staggered elliptical apron, strongly varied at its edge.
            // Each independently oriented actual asset remains full geometry.
            const unsigned row=n/6,col=n%6;
            const double u=(double(col)-2.5+(row%2?.23:-.23))*.28+.09*(Random(id,0)-.5);
            const double v=(double(row)-1.5)*.22+.08*(Random(id,1)-.5);
            const double x=bed.X+co*u-si*v,y=bed.Y+si*u+co*v;
            const auto h=sample(x,y);if(!Suitable(h)){++out.DryRejected;continue;}
            // First candidates include true mixed-size bark/twigs/rotten
            // wood. Later broadleaf curls dominate unblocked aprons.
            const double choice=Random(id,2);
            const unsigned code=n<4?(n==0?407u:n==1?409u:n==2?410u:408u):
                (choice<.36?401u:choice<.66?402u:choice<.90?403u:404u);
            const auto* form=Verdant::Arbor::Litter::Find(code);if(!form||h.Slope>form->MaxGrade){++out.SupportRejected;continue;}
            const double scale=std::lerp(form->MinScale,form->MaxScale,Random(id,3)),radius=form->RadiusM*scale;
            if(x-radius<minX||x+radius>=maxX||y-radius<minY||y+radius>=maxY||!clear(x,y,radius)){++out.SupportRejected;continue;}
            bool fit=true;
            for(unsigned j=0;j<8;++j){
                const double a=j*.7853981633974483,dx=radius*std::cos(a),dy=radius*std::sin(a);const auto q=sample(x+dx,y+dy);
                const double plane=h.HeightM-(h.NormalX*dx+h.NormalY*dy)/h.NormalZ;
                if(!Suitable(q)||!clear(x+dx,y+dy,0.)||std::abs(q.HeightM-plane)>form->ReliefM*scale+.002){fit=false;break;}
            }
            if(!fit){++out.SupportRejected;continue;}
            const auto separated=[&](const Litter& a){const auto* prior=Verdant::Arbor::Litter::Find(a.Code);
                return a.Id!=id&&std::hypot(x-a.X,y-a.Y)>=radius+(prior?prior->RadiusM*a.Scale:0.)+.008;};
            if(!std::all_of(items.begin(),items.end(),separated)||!std::all_of(children.begin(),children.end(),separated)){++out.SpacingRejected;continue;}
            // Actual original profile, no synthetic object or altered pivot.
            children.push_back({id,code,x,y,h.HeightM,h.NormalX,h.NormalY,h.NormalZ,
                bed.Yaw+(n%2?3.141592653589793:0.)+(Random(id,4)-.5)*2.4,scale,bed.Parent.Id,bed.Id,bed.Parent.Kind});
            if(code==407||code==408||code==409||code==410)++wood;else ++leaves;
        }
        // A parent-driven assembly is meaningful only with a mixed cohort.
        // Never consume stock on a singleton or an empty shell.
        if(leaves<4||wood<1||out.Children+children.size()>TileCap)continue;
        // S02: spend at most a quarter of already accepted incidental slots
        // on a physically lower side of this same parent. No new codes,
        // instances, IDs, coverage, root pieces or collision. The immutable
        // terrain normal supplies downslope (not an invented wind direction).
        // Three contrasting parent kinds per tile, at most one of each.
        if(Directional&&RedirectedIds&&!DirectionalKind[bed.Parent.Kind]&&out.DirectionalParents<3){
            const auto& P=bed.Parent;const auto Heel=sample(P.X,P.Y);
            const double N=std::hypot(Heel.NormalX,Heel.NormalY);
            if(Suitable(Heel)&&std::isfinite(N)&&N>=.045&&Heel.NormalZ>=.92){
                const double Dx=Heel.NormalX/N,Dy=Heel.NormalY/N;
                const unsigned Limit=unsigned(children.size()/4);unsigned Changed=0;
                const double LocalD=Dx*co+Dy*si,LocalE=-Dx*si+Dy*co;
                // Conservative measured-plan oriented footprint. Native
                // registration must separately verify the exact source parent
                // and actual physical extent before any moved child is shown.
                const double Edge=std::min(std::abs(LocalD)>.0001?P.HalfLength/std::abs(LocalD):1.e6,
                    std::abs(LocalE)>.0001?P.HalfWidth/std::abs(LocalE):1.e6);
                std::vector<std::size_t> Order;for(std::size_t I=0;I<children.size();++I)
                    if(children[I].Code>=401&&children[I].Code<=404)Order.push_back(I);
                std::sort(Order.begin(),Order.end(),[&](std::size_t A,std::size_t B){
                    const auto& L=children[A];const auto& R=children[B];
                    const double DL=(L.X-P.X)*Dx+(L.Y-P.Y)*Dy,DR=(R.X-P.X)*Dx+(R.Y-P.Y)*Dy;
                    return DL!=DR?DL<DR:L.Id<R.Id;});
                for(auto I:Order){
                    if(Changed>=Limit)break;
                    const auto Prior=children[I];const auto* Form=Verdant::Arbor::Litter::Find(Prior.Code);
                    if(!Form)continue;const double Radius=Form->RadiusM*Prior.Scale;
                    const auto Old=sample(Prior.X,Prior.Y);if(!Suitable(Old))continue;
                    for(unsigned K=0;K<4;++K){
                        const double Along=Edge+Radius+.18+.20*Random(Prior.Id,31+K);
                        const double Cross=(Random(Prior.Id,41+K)-.5)*(.45+.14*double(K));
                        const double X=P.X+Dx*Along-Dy*Cross,Y=P.Y+Dy*Along+Dx*Cross;
                        const double U=(X-P.X)*co+(Y-P.Y)*si,V=-(X-P.X)*si+(Y-P.Y)*co;
                        const double Gap=std::hypot(std::max(0.,std::abs(U)-P.HalfLength),std::max(0.,std::abs(V)-P.HalfWidth));
                        if(Gap<Radius+.025||Gap+Radius>MaxApronM||
                           X-Radius<minX||X+Radius>=maxX||Y-Radius<minY||Y+Radius>=maxY||!clear(X,Y,Radius))continue;
                        // Actual downhill seat, not a radial annulus. Shift
                        // toward cooler darker moist soil, not drier exposed
                        // uphill material; no invented moisture multiplier.
                        const auto H=sample(X,Y);
                        if(!Suitable(H)||H.Slope>Form->MaxGrade||H.HeightM>=Heel.HeightM-.015||
                            H.HeightM>=Old.HeightM-.005||H.Moisture+.025<Old.Moisture||H.Exposure>Old.Exposure+.025)continue;
                        bool Fit=true;for(unsigned J=0;J<8;++J){
                            const double A=J*.7853981633974483,OX=Radius*std::cos(A),OY=Radius*std::sin(A);
                            const auto Q=sample(X+OX,Y+OY);const double Plane=H.HeightM-(H.NormalX*OX+H.NormalY*OY)/H.NormalZ;
                            if(!Suitable(Q)||!clear(X+OX,Y+OY,0.)||std::abs(Q.HeightM-Plane)>Form->ReliefM*Prior.Scale+.002){Fit=false;break;}
                        }
                        const auto Separate=[&](const Litter& L){if(L.Id==Prior.Id)return true;const auto* F=Verdant::Arbor::Litter::Find(L.Code);
                            return std::hypot(X-L.X,Y-L.Y)>=Radius+(F?F->RadiusM*L.Scale:0.)+.008;};
                        if(!Fit||!std::all_of(items.begin(),items.end(),Separate)||!std::all_of(children.begin(),children.end(),Separate))continue;
                        // Same exact source, ID, scale, yaw and parent.
                        auto& M=children[I];M.X=X;M.Y=Y;M.Z=H.HeightM;M.NX=H.NormalX;M.NY=H.NormalY;M.NZ=H.NormalZ;
                        RedirectedIds->push_back(M.Id);++Changed;break;
                    }
                }
                if(Changed){DirectionalKind[P.Kind]=true;++out.DirectionalParents;out.Redirected+=Changed;}
            }
        }
        ++out.Clusters;out.Children+=unsigned(children.size());out.Leaf+=leaves;out.Wood+=wood;
        seated.push_back(bed);items.insert(items.end(),children.begin(),children.end());
    }
    return out;
}
}
