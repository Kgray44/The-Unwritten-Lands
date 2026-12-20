#pragma once

#include "SurveyPlunge.h"
#include "../../Verdant/Zephyr/Curtain.h"

// A packet carries its own impact location. A later change in where the
// waterfall strikes must not pull all older splashes and foam along with it.
namespace WayfinderII::SurveyHost
{
namespace Airborne=Verdant::Zephyr::Curtain;

struct FSurveyRebound
{
    static constexpr int32 First=22,Count=12,MistIndex=28;
    struct FPacket
    {
        double Birth=-1.e9;
        FVector From=FVector::ZeroVector;
        bool Wet=false;
    };
    struct FStream
    {
        FPacket Packets[Count];
        Airborne::Lane Mist;
    };
    TArray<FStream> Columns;
    FVector2D Wind=FVector2D::ZeroVector;
    double Seconds=0.;
    double Elapsed=0.;
    double Gust=0.,Amount=0.;
    int32 Frames=0,Released=0,Held=0,Visible=0,Retired=0;
    double Error=0.,Travel=0.,Least=1.e6;

    bool Enabled() const { return !Columns.IsEmpty(); }
    void Begin(double Now,double Dt,FVector2D Air,double Front,double Density)
    {
        Seconds=Now;
        Elapsed=Dt;
        Wind=Air;
        Gust=Front;
        Amount=FMath::Clamp(Density,0.,1.);
    }

    template<class Contact>
    FVector Release(int32 I,int32 J,double Age,const FSurveyPlunge& Jet,const Contact& Sample)
    {
        auto& Packet=Columns[I].Packets[J-First];
        const double Born=Seconds-Age;
        if (FMath::Abs(Born-Packet.Birth)>.000001)
        {
            // Time advances while the view is away. The next visible
            // packet may have the same age and a different birth.
            if (J==MistIndex)
            {
                auto& Mist=Columns[I].Mist;
                Mist.Active=false;
                Mist.Previous=-1.;
            }
            Packet.Birth=Born;
            Packet.From=Sample(I,Born);
            double Depth=0.;
            const double Gap=FMath::Abs(Jet.Receiving(Packet.From,&Depth)-Packet.From.Z);
            Packet.Wet=Depth>3. && Gap<.1;
            if (Frames<48)
            {
                Error=FMath::Max(Error,Gap);
                Least=FMath::Min(Least,Depth);
                ++Released;
            }
        }
        else if (Frames<48) ++Held;
        return Packet.From;
    }

    bool Supported(int32 I,int32 J) const
    {
        return Columns[I].Packets[J-First].Wet;
    }

    // The last splash in each stream becomes a gust-carried wisp. Other
    // spray stays ballistic. The mist dies at the bank or the pool.
    void Puff(int32 I,const FSurveyPlunge& Jet,FVector Start,double Age,double Phase,
              FVector& P,FVector& Rise,FVector& W,double& Density)
    {
        auto& Lane=Columns[I].Mist;
        P=Start;
        Rise=W=FVector::ZeroVector;
        Density=0.;
        if (!Supported(I,MistIndex)) return;
        const auto State=[](FVector V){return Airborne::Point{V.X,V.Y,V.Z};};
        const auto Vec=[](Airborne::Point V){return FVector(V.X,V.Y,V.Z);};
        Lane.Toe={State(Start),State(Jet.Forward),Phase,
            Airborne::Ease(.35,11.,(Jet.Lip.Z-Jet.PoolZ)*.01)};
        const auto Clear=[&](Airborne::Point At)
        {
            double Depth=0.;
            const double Level=Jet.Receiving(Vec(At),&Depth);
            return Depth>3. ? At.Z-Level : 0.;
        };
        const auto Fragment=Lane.Step(Age,Elapsed,{Wind.X,Wind.Y,0.},Gust,Clear);
        if (Fragment.Alpha<=0.) return;
        const FVector Centre=Vec(Fragment.Centre),Width=Vec(Fragment.Across),Height=Vec(Fragment.Rise);
        for (const FVector& V:{Centre-Width-Height,Centre-Width+Height,Centre+Width-Height,Centre+Width+Height})
        {
            if (Clear(State(V))<=0.)
            {
                Lane.Active=false;
                if (Frames<48) ++Retired;
                return;
            }
        }
        P=Centre;
        W=Width;
        Rise=Height;
        Density=Amount*Fragment.Alpha;
        if (Frames<48 && Density>0.)
        {
            ++Visible;
            Travel=FMath::Max(Travel,FVector::Dist2D(Centre,Start));
        }
    }
};
}
