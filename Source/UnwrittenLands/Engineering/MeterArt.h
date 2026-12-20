#pragma once
#include "Probes.h"
#include "ForgeWiringArt.h"
#include "StrandMesh.h"
#include "WireContact.h"

namespace Ingenuity::Forge
{
// A removable centre-zero instrument on the outside of the right rail.
// No contact here adds a circuit branch or changes the installed cables.
struct FBenchMeter
{
    using MeshRef=TWeakObjectPtr<UProceduralMeshComponent>;
    struct FCord
    {
        FStrandMesh Span;
        Jacket::Sweep<12> Trace{};
        MeshRef Clip;
        bool Exposed=false;
        double Gauge=.27;
        Spatial::ProbeTip Tip{};
        FVector End=FVector::ZeroVector;
        double Length=0.;
    };
    FCord Leads[2];
    MeshRef Case,Pointer;
    TWeakObjectPtr<UMaterialInterface> Finish;
    Spatial::Probes Contacts;
    std::uint32_t Geometry=0;
    double Deflection=0.;
    static FVector Centre() {return {-85.,257.,144.};}
    static FVector Socket(int I) {return Centre()+FVector(-7.,I ? 5. : -5.,-12.);}
    static FLinearColor JacketColor(int I) {return I ? WiringArt::Rubber : WiringArt::LiveRed;}
    static void Drop(MeshRef& M)
    {
        if (auto* Current=M.Get()) Current->DestroyComponent();
        M.Reset();
    }
    void Clear()
    {
        Contacts.Clear();
        Drop(Case); Drop(Pointer);
        Geometry=0; Deflection=0.;
        for (auto& Lead:Leads)
        {
            Drop(Lead.Clip); Lead.Span.Clear();
            Lead.Exposed=false; Lead.Tip={}; Lead.Trace={};
        }
    }
    bool Open(USceneComponent* Root)
    {
        if (Case.IsValid() && Pointer.IsValid()) return true;
        if (!IsValid(Root) || !Root->IsRegistered() || !Finish.IsValid()) return false;
        Clear();
        using namespace Millwright;
        FJoinery Body;
        Body.Rail({5.,0.,0.},{118.,0.,0.},5.,5.,Gunmetal,FVector::UpVector);
        Body.Rail({0.,0.,-14.},{0.,0.,10.},9.,21.,Enamel);
        ForgeArt::FPattern Face{Body,2.};
        Face.Pin({-4.7,0.,0.},9.8,.65,Cream,48);
        Face.Ring(-5.68,-4.2,9.15,10.25,Bronze,48);
        for (int Tick=-12;Tick<=12;++Tick)
        {
            const auto D=ForgeArt::Radial(UE_DOUBLE_PI*.5-Tick*UE_DOUBLE_PI/24.);
            Body.Rail(D*(Tick%3 ? 7.9 : 7.2)-FVector(5.15,0.,0.),
                D*8.8-FVector(5.15,0.,0.),.2,Tick%3 ? .15 : .32,Tick>0 ? Vermilion : Gunmetal);
        }
        Face.Pin({-5.5,0.,0.},.92,1.3,Bronze,12);
        for (int I=0;I<2;++I)
        {
            const FVector Jack=Socket(I)-Centre();
            Face.Pin(Jack+FVector(1.25,0.,0.),1.49,2.9,JacketColor(I),12);
            Face.Pin(Jack,.68,.7,Bronze,12);
            const FVector Mark=Jack+FVector(2.25,0.,3.);
            Body.Rail(Mark-FVector(0.,1.,0.),Mark+FVector(0.,1.,0.),.5,.35,Cream);
            if (!I) Body.Rail(Mark-FVector(0.,0.,1.),Mark+FVector(0.,0.,1.),.5,.35,Cream);
        }
        Case=Body.FinishOn(Root,Finish.Get());
        FJoinery Needle;
        Needle.Rail({0.,0.,-1.4},{0.,0.,7.7},.22,.35,WiringArt::Rubber);
        Needle.Rail({0.,0.,5.8},{0.,0.,8.45},.24,.35,Vermilion);
        Pointer=Needle.FinishOn(Root,Finish.Get());
        if (!Case.IsValid() || !Pointer.IsValid() || !Case->IsRegistered() || !Pointer->IsRegistered())
        {Clear();return false;}
        Case->SetRelativeLocation(Centre());
        Pointer->SetRelativeLocation(Centre()-FVector(5.74,0.,0.));
        Pointer->SetVisibility(false);
        return true;
    }
    void Present(const Layout& L,std::uint32_t Revision,const Spatial::ProbeSample& Sample,double Dt,Flex::Point Wind)
    {
        if (!Case.IsValid() || !Pointer.IsValid() || !Finish.IsValid()) return;
        auto* Root=Case->GetAttachParent();
        if (!IsValid(Root)) {Clear();return;}
        if (Pointer->IsVisible()!=Sample.Volts.has_value()) Pointer->SetVisibility(Sample.Volts.has_value());
        if (Sample.Volts)
        {
            const double Goal=*Sample.Volts*(UE_DOUBLE_PI/120.);
            const double Old=Deflection;
            Deflection=std::abs(Goal-Old)<1.e-5 ? Goal : Goal+(Old-Goal)*std::exp(-Dt*18.);
            if (Deflection!=Old) Pointer->SetRelativeRotation(FQuat(FVector::ForwardVector,-Deflection));
        }
        bool Changed[2]{};
        for (int I=0;I<2;++I)
        {
            auto& Lead=Leads[I];
            const auto& Tip=I ? Sample.Black : Sample.Red;
            const int Slot=L.Index(Tip.Owner);
            if (!Tip.Owner || Slot<0)
            {
                if (Lead.Exposed) {Drop(Lead.Clip);Lead.Span.Clear();Lead.Trace={};}
                Lead.Tip={}; Lead.Exposed=false;
                continue;
            }
            const bool Moved=Lead.Tip.Owner!=Tip.Owner || Lead.Tip.Pin!=Tip.Pin;
            const auto Start=Socket(I);
            if (!Lead.Exposed || !Lead.Clip.IsValid() || !Lead.Span.LiveMesh())
            {
                Drop(Lead.Clip);
                Millwright::FJoinery Clip;
                const auto Colour=JacketColor(I);
                for (double Jaw:{-1.,1.})
                {
                    Clip.Rail({0.,0.,Jaw*.5},{-2.4,0.,Jaw*.86},.6,.65,Millwright::Bronze);
                    Clip.Rail({-2.4,0.,Jaw*.86},{-7.,0.,Jaw*.46},.8,.84,Colour);
                }
                Clip.Rail({-6.,0.,0.},{-9.,0.,0.},1.,1.,Colour,FVector::UpVector);
                Lead.Clip=Clip.FinishOn(Root,Finish.Get());
                Lead.Span.Build(Root,Finish.Get(),Lead.Gauge,Colour);
                Lead.Exposed=Lead.Clip.IsValid() && Lead.Span.LiveMesh();
                if (!Lead.Exposed) {Drop(Lead.Clip);Lead.Span.Clear();continue;}
                Lead.Tip={};
            }
            const bool Fresh=Moved || !Lead.Tip.Owner;
            if (Fresh || Revision!=Geometry)
            {
                const auto& Part=L.Parts[Slot];
                const FVector Post(Tip.CentreCm.X,Tip.CentreCm.Y,Tip.CentreCm.Z);
                const FQuat Basis=FQuat(FVector::UpVector,Part.Yaw)*FQuat(FVector::RightVector,Part.Tilt)*
                    FQuat(FVector::ForwardVector,Part.PlateDevice() ? Part.Spin : 0.);
                const auto Rotation=Basis*FQuat(FVector::UpVector,I ? -.24 : .24);
                Lead.Clip->SetRelativeLocationAndRotation(Post,Rotation);
                Lead.End=Post+Rotation.RotateVector(FVector(-9.,0.,0.));
                const double D=(Start-Lead.End).Size();
                Lead.Length=D+FMath::Min(14.,.055*D);
                const Wire TestCord{0,Tip.Owner,0,Tip.Pin,0};
                const auto Nearby=Jacket::Nearby(L,-1,{Start.X,Start.Y,Start.Z},
                    {Lead.End.X,Lead.End.Y,Lead.End.Z},Lead.Length,Lead.Gauge,0,nullptr,&TestCord);
                if (Fresh) {Lead.Trace={}; Lead.Span.Body.Reset();}
                Lead.Span.Body.PlaneNormal={0.,0.,1.};
                Lead.Span.Body.PlaneOffset=2.+Lead.Gauge;
                Lead.Span.Body.SetContacts(Nearby);
                Lead.Tip=Tip;
            }
            Lead.Trace.Begin(Lead.Span.Body);
            Changed[I]=Lead.Span.Simulate(Start,Lead.End,Lead.Length,Dt,Wind,.08);
            if (Fresh) Lead.Trace.Begin(Lead.Span.Body);
        }
        Geometry=Revision;
        Jacket::Resolve(Leads,2,Changed,Dt);
        for (int I=0;I<2;++I) if (Changed[I]) Leads[I].Span.Publish();
    }
};
}
