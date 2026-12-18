#pragma once

#include "ForgeLoopArt.h"
#include "Machine.h"
#include "StrandMesh.h"

namespace Ingenuity
{
// Local cm. Fixed contacts use the same rim centres as the hardware.
// These spans follow the paid lengths and signed drive reactions. They
// never supply a second torque, change charge, or write the fluid stores.
struct FMillRigging
{
    Forge::Track Chain,Belt;
    Forge::FLoopArt Generator,SawBand;
    FStrandMesh Fall,Top,Feed,Supply,Return;
    Slide Bearing,WindSpeed,Pressure;
    double LastLift=0.,LastTorque=0.,VaneAngle=0.;
    bool Reeved=false,Wired=false,SawVisible=false;

    void Build(USceneComponent* Root,UMaterialInterface* Finish,TArray<TArray<USceneComponent*>>& Groups)
    {
        using Forge::Sheave;
        const double R=Forge::SprocketRadius(12,4.5);
        const std::array Pair{Sheave{-65.,105.,R,-32.,12,4.5},Sheave{-65.,37.,R,-32.,12,4.5}};
        const std::array Wheels{Sheave{-60.,29.,5.,-80.},Sheave{0.,29.,10.,-80.}};
        Chain=Forge::Route(Pair,true);
        Belt=Forge::Route(Wheels,false);
        Generator.Build(Root,Finish,Chain,-32.,true);
        SawBand.Build(Root,Finish,Belt,-80.,false);
        auto Add=[&](int Stage,USceneComponent* Part){if (Part) Groups[Stage].Add(Part);};
        Add(4,Generator.MovingMesh());
        Add(5,SawBand.MovingMesh());
        Add(5,SawBand.BandMesh());
        for (auto* Line:{&Fall,&Top,&Feed})
        {
            Line->Build(Root,Finish,1.05,Millwright::Cream);
            Line->Body.Bend=.08;
            Line->Body.Stiffness=Flex::HoistStiffness;
            Add(3,Line->Mesh);
        }
        Supply.Build(Root,Finish,.86,FLinearColor(.61f,.055f,.021f,.62f));
        Return.Build(Root,Finish,.86,FLinearColor(.034f,.12f,.21f,.63f));
        Add(4,Supply.Mesh);
        Add(4,Return.Mesh);
    }
    bool Awake() const
    {
        return WindSpeed.Moving(0.) || Pressure.Moving(0.) ||
            (Reeved && (Top.Awake() || Fall.Awake() || Feed.Awake())) ||
            (Wired && (Generator.Awake() || Supply.Awake() || Return.Awake())) ||
            (SawVisible && SawBand.Awake());
    }
    void Update(const Machine& M,int Visible,bool Tool,double Dt,double WindYaw)
    {
        Reeved=Visible>=3; Wired=Visible>=4; SawVisible=Tool;
        const double Rate=M.Meter.LiftW/M.Weight;
        if (Reeved)
        {
            if (std::abs(Rate-LastLift)>.006)
            {
                const double Impulse=std::clamp(115.*(Rate-LastLift),-30.,30.);
                Top.Kick({0.,0.,-Impulse});
                Fall.Kick({-Impulse,0.,0.});
            }
            const double Base=54.+100.*M.Height;
            Fall.Update({-10.,125.,215.},{-10.,125.,Base},215.-Base,Dt);
            Top.Update({-10.,35.,225.},{-10.,115.,225.},80.12,Dt);
            Feed.Update({-10.,25.,105.},{-10.,25.,215.},110.,Dt);
        }
        LastLift=Rate;
        if (Wired)
        {
            const double Load=M.Unloaded || M.Mode==Lift || M.Motion.Braking || M.Speed==0. ? 0. : 19.;
            Generator.Update(Chain,M.Angle,Dt,Load/.086);
            if (std::abs(M.Meter.DriveNm-LastTorque)>1.)
            {
                const double Push=std::clamp((M.Meter.DriveNm-LastTorque)*.55,-16.,16.);
                Supply.Kick({-Push,0.,0.}); Return.Kick({-.8*Push,0.,0.});
            }
            LastTorque=M.Meter.DriveNm;
            Supply.Update({-51.,91.,252.},{-51.,127.5,252.},38.,Dt);
            Return.Update({-51.,127.5,252.},{-51.,164.,252.},38.,Dt);
        }
        if (Tool)
        {
            const double Force=M.Motion.Saw.Speed>0. ? (M.Tool.DragNm+
                M.Tool.Radius*M.Tool.CuttingN*std::abs(std::sin(M.Tool.Angle)))/.1 : 0.;
            SawBand.Update(Belt,M.Tool.Angle*M.Tool.Ratio,Dt,Force);
        }
        // A light vane on the disengaged side of the clutch can coast.
        // The dial senses dynamic pressure in the return riser only.
        WindSpeed.To(M.Wind ? M.Speed : 0.,M.Wind ? 15. : 6.,Dt);
        VaneAngle=std::fmod(VaneAngle+WindSpeed.At*Dt,2.*UE_DOUBLE_PI);
        Pressure.To(M.Motion.Pump.Speed>0. ? M.Meter.Motor.PumpPressurePa : 0.,18.,Dt);
        if (M.Wind)
            Bearing.To(Bearing.At+FMath::FindDeltaAngleDegrees(Bearing.At,WindYaw),6.,Dt);
    }
};
}
