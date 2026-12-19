#pragma once

#include "Strand.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace Ingenuity
{
// Local centimetres. All geometry follows the host's sixteen intervals.
// A frame index binds each vertex to a cross section or a rigid iron link.
struct FPendantArt
{
    static constexpr int Count=16;
    using FPositions=std::array<Flex::Point,Count+1>;

    bool Build(USceneComponent* Root,UMaterialInterface* Finish,int Type,double SegmentLengthCm,
               const FPositions& Initial)
    {
        Clear();
        if (!IsValid(Root) || !IsValid(Root->GetOwner()) || !IsValid(Finish) ||
            Type<0 || Type>2 || !Flex::ContactDetail::FiniteCm(SegmentLengthCm) ||
            SegmentLengthCm<4. || SegmentLengthCm>1000.) return false;
        for (const auto& P:Initial) if (!Flex::ContactDetail::FiniteCm(P)) return false;
        Style=Type;
        Pitch=SegmentLengthCm;
        Steps=Type==1 ? 6 : 1;
        FPattern Pattern{Rest};
        if (Type==2) Iron(Pattern);
        else
        {
            Jacket(Pattern);
            if (Type==1) Braid(Pattern);
        }
        Stop(Pattern);

        Points.SetNumUninitialized(Rest.Num());
        Normals.SetNumUninitialized(Rest.Num());
        Tangents.SetNum(Rest.Num());
        // Register at the actual pin. Avoid uploading an extra pose at
        // the origin on the frame the player first reaches the machine.
        Previous=Initial;
        Pose(Previous);
        auto* Section=NewObject<UProceduralMeshComponent>(Root->GetOwner());
        Mesh=Section;
        Section->SetupAttachment(Root);
        Section->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Section->SetGenerateOverlapEvents(false);
        Section->SetCanEverAffectNavigation(false);
        Section->SetMaterial(0,Finish);
        Section->CreateMeshSection_LinearColor(0,Points,Pattern.Faces,Normals,{},Pattern.Colors,Tangents,false,false);
        Section->RegisterComponent();
        if (!Section->IsRegistered()) {Clear();return false;}
        return true;
    }

    void Present(const FPositions& Nodes)
    {
        auto* Section=Mesh.Get();
        if (!Section) return;
        if (Nodes!=Previous)
        {
            for (const auto& P:Nodes) if (!Flex::ContactDetail::FiniteCm(P)) return;
            Pose(Nodes);
            Previous=Nodes;
            Section->UpdateMeshSection(0,Points,Normals,{},{},Tangents);
        }
    }

    void Clear()
    {
        if (auto* Section=Mesh.Get()) Section->DestroyComponent();
        Mesh.Reset();
        Rest.Reset(); Points.Reset(); Normals.Reset(); Tangents.Reset();
        FirstAxis=-FVector::UpVector;
        FirstSide=FVector(.440,.898,0.).GetSafeNormal();
    }

private:
    static constexpr int EndFrame=Count*6+1;
    static constexpr double Turn=2.*UE_DOUBLE_PI;

    struct FStamp
    {
        FVector P,N,T;
        int Frame;
    };
    struct FPattern
    {
        TArray<FStamp>& Vertices;
        TArray<int32> Faces{};
        TArray<FLinearColor> Colors{};
        void Add(int Frame,FVector P,FVector N,FVector T,FLinearColor Color)
        {
            Vertices.Add(FStamp{P,N,T,Frame});
            Colors.Add(Color);
        }
        // Rings are counterclockwise about the direction of travel.
        void Join(int A,int B,int Sides)
        {
            for (int J=0;J<Sides;++J)
            {
                const int K=(J+1)%Sides;
                Faces.Append({A+J,B+K,A+K,A+J,B+J,B+K});
            }
        }
        void Cap(int Frame,double Z,double Radius,int Sides,bool Bottom,FLinearColor Color)
        {
            const int Base=Vertices.Num();
            const FVector C(0.,0.,Z),N=Bottom ? FVector::UpVector : -FVector::UpVector;
            Add(Frame,C,N,FVector::ForwardVector,Color);
            for (int J=0;J<Sides;++J)
            {
                const double A=J*Turn/Sides;
                Add(Frame,C+FVector(FMath::Cos(A),FMath::Sin(A),0.)*Radius,N,FVector::ForwardVector,Color);
                const int I=Base+1+J,K=Base+1+(J+1)%Sides;
                Faces.Append({Base,Bottom ? K : I,Bottom ? I : K});
            }
        }
    };
    struct FFrame
    {
        FVector Origin,U,V,Axis;
        FVector Rotate(FVector D) const {return U*D.X+V*D.Y+Axis*D.Z;}
    };
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    TArray<FStamp> Rest;
    TArray<FVector> Points,Normals;
    TArray<FProcMeshTangent> Tangents;
    FPositions Previous{};
    FVector FirstAxis=-FVector::UpVector,FirstSide=FVector::RightVector;
    int Style=0,Steps=1;
    double Pitch=0.;

    static FVector Transport(FVector From,FVector To,FVector Side)
    {
        const double D=1.+(From|To);
        if (D>1.e-7) Side-=(From+To)*((Side|To)/D);
        // An exact fold retains the previous radial as its hinge.
        Side=(Side-To*(Side|To)).GetSafeNormal();
        if (Side.IsNearlyZero())
            Side=(To^(FMath::Abs(To.X)<.8 ? FVector::ForwardVector : FVector::RightVector)).GetSafeNormal();
        return Side;
    }

    void Pose(const FPositions& Nodes)
    {
        FVector C[Count+1],Direction[Count];
        for (int I=0;I<=Count;++I)
        {
            C[I]=FVector(Nodes[I].X,Nodes[I].Y,Nodes[I].Z);
            if (I==0) continue;
            auto& D=Direction[I-1];
            D=(C[I]-C[I-1]).GetSafeNormal();
            if (D.IsNearlyZero()) D=I>1 ? Direction[I-2] : FirstAxis;
        }
        FFrame Frames[EndFrame+1];
        FVector Axis=FirstAxis,Side=FirstSide;
        auto Place=[&](int I,FVector Centre,FVector Next,bool Quarter=false)
        {
            if (Next.IsNearlyZero()) Next=Axis;
            Side=Transport(Axis,Next,Side);
            Axis=Next;
            if (!I) {FirstAxis=Axis; FirstSide=Side;}
            const FVector Across=Axis^Side;
            Frames[I]={Centre,Quarter ? Across : Side,Quarter ? -Side : Across,Axis};
        };
        if (Style==2)
        {
            for (int I=0;I<Count;++I)
                Place(I,(C[I]+C[I+1])*.5,Direction[I],I%2!=0);
        }
        else
        {
            FVector Before=Direction[0];
            for (int I=0;I<Count;++I)
            {
                FVector After=I+1<Count ? (Direction[I]+Direction[I+1]).GetSafeNormal() : Direction[I];
                if (After.IsNearlyZero()) After=Direction[I];
                for (int J=0;J<Steps;++J)
                {
                    const double U=double(J)/Steps;
                    Place(I*Steps+J,C[I]+(C[I+1]-C[I])*U,
                          (Before+(After-Before)*U).GetSafeNormal());
                }
                Before=After;
            }
            Place(Count*Steps,C[Count],Direction[Count-1]);
        }
        Place(EndFrame,C[Count],Direction[Count-1]);
        for (int32 K=0;K<Rest.Num();++K)
        {
            const auto& S=Rest[K];
            const auto& F=Frames[S.Frame];
            Points[K]=F.Origin+F.Rotate(S.P);
            Normals[K]=F.Rotate(S.N);
            Tangents[K]=FProcMeshTangent(F.Rotate(S.T),false);
        }
    }

    void Jacket(FPattern& Out) const
    {
        const bool Hemp=Style==1;
        const double Radius=Hemp ? .74 : .85;
        const int Sides=Hemp ? 8 : 12;
        const FLinearColor Core(.25f,.111f,.037f,.95f),Rubber(.028f,.082f,.096f,.69f);
        for (int I=0;I<=Count*Steps;++I)
        {
            const int Base=Out.Vertices.Num();
            for (int J=0;J<Sides;++J)
            {
                const double A=J*Turn/Sides;
                const FVector N(FMath::Cos(A),FMath::Sin(A),0.);
                // A pale longitudinal tracer sits in the red insulation.
                const auto Color=Hemp ? Core : J==8 ? FLinearColor(1.f,.64f,.19f,.48f) :
                    J==2 ? Rubber : FLinearColor(.72f,.043f,.017f,.49f);
                Out.Add(I,N*Radius,N,FVector::UpVector,Color);
            }
            if (I) Out.Join(Base-Sides,Base,Sides);
        }
        Out.Cap(0,0.,Radius,Sides,false,Hemp ? Core : Rubber);
    }

    void Braid(FPattern& Out) const
    {
        // Three plies in each hand. At every crossing the two hands
        // exchange the outside layer. Differentiate the elliptical lay
        // along and across the yarn for the actual raised surface normal.
        constexpr int Sides=6;
        const double Rate=Turn/(3.*Pitch);
        for (int Hand : {-1,1}) for (int Strand=0;Strand<3;++Strand)
        {
            for (int I=0;I<=Count*Steps;++I)
            {
                const int Base=Out.Vertices.Num();
                const double Phase=Turn*I/(3.*Steps);
                const double A=Hand*Phase+Strand*Turn/3.;
                const FVector U(FMath::Cos(A),FMath::Sin(A),0.);
                const FVector V(-U.Y,U.X,0.);
                const double Lay=.825+.245*Hand*FMath::Cos(3.*Phase);
                const double Slope=-.735*Hand*Rate*FMath::Sin(3.*Phase);
                for (int J=0;J<Sides;++J)
                {
                    const double B=J*Turn/Sides,C=FMath::Cos(B),S=FMath::Sin(B);
                    const double X=Lay+.23*C,Y=.495*S;
                    const FVector Tangent=(FVector::UpVector+U*(Slope-Hand*Rate*Y)+V*(Hand*Rate*X)).GetSafeNormal();
                    const FVector Normal=((-U*(.23*S)+V*(.495*C))^Tangent).GetSafeNormal();
                    const float Grain=float(.79+.13*C+.045*Hand+.023*Strand+.034*FMath::Sin(2.3*I+J));
                    Out.Add(I,U*X+V*Y,Normal,Tangent,FLinearColor(.91f*Grain,.56f*Grain,.225f*Grain,.88f));
                }
                if (I) Out.Join(Base-Sides,Base,Sides);
            }
        }
    }

    void Iron(FPattern& Out) const
    {
        // Each closed stadium overlaps its neighbour by two rod diameters
        // plus 0.06 cm of running clearance. The next link passes through
        // the aperture in a perpendicular plane. All links retain pitch.
        constexpr double Bar=.565,Bend=2.45-Bar;
        constexpr int Arc=8,Sides=8;
        const double Half=.5*Pitch+Bar+.03-Bend;
        for (int I=0;I<Count;++I)
        {
            const int First=Out.Vertices.Num();
            for (int End : {1,-1}) for (int J=0;J<=Arc;++J)
            {
                const int Base=Out.Vertices.Num();
                const double A=J*UE_DOUBLE_PI/Arc;
                const FVector N(End*FMath::Cos(A),0.,End*FMath::Sin(A));
                const FVector T(-N.Z,0.,N.X);
                const FVector Centre=N*Bend+FVector(0.,0.,End*Half);
                for (int K=0;K<Sides;++K)
                {
                    const double B=K*Turn/Sides;
                    const FVector Normal=N*FMath::Cos(B)+FVector::RightVector*FMath::Sin(B);
                    const bool Worn=J>=3 && J<=5 && K>=3 && K<=5;
                    const float Tone=float(.185+.029*(I%2)+.024*FMath::Cos(2.*I+J+.87*K));
                    const auto Metal=Worn ? FLinearColor(.49f,.48f,.43f,.24f) :
                        FLinearColor(Tone*.82f,Tone,Tone*1.12f,.39f);
                    Out.Add(I,Centre+Normal*Bar,Normal,T,Metal);
                }
                if (Base!=First) Out.Join(Base-Sides,Base,Sides);
            }
            Out.Join(Out.Vertices.Num()-Sides,First,Sides);
        }
    }

    void Stop(FPattern& Out) const
    {
        // Turned brass swage, inset band and rounded counterweight.
        // Every profile vertex fits the free end's 3 cm collision sphere.
        const FLinearColor Brass(.77f,.423f,.125f,.31f),Groove(.052f,.061f,.058f,.70f);
        const auto Body=Style==2 ? FLinearColor(.27f,.31f,.34f,.32f) :
            Style==1 ? FLinearColor(.47f,.23f,.068f,.41f) : FLinearColor(.042f,.226f,.237f,.31f);
        constexpr int Sides=12;
        const double Neck=Style==0 ? 1.02 : Style==1 ? 1.46 : 1.93;
        double Z=Style==2 ? -.82 : -2.48,R=Neck;
        Out.Cap(EndFrame,Z,R,Sides,false,Groove);
        auto Cut=[&](double End,double Outer,FLinearColor Finish)
        {
            const int First=Out.Vertices.Num();
            const double D=End-Z,H=R-Outer;
            for (int K=0;K<2;++K) for (int J=0;J<Sides;++J)
            {
                const double A=J*Turn/Sides;
                const FVector U(FMath::Cos(A),FMath::Sin(A),0.);
                const FVector Normal=(U*D+FVector::UpVector*H).GetSafeNormal();
                Out.Add(EndFrame,U*(K ? Outer : R)+FVector(0.,0.,K ? End : Z),Normal,
                        FVector(-U.Y,U.X,0.),Finish);
            }
            Out.Join(First,First+Sides,Sides);
            Z=End; R=Outer;
        };
        if (Style!=2)
        {
            Cut(-2.16,Neck+.19,Brass);
            Cut(-1.72,Neck+.19,Brass);
            Cut(-1.55,Neck,Groove);
            Cut(-1.15,Neck,Groove);
            Cut(-.82,1.93,Brass);
        }
        Cut(-.54,2.35,Brass);
        Cut(-.2,2.66,Body);
        Cut(.47,2.66,Body);
        Cut(.58,2.44,Groove);
        Cut(.83,2.44,Brass);
        Cut(1.03,2.61,Brass);
        Cut(1.65,2.25,Body);
        Cut(2.28,1.65,Body);
        Cut(2.52,1.30,Body);
        Cut(2.70,1.13,Brass);
        Cut(2.85,.65,Brass);
        Out.Cap(EndFrame,Z,R,Sides,true,Brass);
    }
};
}
