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

// Match physical posts, including reversed installation order. The four
// locations suggest unfinished wiring only. Never infer a live role from Y/Z.
struct ReturnPath
{
    Model::Id Switch[4]={};
    std::optional<CircuitHint> Next;
    bool Complete=false;
    const char* Role(Model::Id Item) const
    {
        constexpr const char* Names[]={"Up feed","Up return","Down feed","Down return"};
        for (int I=0;I<4;++I) if (Item && Switch[I]==Item) return Names[I];
        return nullptr;
    }
};

inline WinchStep TwoStops(const Model::Snapshot& S,ReturnPath& Path)
{
    Path={};
    const auto& L=S.Installed;
    if (S.Read.Status!=Model::Result::Available) return {"Winch","Waiting for the bench"};
    const WinchStep Other{"Custom wiring","Check both limit switches and trace each motor lead"};
    const Part *Gen=nullptr,*Pack=nullptr,*Motor=nullptr,*Upper=nullptr,*Bed=nullptr,*Load=nullptr,*Drum=nullptr;
    const Part* Handles[5]={};
    int N=0;
    for (int I=0;I<L.Count;++I)
    {
        const auto& P=L.Parts[I];
        if (P.Type==Kind::Switch)
        {
            if (N==5) return Other;
            Handles[N++]=&P;
            continue;
        }
        const Part** Slot=nullptr;
        switch (P.Type)
        {
        case Kind::Generator: Slot=&Gen; break;
        case Kind::Battery: Slot=&Pack; break;
        case Kind::Motor: Slot=&Motor; break;
        case Kind::Limit: Slot=P.BedRoller() ? &Bed : &Upper; break;
        case Kind::Load: Slot=&Load; break;
        case Kind::Drum: Slot=&Drum; break;
        default: if (P.Terminal()) return Other; continue;
        }
        if (*Slot || !P.Id) return Other;
        *Slot=&P;
    }
    if (!Gen || !Pack || !Motor || !Load || !Drum || !Bed || !RopeSeat(*Drum,*Load)) return Other;
    if (!BedSeat(*Load,*Bed)) return {"Align the lower roller","Snap it level with the bed, 22 cm to the right"};
    if (!Upper) return {"Fit the upper stop","Mount a second limit above the load",Kind::Limit};
    if (Upper->BedRoller() || !LimitSeat(*Load,*Upper)) return {"Align the top roller","Move it above the guide"};
    auto Neighbour=[&](Model::Id Item,int Pin,int OtherPin){
        Model::Id Found=0;
        for (int I=0;I<L.Wires;++I)
        {
            const auto& W=L.Cables[I];
            if (!W.Uses(Item,Pin)) continue;
            const auto Candidate=W.A==Item ? W.B : W.A;
            if (Found || !W.Uses(Candidate,OtherPin)) return Model::Id(0);
            Found=Candidate;
        }
        return Found;
    };
    const auto ChargeId=Neighbour(Gen->Id,0,0);
    const Part* Charge=nullptr;
    const Part* Role[4]={};
    constexpr double Y[]={112.,145.,165.,205.}, Z[]={215.,215.,245.,215.};
    const auto Up=Neighbour(Upper->Id,0,1),Down=Neighbour(Bed->Id,0,1);
    for (int I=0;I<N;++I)
    {
        const auto* P=Handles[I];
        if (P->Id==ChargeId) {Charge=P; continue;}
        int Index=-1;
        if (L.Wires==13)
        {
            if (P->Id==Up) Index=0;
            else if (P->Id==Down) Index=2;
            else if (Neighbour(P->Id,1,1)==Motor->Id) Index=1;
            else if (Neighbour(P->Id,1,0)==Motor->Id) Index=3;
        }
        else for (int J=0;J<4;++J)
            if (std::abs(P->Pos.Y-Y[J])<=5. && std::abs(P->Pos.Z-Z[J])<=5.) Index=J;
        if (Index<0 || Role[Index]) return Other;
        Role[Index]=P;
    }
    if (!Charge || L.Wires<3 || L.Wires>13) return Other;
    const Model::Id B=Pack->Id,M=Motor->Id,A=Charge->Id,G=Gen->Id,T=Upper->Id,F=Bed->Id;
    auto IdAt=[&](int I){return Role[I] ? Role[I]->Id : Model::Id(0);};
    const auto U=IdAt(0),V=IdAt(1),D=IdAt(2),R=IdAt(3);
    const CircuitHint Steps[]={
        {{0,G,A,0,0},""},{{0,A,B,1,0},""},{{0,B,G,1,1},""},
        {{0,B,U,0,0},"Battery + to up feed +"},{{0,U,T,1,0},"Up feed - to top 0"},
        {{0,T,M,1,0},"Top 1 to motor +"},{{0,M,V,1,1},"Motor - to up return -"},
        {{0,V,B,0,1},"Up return + to battery -"},{{0,B,D,0,0},"Battery + to down feed +"},
        {{0,D,F,1,0},"Down feed - to bed 0 (right)"},{{0,F,M,1,1},"Bed 1 (left) to motor -"},
        {{0,M,R,0,1},"Motor + to down return -"},{{0,R,B,0,1},"Down return + to battery -"}};
    int Missing=-1,Matched=0;
    for (int I=0;I<13;++I)
    {
        bool Has=false;
        for (int J=0;J<L.Wires;++J)
            if (const auto& Q=Steps[I].Pair; L.Cables[J].Uses(Q.A,Q.From) && L.Cables[J].Uses(Q.B,Q.To))
            {Has=true; break;}
        if (Has) ++Matched;
        else if (I<3) return Other;
        else if (Missing<0) Missing=I;
    }
    if (Matched!=L.Wires) return Other;
    for (int I=0;I<4;++I) Path.Switch[I]=IdAt(I);
    Path.Complete=Missing<0;
    if (S.Overcurrent || S.Overload)
        return {"Drive interrupted","Open all five switches. Check the motor and both return paths."};
    if (S.Write.Why==Model::Reason::Busy) return {"Operation pending","Wait for the handle to settle"};
    auto Closed=[&](int I){return Role[I] && Role[I]->Closed;};
    const bool Lifting=Closed(0)||Closed(1),Lowering=Closed(2)||Closed(3);
    if ((Lifting && Lowering) || ((Lifting || Lowering) && (Missing>=0 || Charge->Closed || S.Turning)))
        return {"Isolate the motor","Open both feeds, then both returns before changing direction",{},Closed(0)?U:Closed(2)?D:Closed(1)?V:R};
    const auto* Cell=BatteryReading(S,B);
    if (!Cell || !Cell->StoredJ || !std::isfinite(*Cell->StoredJ)) return {"Battery","Stored energy unavailable"};
    if (Charge->Closed)
        return {"Charging circuit","Crank for about 75 seconds, then open the charge switch and brake"};
    if (S.Turning) return {"Charge isolated","Brake the crank before using the motor"};
    if (*Cell->StoredJ<=0.)
    {
        if (Lifting || Lowering) return {"Battery empty","Open both feeds and returns before charging"};
        return {"Battery empty","Close the charge switch and crank"};
    }
    if (Missing>=0)
    {
        constexpr const char* Mount[]={"Up feed    Y 112   Z 215","Up return    Y 145   Z 215",
            "Down feed    Y 165   Z 245","Down return    Y 205   Z 215"};
        for (int I=0;I<4;++I) if (!Role[I]) return {"Fit an open switch",Mount[I],Kind::Switch};
        Path.Next=Steps[Missing];
        return {"Wire the reversing switches",Steps[Missing].Text};
    }
    const auto* Live=HoistReading(S,Load->Id);
    if (!Live || !Live->HeightM || !Live->LineMps || !std::isfinite(*Live->HeightM) ||
        !std::isfinite(*Live->LineMps) || *Live->HeightM<0. || (Bed->Pressed && Upper->Pressed))
        return {"Check the lift","Open all four motor switches and inspect the load"};
    if (Lifting || Lowering)
    {
        const int Feed=Lifting ? 0 : 2,Back=Feed+1;
        const bool Cut=Lifting ? Upper->Pressed : Bed->Pressed;
        if (Cut || (Closed(Feed) && !Closed(Back)))
            return {Cut ? (Lifting ? "Upper limit open" : "Bed limit open") : "Isolate the feed",
                !Closed(Feed) ? (Lifting ? "Open up return" : "Open down return") :
                    !Closed(Back) ? (Lifting ? "Open up feed" : "Open down feed") :
                    Lifting ? "Open up feed, then up return" : "Open down feed, then down return",{},
                Closed(Feed) ? IdAt(Feed) : IdAt(Back)};
        if (Closed(Feed)) return {Live->HoistStatus ? Live->HoistStatus : "Motor connected",
            Lifting ? "Open up feed to hold" : "Open down feed to hold",{},IdAt(Feed)};
        if (*Live->LineMps!=0.) return {"Braking","Wait for the load to stop"};
        return {Lifting ? "Up return closed" : "Down return closed",
            Lifting ? "Close up feed to raise or open up return to isolate" :
                "Close down feed to lower or open down return to isolate"};
    }
    if (*Live->LineMps!=0. || S.Write.Why==Model::Reason::Moving) return {"Braking","Wait for the load to stop"};
    if (Upper->Pressed) return {"Upper limit open","Close down return, then down feed to lower"};
    if (Bed->Pressed) return {"Bed limit open","Close up return, then up feed to raise"};
    return {"Load between stops","Close one return, then its matching feed. Keep the other pair open."};
}

inline bool BedFitted(const Layout& L)
{
    for (int I=0;I<L.Count;++I) if (L.Parts[I].BedRoller()) return true;
    return false;
}

inline std::optional<CircuitHint> GuideLead(const Model::Snapshot& S,bool Guiding)
{
    if (!Guiding || !BedFitted(S.Installed)) return StarterHint(S.Installed);
    ReturnPath Path;
    TwoStops(S,Path);
    return Path.Next;
}

// Advice follows this snapshot, including removals, reversed leads and undo.
// Never issue an edit, pick a part for the player or advance a saved tutorial.
inline WinchStep WinchGuide(const Model::Snapshot& S)
{
    const auto& L=S.Installed;
    if (S.Read.Status!=Model::Result::Available) return {"Winch","Waiting for the bench"};
    if (BedFitted(L))
    {
        ReturnPath Path;
        return TwoStops(S,Path);
    }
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
    if (!Run) return {"Up feed    Y 112   Z 215","Fit this open switch. Add a second roller next for automatic return cutoff.",Kind::Switch};
    if (L.Wires==3 && !Run->Closed && !Raised)
        return {"Optional bed stop","Snap a second limit 22 cm right of the bed, or wire a single stop",Kind::Limit};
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
