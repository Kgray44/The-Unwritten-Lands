#pragma once

#include "SurveyPlunge.h"
#include "../../Verdant/Zephyr/Curtain.h"
#include "../../Verdant/Zephyr/Billow.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

// A packet carries its own impact location. A later change in where the
// waterfall strikes must not pull all older splashes and foam along with it.
namespace WayfinderII::SurveyHost
{
namespace Airborne=Verdant::Zephyr::Curtain;

struct FSurveyRebound
{
    static constexpr int32 First=22,Count=12,MistIndex=28;
    static constexpr int32 Fine=MistIndex-2;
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
        Verdant::Zephyr::Billow::Flight Air[MistIndex-Fine+1];
    };
    TArray<FStream> Columns;
    FVector2D Wind=FVector2D::ZeroVector;
    double Seconds=0.;
    double Elapsed=0.;
    double Gust=0.,Amount=0.;
    // The 48-frame counter advances only in the editor. Disable its
    // observations in the game so a long visit cannot overflow Held.
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    int32 Frames=0;
#else
    static constexpr int32 Frames=48;
#endif
    int32 Released=0,Held=0,Visible=0,Retired=0;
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

    // Reuse the last three airborne positions. Each stream keeps the
    // same packet count and the same exact contact test as the control.
    bool Rolling=false;
    bool HasView=false;
    FVector Eye=FVector::ZeroVector;
    int32 Beads=0;
    double Highest=0.;

    void View(UWorld* World,FVector Origin)
    {
        // ProvinceBillow is now the standalone survey default. The negative
        // switch wins even on older routes that still pass the trial flag.
        static const bool Disabled=FParse::Param(FCommandLine::Get(),TEXT("NoProvinceBillow"));
        Rolling=!Disabled && Enabled() && World && World->GetNetMode()==NM_Standalone;
        if (!Rolling) return;
        const auto* Camera=UGameplayStatics::GetPlayerCameraManager(World,0);
        HasView=Camera!=nullptr;
        if (HasView) Eye=Camera->GetCameraLocation()-Origin;
    }

    template<class Contact>
    void Spray(int32 I,int32 J,const FSurveyPlunge& Jet,double Phase,double Wobble,
               const Contact& Sample,FVector& Centre,FVector& Axis,FVector& W,double& Density,double& Bright)
    {
        const bool Cloud=J==MistIndex;
        const double Period=Cloud ? 2.15+.28*Wobble : .96+.18*Wobble;
        const double Age=FMath::Fmod(Seconds/Period+Phase,1.)*Period;
        const auto& Packet=Columns[I].Packets[J-First];
        const double Last=Packet.Birth;
        const FVector Start=Release(I,J,Age,Jet,Sample);
        const bool NewPacket=Last!=Packet.Birth;
        Centre=Start;
        W=Axis=FVector::ZeroVector;
        Density=Bright=0.;
        auto& Air=Columns[I].Air[J-Fine];
        if (!Packet.Wet || Amount<=0. || (NewPacket && Age>=Elapsed))
        {
            Air.Age=-1.;
            return;
        }
        namespace B=Verdant::Zephyr::Billow;
        const auto State=[](FVector V){return B::Point{V.X,V.Y,V.Z};};
        const auto Vec=[](B::Point V){return FVector(V.X,V.Y,V.Z);};
        if (NewPacket)
        {
            Air.Start(State(Start),State(Jet.Forward),.01*(Jet.Lip.Z-Jet.PoolZ),
                (I+.5)/FSurveyPlunge::Streams,Packet.Birth,Phase,Period,Cloud);
        }
        const auto Clear=[&](B::Point At)
        {
            double Depth=0.;
            const double Level=Jet.Receiving(Vec(At),&Depth);
            return Depth>3. ? At.Z-Level : 0.;
        };
        const auto Drop=Air.Step(Age,Elapsed,{Wind.X,Wind.Y,0.},Gust,Clear);
        if (Drop.Density<=0.) return;
        const FVector P=Vec(Drop.P);
        FVector Rise=Vec(Drop.Rise);
        FVector Width=Jet.Across*Drop.Width.X+Jet.Forward*Drop.Width.Y;
        if (!Cloud && HasView)
        {
            // Face only the fine bead cross-section to the actual lens.
            // Its centre and drift stay in the original survey frame.
            const FVector Ray=(Eye-P).GetSafeNormal();
            const FVector Projected=Rise-Ray*FVector::DotProduct(Rise,Ray);
            if (Projected.SizeSquared()>.0001)
            {
                const FVector Long=Projected.GetSafeNormal();
                Width=FVector::CrossProduct(Ray,Long)*Drop.Width.X;
                Rise=Long*FMath::Max(Drop.Width.X,Projected.Size());
            }
        }
        for (const FVector& V:{P-Width-Rise,P-Width+Rise,P+Width-Rise,P+Width+Rise})
        {
            if (Clear(State(V))<=0.)
            {
                if (Cloud)
                {
                    Air.Age=-1.;
                    if (Frames<48) ++Retired;
                }
                return;
            }
        }
        Centre=P;
        W=Width;
        Axis=Rise;
        Density=Amount*Drop.Density;
        Bright=Drop.Light;
        if (Frames<48 && Density>0.)
        {
            if (Cloud)
            {
                ++Visible;
                Travel=FMath::Max(Travel,FVector::Dist2D(P,Start));
                Highest=FMath::Max(Highest,P.Z-Start.Z);
            }
            else ++Beads;
        }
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
