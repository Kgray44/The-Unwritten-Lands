#pragma once
#include "PartsTray.h"
#include "LeadRoute.h"

namespace WayfinderII::Jig
{
inline const Model::Reading* HoistReading(const Model::Snapshot& S,Model::Id Id)
{
    if (!Id || S.Read.Status!=Model::Result::Available) return nullptr;
    const int I=S.Installed.Index(Id);
    if (I<0 || S.BySlot[I].Owner!=Id) return nullptr;
    const auto K=S.Installed.Parts[I].Type;
    return K==Kind::Load || K==Kind::Drum || K==Kind::Limit ? &S.BySlot[I] : nullptr;
}

struct WinchStep
{
    const char* Title;
    const char* Detail;
    std::optional<Kind> Stock={};
    // Match only the actual handle in the recognized circuit.
    Model::Id SwitchToOpen=0;
};

// Advice follows this snapshot, including removals, reversed leads and undo.
// Never issue an edit, pick a part for the player or advance a saved tutorial.
inline WinchStep WinchGuide(const Model::Snapshot& S)
{
    const auto& L=S.Installed;
    if (S.Read.Status!=Model::Result::Available) return {"Winch","Waiting for the bench"};
    if (!L.Count) return {"Electric winch    /    Make power","Choose Starter to fit a crank, belt and generator"};
    if (S.Overload || S.Overcurrent) return {"Drive interrupted","Open both switches. Check the drive and load before restarting."};
    const Part *Gen=nullptr,*Pack=nullptr,*Motor=nullptr,*Drum=nullptr,*Load=nullptr,*Stop=nullptr;
    int Switches=0,Shafts=0,Bearings=0,Gears=0;
    const WinchStep Custom{"Custom circuit","Inspect the posts and battery. Guide uses two switches and one motor."};
    for (int I=0;I<L.Count;++I)
    {
        const auto& P=L.Parts[I];
        switch (P.Type)
        {
        case Kind::Generator: if (Gen) return Custom; Gen=&P; break;
        case Kind::Battery: if (Pack) return Custom; Pack=&P; break;
        case Kind::Motor: if (Motor) return Custom; Motor=&P; break;
        case Kind::Drum: Drum=&P; break;
        case Kind::Load: Load=&P; break;
        case Kind::Limit: Stop=&P; break;
        case Kind::Switch: if (++Switches>2) return Custom; break;
        case Kind::Gear: ++Gears; break;
        case Kind::Bearing: ++Bearings; break;
        case Kind::Shaft: ++Shafts; break;
        default: if (P.Terminal()) return Custom; break;
        }
    }
    if (!Gen) return {"Make power","Fit a generator to a driven shaft",Kind::Generator};
    if (!Switches) return {"Charge circuit","Place an open switch above the generator    Y 25   Z 232 cm",Kind::Switch};
    if (!Pack) return {"Store energy","Place the battery high on the right    Y 65   Z 198 cm",Kind::Battery};
    auto Linked=[&](Model::Id A,int Pa,Model::Id B,int Pb){
        for (int I=0;I<L.Wires;++I)
            if (L.Cables[I].Uses(A,Pa) && L.Cables[I].Uses(B,Pb)) return true;
        return false;
    };
    const Part *Charge=nullptr,*Run=nullptr;
    for (int I=0;I<L.Count;++I)
    {
        const auto& P=L.Parts[I];
        if (P.Type!=Kind::Switch) continue;
        if (Linked(Gen->Id,0,P.Id,0) && Linked(P.Id,1,Pack->Id,0) && Linked(Pack->Id,1,Gen->Id,1))
            Charge=&P;
        else Run=&P;
    }
    BatteryCircuit Complete;
    const auto Next=BatteryHint(L,&Complete);
    if (!Charge)
    {
        if (Next) return {"Wire the charging loop",Next->Text};
        if (!L.Wires) return {"Choose the charge switch","Connect generator + to its + post"};
        return Custom;
    }
    const auto* Cell=BatteryReading(S,Pack->Id);
    if (!Cell || !Cell->StoredJ || !std::isfinite(*Cell->StoredJ)) return {"Battery","Stored energy unavailable"};
    const auto* V=Load ? HoistReading(S,Load->Id) : nullptr;
    const bool Raised=V && V->HeightM && *V->HeightM>0.;
    if (Run && Run->Closed && (Charge->Closed || S.Turning || *Cell->StoredJ<=0.))
        return {"Isolate the motor","Open the run switch before charging"};
    if (Charge->Closed)
    {
        if (!S.Turning) return {"Store energy","Crank for about 60 seconds. Watch the battery joules."};
        if (*Cell->StoredJ>0.) return {"Charging","After about 60 seconds, open the charge switch and brake."};
        return {"Check battery current","Let the drive spin up. Check the belt if charge stays at zero."};
    }
    if (*Cell->StoredJ<=0.) return {"Battery empty","Close the charge switch, then select Crank"};
    if (S.Turning) return {"Charge isolated","Select Brake and wait for the shafts to stop"};
    if (!Motor)
    {
        if (Bearings<3) return {"Make a separate drive","Fit a bearing on the far right    Y 195   Z 142 cm",Kind::Bearing};
        if (Shafts<3) return {"Support the motor","Place a shaft through the new bearing",Kind::Shaft};
        return {"Electric drive","Seat a motor on that shaft. Leave space behind it.",Kind::Motor};
    }
    if (!Drum)
    {
        if (!Gears) return {"More pull    /    2 to 1 reduction","Place the suggested 20-tooth gear on the motor shaft",Kind::Gear};
        if (Gears==1 && Bearings<4) return {"Support the output","Put a bearing 60 cm left of the motor    Y 135   Z 142 cm",Kind::Bearing};
        if (Gears==1 && Shafts<4) return {"Add the output shaft","Snap a shaft through the new bearing",Kind::Shaft};
        if (Gears==1) return {"Mesh a 40-tooth gear at depth 26 cm","Place the follower on the output shaft. Check that the teeth mesh.",Kind::Gear};
        return {"Fit the drum at depth -15 cm","Choose the large gear's shaft. Smaller drums give more pull.",Kind::Drum};
    }
    if (!Load && !Gears) return {"Direct drive","Aim below the right rim. A heavy load may stall.",Kind::Load};
    if (!Load) return {"Suspend the load","Aim under the left rim after one gear pair    Y 130   Z 35 cm",Kind::Load};
    if (!RopeSeat(*Drum,*Load)) return {"Align the rope","Place the load below a drum edge at the same depth"};
    if (!Stop) return {"Automatic stop","Place a limit switch above the load    Y 130   Z 85 cm",Kind::Limit};
    if (!LimitSeat(*Load,*Stop)) return {"Align the roller","Move the limit above the load guide"};
    if (!Run) return {"Separate run switch","Mount a second open switch    Y 112   Z 215 cm",Kind::Switch};
    const bool Reversed=L.Wires==6 && Linked(Pack->Id,0,Run->Id,0) &&
        Linked(Run->Id,1,Motor->Id,1) && Linked(Motor->Id,0,Pack->Id,1);
    if (Reversed)
    {
        if (!V || !V->HeightM || !std::isfinite(*V->HeightM) || *V->HeightM<0.)
        {
            if (Run->Closed) return {"Height unavailable","Open the run switch and inspect the load",{},Run->Id};
            return {"Reverse connected","Inspect the load before operating the switch"};
        }
        if (Run->Closed)
        {
            if (!Raised) return {"On bed","Open the run switch now to save charge",{},Run->Id};
            return {V->HoistStatus ? V->HoistStatus : "Reverse connected",
                "Open the run switch to hold. Open it as soon as the load reaches the bed.",{},Run->Id};
        }
        if (!Raised) return {"Restore the stop","Remove both motor leads. Wire through the limit again."};
        return {"Reverse connected","Close the run switch to lower. Open it at the bed."};
    }
    if (Raised && !Run->Closed && V->LineMps && *V->LineMps==0.)
    {
        const int Out=int(Linked(Run->Id,1,Stop->Id,0))+int(Linked(Stop->Id,1,Motor->Id,0))+
            int(Linked(Motor->Id,1,Pack->Id,1));
        const int Back=int(Linked(Run->Id,1,Motor->Id,1))+int(Linked(Motor->Id,0,Pack->Id,1));
        if (!Linked(Pack->Id,0,Run->Id,0) || L.Wires!=4+Out+Back || (Out && Back)) return Custom;
        if (Out)
            return {"To lower    /    Keep both switches open","Remove the two limit leads and the motor return"};
        return {"Reverse at rest","Wire run - to motor - and motor + to battery -"};
    }
    if (Next) return {"Wire through the stop",Next->Text};
    if (Complete.Run!=Run->Id || Complete.Charge!=Charge->Id || L.Wires!=7) return Custom;
    if (Stop->Pressed && Run->Closed)
        return {"Limit pressed    /    Open circuit","Open the run switch before reversing the motor",{},Run->Id};
    if (Stop->Pressed) return {"Limit pressed","Inspect the load before reversing the motor"};
    if (!Run->Closed) return {"Test the lift","Close the run switch. Open it to hold the load."};
    return {V && V->HoistStatus ? V->HoistStatus : "Run switch closed","Inspect the load for height and tension. Open the switch to hold."};
}

// Only for a newly lifted gear at an explicit step of the suggested rig.
// A moved part or a different gear train always keeps its existing settings.
inline WinchStock WinchBlank(const Model::Snapshot& S,bool Guiding,Kind Stock)
{
    WinchStock Offer;
    if (!Guiding || (Stock!=Kind::Gear && Stock!=Kind::Bearing && Stock!=Kind::Shaft) ||
        WinchGuide(S).Stock!=Stock) return Offer;
    Offer.Shaft=Stock==Kind::Shaft;
    if (Offer.Shaft) return Offer;
    const auto& L=S.Installed;
    const Part* Driver=nullptr;
    const Part* Motor=nullptr;
    for (int I=0;I<L.Count;++I)
    {
        if (L.Parts[I].Type==Kind::Motor) Motor=&L.Parts[I];
        if (L.Parts[I].Type==Kind::Gear) Driver=&L.Parts[I];
    }
    if (!Driver)
    {
        if (Stock==Kind::Gear) Offer.Teeth=20;
        return Offer;
    }
    if (!Motor || Driver->Teeth.Count!=20 || Driver->Teeth.Module!=2. ||
        std::abs(Driver->Pos.X-26.)>=.01 || Driver->Axis().X<.999999) return Offer;
    for (int I=0;I<L.Count;++I)
    {
        const auto& Axle=L.Parts[I];
        if (Axle.Type!=Kind::Shaft || !Compare(*Driver,Axle).Connected() || !Compare(*Motor,Axle).Connected()) continue;
        if (Stock==Kind::Gear) Offer.Teeth=40;
        else
        {
            const double Spacing=Driver->Radius+Make(Kind::Gear,40).Radius;
            Offer.Bearing=Vec{Make(Kind::Bearing).Pos.X,Driver->Pos.Y-Spacing,Driver->Pos.Z};
        }
        break;
    }
    return Offer;
}
}
