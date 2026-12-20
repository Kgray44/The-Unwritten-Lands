#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "WindfallInspectionUE.h"
#include "StaticMeshResources.h"
#include "KeelFaces.h"

namespace Verdant::Relics::NurseLog::Installed
{
// One explicit inspection in the uncooked editor game, outside timing.
// Use only resident CPU data of the installed static meshes. Never force
// a LOD, request a stream, recook a mesh or rely on a simple capsule to
// stand in for the visible bark.
struct FReport
{
    FChecks Physics{};
    int32 Pads=0,Fragments=0,Seats=0,Walls=0;
    int32 WoodTier=INDEX_NONE,LayerTier=INDEX_NONE,Part=INDEX_NONE;
    double LeastBiteCm=1.e6;
    int32 Sheets=0,RailHits=0;
    double MinRailCm=1.e6,MaxRailCm=0.;
};
using FTri=std::array<FVector,3>;

template<class Visit>
bool Faces(const UStaticMesh* Mesh,int32 Tier,const Visit& Read)
{
    if (!IsInGameThread() || !IsValid(Mesh) || Mesh->IsCompiling() ||
        Mesh->GetNumLODs()!=4 || Tier<0 || Tier>=4) return false;
    const auto* Data=Mesh->GetRenderData();
    if (!Data || Data->GetCurrentFirstLODIdx(0)!=0 || Data->LODResources.Num()!=4) return false;
    const auto& L=Data->LODResources[Tier];
    const auto& V=L.VertexBuffers.PositionVertexBuffer;
    if (L.Sections.Num()!=1 || !V.GetAllowCPUAccess() || !V.GetVertexData() ||
        !L.IndexBuffer.GetAllowCPUAccess()) return false;
    const auto Indices=L.IndexBuffer.GetArrayView();
    const auto& S=L.Sections[0];
    if (!S.NumTriangles || S.NumTriangles>20000 || S.FirstIndex>uint32(Indices.Num()) ||
        S.NumTriangles*3>uint32(Indices.Num())-S.FirstIndex) return false;
    for (uint32 I=0;I<S.NumTriangles;++I)
    {
        FTri P{};
        for (uint32 K=0;K<3;++K)
        {
            const uint32 J=Indices[int32(S.FirstIndex+3*I+K)];
            if (J>=V.GetNumVertices()) return false;
            P[K]=FVector(V.VertexPosition(J));
            if (P[K].ContainsNaN()) return false;
        }
        Read(P);
    }
    return true;
}

// Verify a continuous visible underside independently on every tier.
// Vertical traces over the actual tilted strip give penetration along
// the fitted normal, using the same convention as Terra::Woodland::Bed.
// The host must retain the continuous signed terrain fit between samples.
inline bool Rails(const FTarget& Log,UPrimitiveComponent& Terrain,AActor& Island,FReport& Out)
{
    FTransform T;
    if (!IsValid(Log.Component) || !Log.Component->GetInstanceTransform(Log.Instance,T,true) ||
        !T.Equals(Bodies::Local(Log.Pose)*Island.GetActorTransform(),.0001)) return false;
    for (int32 L=0;L<4;++L)
    {
        Out.WoodTier=L;
        KeelFaces Sheet{unsigned(L)};
        if (!Faces(Log.Component->GetStaticMesh(),L,[&](const FTri& Face){Sheet.Add(Face);}) ||
            !Sheet.Complete()) return false;
        ++Out.Sheets;
    }
    Out.WoodTier=INDEX_NONE;
    const auto N=T.GetUnitAxis(EAxis::Z);
    const FVector U(0.,0.,18.);
    for (int32 I=0;I<=20;++I)
    for (double Y:{-3.5,0.,3.5})
    {
        const FVector P=T.TransformPosition(FVector(50.+25.*I,Y,-3.));
        FHitResult Hit;
        if (!GroundContact(Terrain,P+U,P-U,Hit))
        {
            UE_LOG(LogTemp,Warning,TEXT("WOODLAND_REJECT stage=rail i=%d y=%.1f bed=%d t=%.6f nz=%.5f"),
                I,Y,int(Hit.GetComponent()==&Terrain),Hit.Time,Hit.ImpactNormal.Z);
            return false;
        }
        const double Bite=(Hit.ImpactPoint-P)|N;
        if (!(Bite>=1.2 && Bite<=4.8))
        {
            UE_LOG(LogTemp,Warning,TEXT("WOODLAND_REJECT stage=bite i=%d y=%.1f cm=%.5f"),I,Y,Bite);
            return false;
        }
        Out.MinRailCm=FMath::Min(Out.MinRailCm,Bite);
        Out.MaxRailCm=FMath::Max(Out.MaxRailCm,Bite);
        ++Out.RailHits;
    }
    return true;
}

inline bool Pose(Bodies::Carrier* C,AActor& Owner,int32 Index,FTransform Expected,FTransform& Actual)
{
    return IsValid(C) && C->GetOwner()==&Owner && C->GetAttachParent()==Owner.GetRootComponent() &&
        C->IsRegistered() && C->IsVisible() && C->GetCollisionEnabled()==ECollisionEnabled::NoCollision &&
        Index>=0 && Index<C->GetInstanceCount() && C->GetInstanceTransform(Index,Actual,true) &&
        Actual.Equals(Expected*Owner.GetActorTransform(),.0001);
}

// Opposite signs on the ends of a single mesh edge witness a real
// crossing of the continuous collision terrain. A pair of disconnected
// chips at different heights is insufficient. Use actual world vertices.
inline bool Buried(UPrimitiveComponent& Terrain,const FTransform& T,const FTri& Face,
                   const Arbor::Blowdown::Pad* Foot,FReport& Out)
{
    FVector Lower=FVector::ZeroVector,Upper=FVector::ZeroVector;
    bool Found=false;
    double Bottom=1.e6,Top=-1.e6;
    for (const auto& P:Face)
    {
        if (Foot && std::hypot(P.X-100.*Foot->X,P.Y-100.*Foot->Y)>=100.*Foot->Radius) continue;
        if (P.Z<Bottom) {Bottom=P.Z;Lower=P;}
        if (P.Z>Top) {Top=P.Z;Upper=P;}
        Found=true;
    }
    if (!Found || !(Bottom<.6 && Top>-.6 && Top>Bottom) || (Foot && (Bottom> -4. || Top<2.))) return false;
    const auto DeltaZ=[&](FVector Local)->std::optional<double>{
        const auto P=T.TransformPosition(Local);
        // A rear root runs from -7 to +34 cm in one edge. Sample the
        // bed at each endpoint XY around the bearing plane, not around
        // the upper vertex, which can be beyond the entire 25 cm ray.
        FVector Centre=P;
        if (Foot)
        {
            const auto Up=T.GetUnitAxis(EAxis::Z);
            if (!(Up.Z>.9)) return {};
            Centre.Z-=Local.Z/Up.Z;
        }
        const FVector Rise(0.,0.,25.);
        FHitResult H;
        if (!GroundContact(Terrain,Centre+Rise,Centre-Rise,H)) return {};
        return P.Z-H.ImpactPoint.Z;
    };
    const auto A=DeltaZ(Lower),B=DeltaZ(Upper);
    if (!A || !B || !(*A<-.005 && *B>.005)) return false;
    Out.LeastBiteCm=FMath::Min(Out.LeastBiteCm,-*A);
    return true;
}

// Check unsynchronised 451/455 LOD transitions. A real mesh edge must
// penetrate the bole at each of the three independent contact cushions.
inline bool Attached(const FTri& Growth,const TArray<FTri>& Bark,const A48::Seat& Seat)
{
    for (int32 I=0;I<3;++I)
    {
        const auto A=Growth[I],B=Growth[(I+1)%3];
        if (FMath::Min(A.Z,B.Z)>100.*Seat.Bottom+.01 || FMath::Max(A.Z,B.Z)<100.*Seat.WoodMax) continue;
        for (const auto& F:Bark)
        {
            FVector P,N;
            if (FMath::SegmentTriangleIntersection(A,B,F[0],F[1],F[2],P,N) &&
                P.Z>100.*Seat.Bottom+.05 && P.Z<=100.*Seat.WoodMax &&
                FMath::Abs(P.X-100.*Seat.X)<=100.*HalfX &&
                FMath::Abs(P.Y-100.*Seat.Y)<=100.*HalfY) return true;
        }
    }
    return false;
}

// Cast from open air inside the bore and passage. Require each wall,
// roof and stop on the named component AND instance, on both channels.
// Air through the full usable volume is checked separately by Inspect.
inline bool Cavities(const Bodies::FHost& Host,const FTarget& Log,FReport& Out)
{
    const auto Maple=Locate(Host,9537249463935028319ull,Hollow);
    auto* Owner=Host.HostIsland.Get();
    if (!Maple || !Owner || !Owner->GetWorld()) return false;
    const auto Line=[&](const FTarget& Target,Point A,Point B,double Low,double High){
        const auto ToWorld=[&](Point P){
            return Owner->GetActorTransform().TransformPosition(
                100.*Bodies::Vector(Target.Pose.At(P.X,P.Y,P.Z)));
        };
        FVector First=FVector::ZeroVector;
        for (const auto Channel:{ECC_Visibility,ECC_Pawn})
        {
            FHitResult H;
            if (!Owner->GetWorld()->LineTraceSingleByChannel(H,ToWorld(A),ToWorld(B),Channel) ||
                !Target.Hit(H) || !(H.Distance>=Low && H.Distance<=High)) return false;
            if (Channel==ECC_Visibility) First=H.ImpactPoint;
            else if (!First.Equals(H.ImpactPoint,.1)) return false;
            ++Out.Walls;
        }
        return true;
    };
    for (double X:{.12,.36,.55})
    {
        // Fourteen axial staves. Cast toward actual stave centres,
        // including the underside, never into a gap between them.
        for (int32 I=0;I<14;++I)
        {
            const auto P=Bodies::MapleBody.Segments[I].A;
            if (!Line(*Maple,{X,0.,.23},{X,P.Y,P.Z},13.,17.)) return false;
        }
    }
    if (!Line(*Maple,{0.,0.,.23},{.94,0.,.23},58.,70.)) return false;
    const auto M=Art::Find(Uprooted)->Mouth;
    for (double D:{.06,.52,.79})
    {
        const double X=M.X+D;
        const Point Centre{X,M.Y,.15};
        for (double S:{-1.,1.})
            if (!Line(Log,Centre,{X,M.Y+.49*S,.15},24.,43.)) return false;
        if (!Line(Log,Centre,{X,M.Y,.85},35.,58.)) return false;
    }
    if (!Line(Log,{M.X,M.Y,.19},{M.X+1.30,M.Y,.19},90.,118.)) return false;
    for (const auto& T:{Log,*Maple})
        if (!Line(T,{6.40,0.,.19},{5.50,0.,.19},34.,51.)) return false;
    return Out.Walls==110;
}

template<class Verify>
bool InspectAll(const Bodies::FHost& Host,const FBark& Layers,UPrimitiveComponent& Surface,
                const Verify& Current,FReport& Out)
{
    Out={};
    if (!IsInGameThread() || !Layers.Bound || Layers.Bound->Cavity || !Layers.Pair || Layers.Layers.Num()!=5 ||
        !IsValid(&Surface) || !Host.Current(Host.Generation)) return false;
    const auto& SceneNow=*Layers.Bound;
    const auto Log=Locate(Host,Treefall,Uprooted);
    auto* Owner=Host.HostIsland.Get();
    if (!Log || !Owner || !Owner->GetActorUpVector().Equals(FVector::UpVector,.00001) ||
        Current(SceneNow,Host.Generation)!=true || !Inspect(Host,SceneNow,Surface,Out.Physics) ||
        !Cavities(Host,*Log,Out)) return false;
    const auto HollowTree=Locate(Host,9537249463935028319ull,Hollow);
    if (!HollowTree || !Rails(*Log,Surface,*Owner,Out) || !Rails(*HollowTree,Surface,*Owner,Out) ||
        Out.Sheets!=8 || Out.RailHits!=126) return false;
    FTransform Bole;
    if (!Log->Component->GetInstanceTransform(Log->Instance,Bole,true)) return false;
    auto* Cover=Layers.Layers[0].Get();
    FTransform Cushion;
    if (!Pose(Cover,*Owner,0,Bodies::Local(Log->Pose),Cushion) ||
        !Cushion.Equals(Bole,.0001) || Cover->GetInstanceCount()!=1 ||
        !Layers.Pair->Matches(Host,Host.Generation,SceneNow.SoilMesh.Stamp.Surface,Cover->GetStaticMesh()))
        return false;
    for (int32 L=0;L<4;++L)
    {
        Out.WoodTier=L;
        Out.LayerTier=INDEX_NONE;
        TArray<FTri> Bark;
        bool Crossed[7]{};
        static_assert(std::size(Art::PlateFeet)==7);
        if (!Faces(Log->Component->GetStaticMesh(),L,[&](const FTri& P){
            for (int32 I=0;I<7;++I)
                if (!Crossed[I] && Buried(Surface,Bole,P,&Art::PlateFeet[I],Out)) Crossed[I]=true;
            for (const auto& S:Patches)
            {
                const double X=100.*S.X,Y=100.*S.Y;
                if (std::min({P[0].X,P[1].X,P[2].X})>X+100.*HalfX ||
                    std::max({P[0].X,P[1].X,P[2].X})<X-100.*HalfX ||
                    std::min({P[0].Y,P[1].Y,P[2].Y})>Y+100.*HalfY ||
                    std::max({P[0].Y,P[1].Y,P[2].Y})<Y-100.*HalfY) continue;
                Bark.Add(P);
                break;
            }
        })) return false;
        for (int32 I=0;I<7;++I)
        {
            Out.Part=I;
            if (!Crossed[I]) return false;
            ++Out.Pads;
        }
        for (int32 Tier=0;Tier<4;++Tier)
        {
            Out.LayerTier=Tier;
            bool Touch[3]{};
            if (!Faces(Cover->GetStaticMesh(),Tier,[&](const FTri& P){
                FTri Local;
                for (int32 I=0;I<3;++I) Local[I]=Bole.InverseTransformPosition(Cushion.TransformPosition(P[I]));
                for (int32 I=0;I<3;++I)
                    if (!Touch[I] && Attached(Local,Bark,Patches[I])) Touch[I]=true;
            })) return false;
            for (int32 I=0;I<3;++I)
            {
                Out.Part=I;
                if (!Touch[I]) return false;
                ++Out.Seats;
            }
        }
    }
    Out.WoodTier=INDEX_NONE;
    int32 Group=1;
    for (unsigned Code:{Spall,405u,406u,408u})
    {
        auto* C=Layers.Layers[Group++].Get();
        const FString Name=Code==Spall ? FString(UTF8_TO_TCHAR(A48::GroundMesh)) :
            FString(TEXT("SM_Litter_"))+UTF8_TO_TCHAR(Piece(Code)->Name);
        if (!IsValid(C) || !IsValid(C->GetStaticMesh()) || C->GetStaticMesh()->GetName()!=Name) return false;
        int32 Index=0;
        for (const auto& D:SceneNow.Drift)
        {
            if (D.Code!=Code) continue;
            Out.Part=int32(D.Ordinal);
            auto Expected=Bodies::Local(D.Pose);
            Expected.SetScale3D(FVector(D.Scale));
            FTransform Actual;
            if (!Pose(C,*Owner,Index++,Expected,Actual)) return false;
            for (int32 L=0;L<4;++L)
            {
                Out.LayerTier=L;
                bool Touch=false;
                if (!Faces(C->GetStaticMesh(),L,[&](const FTri& P){
                    if (!Touch && Buried(Surface,Actual,P,nullptr,Out)) Touch=true;
                }) || !Touch) return false;
                ++Out.Fragments;
            }
        }
        if (Index!=C->GetInstanceCount()) return false;
    }
    return Out.Pads==28 && Out.Seats==48 && Out.Fragments==40 &&
        Host.Current(SceneNow.Site.Token) && Current(SceneNow,Host.Generation)==true;
}
}
#endif
