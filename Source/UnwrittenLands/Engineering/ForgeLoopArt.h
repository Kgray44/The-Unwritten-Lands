#pragma once

#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "ForgeArt.h"
#include "LoopDynamics.h"

namespace Ingenuity::Forge
{
// Belt wraps live in a static section. Free runs and travelling marks
// share one streamed section. A chain is one mesh of articulated links.
struct FLoopArt
{
    UProceduralMeshComponent* BandMesh() const {return Band.Get();}
    UProceduralMeshComponent* MovingMesh() const {return Moving.Get();}
    bool Awake() const {return !Open && Moving.IsValid() && Drive.Awake();}

    void Build(USceneComponent* Root,UMaterialInterface* Finish,const Track& T,double X,bool IsChain,
               const LoopSolids& Solids={},int PreviewTint=0)
    {
        Clear();
        if (!IsValid(Root) || !IsValid(Root->GetOwner()) || !IsValid(Finish) ||
            !FlexibleDetail::Finite(X) || IsChain!=(T.Links>0) || !Drive.Fit(T,Solids)) return;
        Tint=PreviewTint;
        Plane=X;
        Length=T.Length;
        Rest=T.Rest;
        Links=T.Links;
        Direction=T.Direction;
        Wheels=T.Count;
        Open=!T.Engaged && T.Rest+1.e-7<T.Required;

        if (!Links && !Open)
        {
            Millwright::FJoinery Body;
            FStream Rigid{*this,&Body};
            for (int I=0;I<Wheels;++I)
            {
                const int N=FMath::Clamp(FMath::CeilToInt32(T.Wrap[I]*12.),4,80);
                auto A=Seat(LoopDynamics::WrapAt(T,I,0.));
                for (int K=1;K<=N;++K)
                {
                    const auto B=Seat(LoopDynamics::WrapAt(T,I,double(K)/N));
                    Belt(Rigid,A,B);
                    A=B;
                }
            }
            Band=Body.FinishOn(Root,Finish);
        }
        Millwright::FJoinery Details;
        Draw(T,&Details);
        Moving=Details.FinishOn(Root,Finish);
        if ((!Links && !Open && (!Band.IsValid() || !Band->IsRegistered())) ||
            !Moving.IsValid() || !Moving->IsRegistered())
        {
            Clear();
            return;
        }
        Points=MoveTemp(Details.Points);
        Normals=MoveTemp(Details.Normals);
    }

    // Supply the first rim's absolute angle, unwrapped internally at +/- pi.
    // Pull is the signed input torque divided by the rolling radius in metres.
    void Update(const Track& T,double InputRadians,double Seconds=0.,double PullN=0.,Flex::Point Wind={})
    {
        if (Open || T.Count!=Wheels || T.Length!=Length || T.Rest!=Rest || T.Links!=Links ||
            T.Direction!=Direction || !Moving.IsValid() || (!Links && !Band.IsValid()) ||
            !Drive.Advance(T,InputRadians,Seconds,PullN,Wind)) return;
        Draw(T,nullptr);
        Moving->UpdateMeshSection(0,Points,Normals,{},{},{});
    }

    void Clear()
    {
        if (auto* Mesh=Moving.Get()) Mesh->DestroyComponent();
        if (auto* Mesh=Band.Get()) Mesh->DestroyComponent();
        Moving.Reset();
        Band.Reset();
        Points.Empty();
        Normals.Empty();
        Length=Rest=0.;
        Links=Direction=Wheels=0;
        Open=false;
    }

private:
    LoopDynamics Drive;
    TWeakObjectPtr<UProceduralMeshComponent> Band,Moving;
    TArray<FVector> Points,Normals;
    double Plane=0.,Length=0.,Rest=0.;
    int Links=0,Direction=0,Wheels=0,Tint=0;
    bool Open=false;

    struct FStream
    {
        FLoopArt& Model;
        Millwright::FJoinery* First;
        int32 Cursor=0;
        void Face(FVector A,FVector B,FVector C,FVector D,FVector Out,FLinearColor Color)
        {
            if (First)
            {
                if (Model.Tint)
                {
                    const auto Guide=Model.Tint>0 ? FLinearColor(.08f,.76f,.73f,.48f) :
                        FLinearColor(.91f,.084f,.036f,.65f);
                    Color=Color*.28f+Guide*.72f;
                }
                First->Quad(A,B,C,D,Out,Color);
                return;
            }
            // Keep FJoinery::Quad's vertex order when the stream changes.
            FVector Normal=((B-A)^(C-A)).GetSafeNormal();
            if ((Normal|Out)<0.) {Swap(B,D); Normal=-Normal;}
            Model.Points[Cursor]=A;
            Model.Points[Cursor+1]=B;
            Model.Points[Cursor+2]=C;
            Model.Points[Cursor+3]=D;
            for (int K=0;K<4;++K) Model.Normals[Cursor++]=Normal;
        }
    };
    struct FSeat
    {
        FVector Centre,Outward;
        FVector At(double Axial,double Height) const
        {
            return Centre+FVector(Axial,0.,0.)+Outward*Height;
        }
    };
    FSeat Seat(LoopDynamics::Sample P) const
    {
        return {FVector(Plane,P.Pos.Y,P.Pos.Z),FVector(0.,P.Normal.Y,P.Normal.Z)};
    }
    static void Belt(FStream& Out,const FSeat& A,const FSeat& B)
    {
        using namespace Millwright;
        const FVector N=A.Outward+B.Outward;
        auto Strip=[&](double X0,double Y0,double X1,double Y1,FLinearColor Finish)
        {
            const FVector Axis=FVector::ForwardVector*(Y0-Y1)+N*(.5*(X1-X0));
            Out.Face(A.At(X0,Y0),B.At(X0,Y0),B.At(X1,Y1),A.At(X1,Y1),Axis,Finish);
        };
        Strip(-2.,-.84,-2.,.32,Heart);
        Strip(-2.,.32,-1.75,.57,Oak);
        Strip(-1.75,.57,1.75,.57,Heart);
        Strip(1.75,.57,2.,.32,Oak);
        Strip(2.,.32,2.,-.84,Heart);
        Strip(2.,-.84,-2.,-.84,Enamel);
    }

