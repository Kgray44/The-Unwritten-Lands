#pragma once
#include "ProceduralMeshComponent.h"

// Survey presentation, cm. Separate the two free surfaces at the lip.
// The aerial sheet has no submerged faces or additional walkable surface.
namespace WayfinderII::SurveyHost
{
struct FSurveyPlunge
{
    FVector Lip=FVector::ZeroVector;
    FVector Forward=FVector::ForwardVector,Across=FVector::RightVector;
    double Run=0.,Left=0.,Right=0.,PoolZ=0.,Flight=0.;
    int32 Replaced=0;
    bool Active=false;
    static constexpr double Gravity=980.665;
    static constexpr int32 Streams=56;
    static constexpr int32 Steps=24;

    // Retain just the local receiving surface, including its small
    // downstream gradient. Foam must land on the same triangles.
    static constexpr int32 Radius=14,SideCount=2*Radius+1;
    int32 X0=0,Y0=0;
    TArray<double> Levels,FloorZ;
    // The survey is immutable for this visit. Keep a compact record of
    // complete one-metre pool triangles in the installed water sections.
    // Clipped, missing and differently elevated faces cannot carry foam.
    TArray<uint8> PoolFaces;
    bool IndexPool(const TArray<TWeakObjectPtr<UProceduralMeshComponent>>& Meshes,
                   const FVector& Origin,UMaterialInterface* Water,uint32 Seed)
    {
        PoolFaces.Init(0,(SideCount-1)*(SideCount-1));
        int32 Total=0;
        for (const auto& Weak:Meshes)
        {
            auto* Mesh=Weak.Get();
            if (!Mesh || !Mesh->IsRegistered() ||
                !Mesh->GetComponentTransform().Equals(FTransform(Origin),.001)) return false;
            const auto* Section=Mesh->GetProcMeshSection(1);
            if (!Section || Section->ProcIndexBuffer.IsEmpty() ||
                Section->SectionLocalBox.ComputeSquaredDistanceToPoint(Lip)>FMath::Square(2600.)) continue;
            if (Section->bEnableCollision || Mesh->GetMaterial(1)!=Water) return false;
            const auto& Faces=Section->ProcIndexBuffer;
            const auto& V=Section->ProcVertexBuffer;
            if (Faces.Num()%3) return false;
            for (int32 I=0;I<Faces.Num();I+=3)
            {
                if (!V.IsValidIndex(Faces[I])) return false;
                const FVector A=V[Faces[I]].Position;
                if (A.ContainsNaN()) return false;
                const int X=FMath::RoundToInt(A.X*.01)-X0,Y=FMath::RoundToInt(A.Y*.01)-Y0;
                if (X<0 || Y<0 || X>=SideCount || Y>=SideCount) continue;
                if (!V.IsValidIndex(Faces[I+1]) || !V.IsValidIndex(Faces[I+2])) return false;
                const int D=int(V[Faces[I+1]].Position.Y<A.Y),S=D ? -1 : 1;
                if (X+S<0 || Y+S<0 || X+S>=SideCount || Y+S>=SideCount) continue;
                bool Match=true;
                for (int J=0;J<3;++J)
                {
                    const auto& P=V[Faces[I+J]];
                    const int M=X+(J==2 ? S : 0),N=Y+(J==1 ? S : 0);
                    const int K=M+N*SideCount;
                    Match&=P.Position.Equals(FVector((M+X0)*100.,(N+Y0)*100.,Levels[K]),.001)
                        && FMath::Abs(P.Position.Z-P.UV1.X*100.-FloorZ[K])<.01;
                }
                if (!Match) continue;
                auto& Mask=PoolFaces[X-D+(Y-D)*(SideCount-1)];
                if (Mask&(1<<D)) return false;
                Mask|=uint8(1<<D);
                ++Total;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("PROVINCE_BASIN seed=%u faces=%d"),Seed,Total);
        return Total>0;
    }

    double Receiving(FVector P,double* Depth=nullptr) const
    {
        const double X=P.X*.01-X0,Y=P.Y*.01-Y0;
        const int M=FMath::FloorToInt(X),N=FMath::FloorToInt(Y);
        if (Depth) *Depth=0.;
        if (M<0 || N<0 || M+1>=SideCount || N+1>=SideCount) return PoolZ;
        const int D=int(X-M+Y-N>1.);
        const int K=M+D+(N+D)*SideCount,S=D ? -1 : 1;
        const double U=D ? M+1.-X : X-M,V=D ? N+1.-Y : Y-N;
        const auto Sample=[&](const TArray<double>& H){
            return H[K]*(1.-U-V)+H[K+S]*U+H[K+SideCount*S]*V;
        };
        const double Level=Sample(Levels);
        if (Depth && (PoolFaces.IsEmpty() || (PoolFaces[M+N*(SideCount-1)]&(1<<D))))
            *Depth=Level-Sample(FloorZ);
        return Level;
    }
    double Protection(FVector P,double Z) const
    {
        // Preserve the original walk bound and guard every 1 m triangle
        // that can touch the new stream at or beyond the brink.
        if (!Active || Along(P)<-290. || Along(P)>Run+290. ||
            FMath::Abs(Side(P))>FMath::Max(Left,Right)+245.) return Z;
        return FMath::Max(Z,Lip.Z+6.);
    }

    double Span(double U) const {return FMath::Lerp(-Right,Left,U);}
    double Along(FVector P) const {return FVector::DotProduct(P-Lip,Forward);}
    double Side(FVector P) const {return FVector::DotProduct(P-Lip,Across);}
    double Throw(double U) const
    {
        // Uneven discharge across the channel. Keep even the shortest
        // streamline over the lower reach before it enters the pool.
        return Run+38.+49.*FMath::Square(FMath::Sin(11.*U+.4))+19.*FMath::Sin(37.*U);
    }
    FVector Air(double U,double T,double Distance) const
    {
        const double S=Span(U);
        const double Seconds=T*Flight;
        return Lip+Forward*(Distance*T)+Across*(S*(1.+.075*T*T))
            -FVector::UpVector*(.5*Gravity*Seconds*Seconds);
    }

    template<class Relief,class Terrain>
    bool Fit(const Relief& Map,const Terrain& Ground)
    {
        if (!Map.Grid.Fall || Map.Grid.Fall->Terrain!=Ground.Digest()) return false;
        const auto& Site=*Map.Grid.Fall;
        const auto Channel=Ground.Course(Site.Reach);
        const auto& A=Channel[Site.Drop.Upper];
        const auto& B=Channel[Site.Drop.Lower];
        Lip=FVector(A.X,A.Y,A.StageM)*100.;
        PoolZ=B.StageM*100.;
        Left=A.LeftM*100.; Right=A.RightM*100.;
        Forward=FVector(B.X-A.X,B.Y-A.Y,0.)*100.;
        Run=Forward.Size();
        if (!(Run>190. && Run<400. && Lip.Z-PoolZ>380. && Lip.Z-PoolZ<1200. &&
              Left>90. && Right>90. && Left<900. && Right<900.)) return false;
        Forward/=Run;
        Across=FVector(-Forward.Y,Forward.X,0.);
        Flight=FMath::Sqrt(2.*(Lip.Z-PoolZ)/Gravity);
        X0=FMath::FloorToInt(A.X)-Radius;
        Y0=FMath::FloorToInt(A.Y)-Radius;
        Levels.Reserve(SideCount*SideCount);
        FloorZ.Reserve(SideCount*SideCount);
        for (int Y=0;Y<SideCount;++Y)
        for (int X=0;X<SideCount;++X)
        {
            const auto K=Map.Grid.Offset(X+X0,Y+Y0,1);
            if (K<0) return false;
            const auto Index=Map.Rock.ProcIndexBuffer[K];
            Levels.Add(FMath::Min(PoolZ,Map.Stage[Index]));
            FloorZ.Add(Map.Points[Index].Z);
        }
        // Sample the actual bed triangles along prospective air paths.
        // Require a wet landing on the retained lower surface.
        double Least=1.e6;
        for(int32 I=0;I<=Streams;++I)
        {
            const double U=double(I)/Streams;
            const double Distance=Throw(U);
            for(int32 J=1;J<=Steps;++J)
            {
                const FVector P=Air(U,double(J)/Steps,Distance);
                const double X=P.X*.01,Y=P.Y*.01;
                const int M=FMath::FloorToInt(X),N=FMath::FloorToInt(Y);
                const int D=int(X-M+Y-N>1.);
                const int K=Map.Grid.Offset(M+D,N+D,D ? -1 : 1);
                if (K<0) return false;
                const double Yw=D ? N+1.-Y : Y-N,Xw=D ? M+1.-X : X-M;
                const double W[]={1.-Xw-Yw,Yw,Xw};
                double Bed=0.,Level=0.;
                for(int L=0;L<3;++L)
                {
                    const auto Id=Map.Rock.ProcIndexBuffer[K+L];
                    Bed+=W[L]*Map.Points[Id].Z;
                    Level+=W[L]*Map.Stage[Id];
                }
                if (J==Steps)
                {
                    const double Below=Receiving(P);
                    if (FMath::Abs(Below-PoolZ)>25.) return false;
                    Least=FMath::Min(Least,FMath::Min(Below,Level)-Bed);
                    if (Least<35.) return false;
                }
                if (J>=4 && P.Z<Bed+2.) return false;
            }
        }
        Active=true;
        UE_LOG(LogTemp,Display,TEXT("PROVINCE_JET seed=%u head_cm=%.3f run_cm=%.3f seconds=%.6f depth_cm=%.2f"),
            unsigned(Ground.Seed()),Lip.Z-PoolZ,Run,Flight,Least);
        return true;
    }

    // Check the submitted section, after clipping and registration.
    // A triangle crossing the brink must never join the two elevations.
    bool Inspect(const FProcMeshSection& Water,int32 First,int32& Upper,int32& Lower) const
    {
        const auto& I=Water.ProcIndexBuffer;
        const auto& V=Water.ProcVertexBuffer;
        if (First<0 || First>I.Num() || I.Num()%3 || First%3 || Water.bEnableCollision) return false;
        for (int32 K=First;K<I.Num();K+=3)
        {
            bool High=false,Low=false;
            for (int32 J=0;J<3;++J)
            {
                if (!V.IsValidIndex(I[K+J])) return false;
                const auto& P=V[I[K+J]].Position;
                if (P.ContainsNaN()) return false;
                const double D=Along(P);
                High|=D<-.00001;
                Low|=D>.00001;
                if (D>.00001 && P.Z>PoolZ+.001) return false;
                if (FMath::Abs(D)<.00001)
                {
                    if (FMath::Abs(P.Z-Lip.Z)<.001) ++Upper;
                    else if (P.Z<=PoolZ+.001) ++Lower;
                    else return false;
                }
            }
            if (High && Low) return false;
        }
        return true;
    }

    // Split only local water triangles, after the retained bed and
    // original signed depths have been checked. No triangle spans the drop.
    void Divide(FProcMeshSection& Sheet,int32& ChangedAt)
    {
        if (!Active || Sheet.ProcIndexBuffer.IsEmpty() ||
            Sheet.SectionLocalBox.ComputeSquaredDistanceToPoint(Lip)>FMath::Square(2400.)) return;
        auto& V=Sheet.ProcVertexBuffer;
        auto& Indices=Sheet.ProcIndexBuffer;
        const int32 Count=Indices.Num();
        int32 Next=0;
        TArray<uint32> Added;
        struct FCorner {FVector P;double Bed;};
        for(int32 I=0;I<Count;I+=3)
        {
            const FVector First=V[Indices[I]].Position;
            if (Along(First)<-340. || Along(First)>Run+310. ||
                FMath::Abs(Side(First))>FMath::Max(Left,Right)+670.)
            {
                for(int J=0;J<3;++J) Indices[Next++]=Indices[I+J];
                continue;
            }
            FCorner Tri[3];
            for(int J=0;J<3;++J)
            {
                const auto& Old=V[Indices[I+J]];
                Tri[J]={Old.Position,Old.Position.Z-100.*Old.UV1.X};
            }
            ++Replaced;
            for(int Half=0;Half<2;++Half)
            {
                FCorner Polygon[8],Temp[8];
                for(int J=0;J<3;++J) Polygon[J]=Tri[J];
                int Size=3;
                const auto Cut=[&](auto Dist){
                    int N=0;
                    for(int J=0;J<Size;++J)
                    {
                        const auto A=Polygon[J],B=Polygon[(J+1)%Size];
                        const double X=Dist(A.P),Y=Dist(B.P);
                        if (X>=0.) Temp[N++]=A;
                        if ((X>0. && Y<0.) || (X<0. && Y>0.))
                        {
                            const double T=X/(X-Y);
                            Temp[N++]={FMath::Lerp(A.P,B.P,T),FMath::Lerp(A.Bed,B.Bed,T)};
                        }
                    }
                    Size=N;
                    for(int J=0;J<N;++J) Polygon[J]=Temp[J];
                };
                Cut([&](FVector P){return Half ? Along(P) : -Along(P);});
                if (!Half)
                {
                    Cut([&](FVector P){return Left-Side(P)-.20*Along(P);});
                    Cut([&](FVector P){return Right+Side(P)-.20*Along(P);});
                }
                if (Size<3) continue;
                const int32 Start=V.Num();
                for(int J=0;J<Size;++J)
                {
                    FVector P=Polygon[J].P;
                    // Preserve the upstream and downstream gradients beyond
                    // the broken edge. Hide the pool margin under real rock.
                    if (Half) P.Z=FMath::Min(P.Z,PoolZ);
                    else if (Along(P)>-145.) P.Z=Lip.Z+FMath::Max(0.,-Along(P))*.035;
                    FProcMeshVertex Out;
                    Out.Position=P;
                    Out.UV0=FVector2D(P)*.0025;
                    Out.UV1=FVector2D((P.Z-Polygon[J].Bed)*.01,0.);
                    Out.Normal=FVector::UpVector;
                    Out.Tangent=FProcMeshTangent(FVector::ForwardVector,false);
                    Out.Color=FLinearColor(float(FMath::Clamp(Out.UV1.X/8.,0.,1.)),.28f,0.f,1.f).ToFColor(false);
                    Sheet.SectionLocalBox+=P;
                    V.Add(Out);
                }
                for(int J=2;J<Size;++J)
                {
                    const auto A=V[Start].Position,B=V[Start+J-1].Position,C=V[Start+J].Position;
                    if (FVector::CrossProduct(C-A,B-A).Z>.001)
                        Added.Append({uint32(Start),uint32(Start+J-1),uint32(Start+J)});
                }
            }
        }
        if (!Added.IsEmpty()) ChangedAt=Next;
        Indices.SetNum(Next,EAllowShrinking::No);
        Indices.Append(Added);
    }
};
}