    void Chain(FStream& Out,const Track& T) const
    {
        using namespace Millwright;
        const FVector Axis=FVector::ForwardVector;
        const double Phase=Open ? 0. : Drive.PhaseCm();
        const auto Start=Seat(Drive.At(T,Phase));
        const int Pins=Links+int(Open);
        auto A=Start;
        for (int I=0;I<Pins;++I)
        {
            const auto B=I+1==Pins ? Start : Seat(Drive.At(T,Phase+(I+1)*T.PitchCm));
            // An open chain has one more pin than installed plates.
            if (I<Links)
            {
                const FVector U=(B.Centre-A.Centre).GetSafeNormal();
                const FVector N=(U^Axis)*double(Direction);
                const FVector D=U*.65,H=N*.96;
                // Outer and inner plates alternate about the same pins.
                // An odd length closes with a cranked connecting link.
                const double Axial=I%2 ? 4.20 : 4.53;
                const double End=!Open && I+1==Links && Links%2 ? 4.20 : Axial;
                for (double Side : {-1.,1.})
                {
                    const FVector P=A.Centre+Axis*(Side*Axial)-D;
                    const FVector Q=B.Centre+Axis*(Side*End)+D;
                    const FVector E=Axis*(Side*.145);
                    Out.Face(P+E-H,Q+E-H,Q+E+H,P+E+H,Side*Axis,I%2 ? FLinearColor(.42f,.49f,.51f,.4f) : FLinearColor(.043f,.22f,.23f,.62f));
                    Out.Face(P+E+H,Q+E+H,Q-E+H,P-E+H,N,Gunmetal);
                    Out.Face(P+E-H,Q+E-H,Q-E-H,P-E-H,-N,Gunmetal);
                }
            }
            const FVector N=A.Outward,U=Axis^N;
            const auto Accent=!I ? Vermilion : T.Engaged ? Bronze : Gunmetal;
            for (double Side : {-1.,1.})
            {
                const FVector P=A.At(4.76*Side,0.);
                Out.Face(P-U*.72,P-N*.72,P+U*.72,P+N*.72,Side*Axis,Accent);
            }
            const FVector Top=A.At(0.,1.08),Across=Axis*4.48,Along=U*.56;
            Out.Face(Top-Across-Along,Top-Across+Along,Top+Across+Along,Top+Across-Along,N,
                     I ? Gunmetal : Accent);
            A=B;
        }
    }

    void Draw(const Track& T,Millwright::FJoinery* First)
    {
        using namespace Millwright;
        FStream Out{*this,First};
        if (Links) Chain(Out,T);
        else if (Open)
        {
            // Over-short stock cannot be fitted. Show only its real
            // length on the proposed route, leaving the missing run open.
            const int Cuts=FMath::Clamp(FMath::CeilToInt32(Rest/1.5),4,1200);
            auto A=Seat(Drive.At(T,0.));
            for (int I=1;I<=Cuts;++I)
            {
                const auto B=Seat(Drive.At(T,Rest*I/Cuts));
                Belt(Out,A,B);
                A=B;
            }
        }
        else
        {
            for (int I=0;I<Wheels;++I)
            {
                auto A=Seat(Drive.SpanAt(T,I,0));
                for (int K=1;K<=LoopDynamics::Segments;++K)
                {
                    const auto B=Seat(Drive.SpanAt(T,I,K));
                    Belt(Out,A,B);
                    A=B;
                }
            }
            const int Marks=FMath::Clamp(FMath::RoundToInt32(Drive.CircuitCm()/70.),3,8);
            for (int I=0;I<Marks;++I)
            {
                const auto A=Seat(Drive.At(T,Drive.PhaseCm()+I*Drive.CircuitCm()/Marks));
                const FVector N=A.Outward,U=FVector::ForwardVector^N;
                const auto Accent=!I ? Vermilion : T.Engaged ? Bronze : Gunmetal;
                const FVector P=A.At(-2.06,-.16),D=U*1.06,H=N*.65;
                Out.Face(P-D-H,P+D-H,P+D+H,P-D+H,-FVector::ForwardVector,Accent);
                const FVector Top=A.At(0.,.67),Across=FVector::ForwardVector*2.06;
                Out.Face(Top-Across-D,Top-Across+D,Top+Across+D,Top+Across-D,N,Accent);
            }
        }
        checkSlow(First || Out.Cursor==Points.Num());
    }
};
}
