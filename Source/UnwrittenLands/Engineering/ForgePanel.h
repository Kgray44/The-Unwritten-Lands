#pragma once
#if WITH_EDITOR
#include "ForgeStation.h"

namespace Ingenuity::Forge
{
inline void FStation::Draw(AHUD& Panel,UCanvas& Canvas) const
{
    if (!GEngine || Canvas.SizeX<1 || Canvas.SizeY<1) return;
    if (WaterMode) { Water.Draw(Panel,Canvas); return; }
    if (TackleMode) { Tackle.Draw(Panel,Canvas); return; }
    auto* Font=GEngine->GetMediumFont();
    if (!Font) return;
    const float Scale=FMath::Min(float(Canvas.SizeX)/1280.f,float(Canvas.SizeY)/720.f);
    const float Left=float(Canvas.SizeX)/Scale-364.f,Height=float(Canvas.SizeY)/Scale;
    const float Top=(Height-700.f)*.5f;
    const FLinearColor Paper(.94f,.89f,.74f),Brass(1.f,.62f,.2f),Jade(.29f,.88f,.78f),
        Mist(.57f,.70f,.69f),Ink(.005f,.019f,.025f,.98f),Slate(.019f,.061f,.071f,.99f),
        Rule(.075f,.17f,.18f),Shadow(.001f,.004f,.007f,.78f);
    auto Box=[&](float X,float Y,float W,float H,FLinearColor Tint)
    {
        Panel.DrawRect(Tint,X*Scale,Y*Scale,W*Scale,H*Scale);
    };
    auto Stroke=[&](float X,float Y,float U,float V,FLinearColor Tint,float Width=1.f)
    {
        Panel.DrawLine(X*Scale,Y*Scale,U*Scale,V*Scale,Tint,Width*Scale);
    };
    auto Print=[&](float X,float Y,float Width,float Size,const FString& Text,FLinearColor Tint)
    {
        if (Text.IsEmpty()) return;
        float W=0.f,H=0.f;
        Panel.GetTextSize(Text,W,H,Font,1.f);
        const float Fit=FMath::Min(Size/FMath::Max(1.f,H),Width/FMath::Max(1.f,W));
        Panel.DrawText(Text,Tint,X*Scale,(Y+.5f*(Size-H*Fit))*Scale,Font,Fit*Scale,false);
    };
    auto Row=[&](float Y,const FString& Text,FLinearColor Tint,float Size=16.f)
    {
        Print(Left+17.f,Top+Y,320.f,Size,Text,Tint);
    };
    const auto& L=C.Built;
    const auto& Drive=C.Network;
    const auto& Run=C.Power;
    const Part* Pick=C.Holding ? &C.Ghost : C.Focus() ? &L.Parts[C.Active] : nullptr;
    const int Choices=C.Holding && C.Magnet ? C.Candidates : 0;
    const int Chosen=Choices>0 ? C.Target%Choices+1 : 0;
    const auto Signal=C.Signal==State::None ? (C.Holding ? Brass : Jade) : StatusColor(C.Signal);

    if (Pick)
    {
        const auto& P=*Pick;
        auto Screen=[&](Vec V){return Panel.Project(World(V))/double(Scale);};
        const FVector Centre=Screen(P.Pos);
        float LX=float(Centre.X),RX=LX,TY=float(Centre.Y),BY=TY;
        // Enclose both end faces even when looking down a tilted shaft.
        const auto Side=P.Side(),Up=P.Up(),Axis=P.Axis();
        for (int K=0;K<12;++K)
        {
            const double A=Tau*K/12.;
            const auto Rim=P.Pos+(Side*std::cos(A)+Up*std::sin(A))*P.Outside();
            for (double Sign : {-.5,.5})
            {
                const auto Q=Screen(Rim+Axis*(P.Length*Sign));
                LX=FMath::Min(LX,float(Q.X)); RX=FMath::Max(RX,float(Q.X));
                TY=FMath::Min(TY,float(Q.Y)); BY=FMath::Max(BY,float(Q.Y));
            }
        }
        for (float SX : {-1.f,1.f}) for (float SY : {-1.f,1.f})
        {
            const float X=SX<0 ? LX-8.f : RX+8.f,Y=SY<0 ? TY-8.f : BY+8.f;
            Stroke(X,Y,X-SX*9.f,Y,Signal,2.f);
            Stroke(X,Y,X,Y-SY*9.f,Signal,2.f);
        }

        struct FCallout
        {
            int Slot,Choice;
            float X,Y;
        };
        FCallout Pins[MaxParts]{};
        int Num=0;
        for (int I=0;I<L.Count;++I)
        {
            const auto& B=L.Parts[I];
            const auto& R=C.Contacts[I];
            int Choice=0;
            for (int K=0;K<Choices;++K)
                if (C.CandidateIds[K]==B.Id) Choice=K+1;
            if (R.Status==State::None && !Choice) continue;
            // Outline every counterpart before confirmation. Several
            // components may share a shaft centre but differ in radius.
            if (C.Holding)
            {
                const auto Color=R.Status==State::None ? Brass : StatusColor(R.Status);
                for (int J=0;J<32;++J)
                {
                    if (R.Status==State::Near && J%2==0) continue;
                    auto Edge=[&](int N)
                    {
                        const double A=Tau*N/32.;
                        return Screen(B.Pos-B.Axis()*(B.Length*.5)+
                            (B.Side()*std::cos(A)+B.Up()*std::sin(A))*B.Outside());
                    };
                    const auto A=Edge(J),Z=Edge(J+1);
                    Stroke(float(A.X),float(A.Y),float(Z.X),float(Z.Y),Color,1.4f);
                }
            }
            // Mark a gear pair on the pitch line, a shaft joint at the
            // collar face, and an alternate snap on the offered part.
            const Vec Delta=B.Pos-P.Pos;
            Vec At=P.Pos+Delta*(P.Outside()/(P.Outside()+B.Outside()));
            if (R.Status==State::None) At=B.Pos;
            else if (P.Type==Kind::Gear && B.Type==Kind::Gear)
            {
                const Vec Shift=Axis*Axis.Dot(Delta);
                At=P.Pos+Shift*.5+(Delta-Shift)*(P.Radius/(P.Radius+B.Radius));
            }
            else if ((P.Type==Kind::Shaft)!=(B.Type==Kind::Shaft))
            {
                const auto& Collar=P.Type==Kind::Shaft ? B : P;
                At=Collar.Pos-Collar.Axis()*(Collar.Length*.5)+Collar.Up()*3.;
            }
            const auto Q=Screen(At);
            Pins[Num++]={I,Choice,FMath::Clamp(float(Q.X),6.f,Left-8.f),FMath::Clamp(float(Q.Y),6.f,Height-6.f)};
        }
        // Preserve all contacts, including several collars projected onto
        // one shaft. Use ordered stacks and draw leaders behind the text.
        std::sort(Pins,Pins+Num,[](const FCallout& A,const FCallout& B){
            return A.Y==B.Y ? A.Slot<B.Slot : A.Y<B.Y;
        });
        const bool Split=Num>12;
        const int Rows=FMath::Max(1,Split ? (Num+1)/2 : Num);
        const float Step=FMath::Min(C.Detail ? 79.f : 60.f,(Height-24.f)/float(Rows));
        const float Start=FMath::Clamp(float(Centre.Y)-Step*.5f*float(Rows),12.f,FMath::Max(12.f,Height-12.f-Step*float(Rows)));
        constexpr float Card=235.f;
        for (int Pass=0;Pass<2;++Pass) for (int I=0;I<Num;++I)
        {
            const auto& Pin=Pins[I];
            const auto& B=L.Parts[Pin.Slot];
            const auto& R=C.Contacts[Pin.Slot];
            const bool Right=Split ? I%2==1 : Centre.X<Left*.5f;
            const float X=Right ? Left-Card-14.f : 12.f;
            const float Y=Start+float(Split ? I/2 : I)*Step;
            const auto Tint=R.Status==State::None ? Brass : StatusColor(R.Status);
            if (!Pass)
            {
                const float To=Right ? X : X+Card;
                Stroke(Pin.X,Pin.Y,To,Y+Step*.5f,Shadow,3.f);
                Stroke(Pin.X,Pin.Y,To,Y+Step*.5f,Tint,1.2f);
                Box(Pin.X-4,Pin.Y-4,8,8,Ink);
                Box(Pin.X-2,Pin.Y-2,4,4,Tint);
                continue;
            }
            Box(X,Y,Card,Step-4.f,Ink);
            Box(X,Y,3.f,Step-4.f,Tint);
            Print(X+10,Y+3,44,15,R.Status==State::None ? TEXT("SNAP") : StatusLabel(R.Status),Tint);
            Print(X+59,Y+3,111,15,FString::Printf(TEXT("#%u  %s"),B.Id,*Words(Name(B.Type))),Paper);
            if (Pin.Choice)
                Print(X+177,Y+3,53,15,FString::Printf(TEXT("%s %d"),Pin.Choice==Chosen ? TEXT("ON") : TEXT("TAB"),Pin.Choice),Brass);
            FString Why=R.Status==State::None ? TEXT("Alternate snap") : Words(R.Text);
            const bool Pair=P.Type==Kind::Gear && B.Type==Kind::Gear && R.Status!=State::None;
            FString Info;
            if (Pair)
            {
                Info=FString::Printf(TEXT("Overlap %.2f cm"),R.Contact.Overlap);
                if (R.Connected()) Info+=FString::Printf(TEXT("    Ratio %+.3f"),R.Ratio);
                else Info+=FString::Printf(TEXT("    Phase %+.3f"),R.Contact.PhaseError);
            }
            else if (R.Status!=State::None)
                Info=FString::Printf(TEXT("Offset %.2f cm    Tilt %.2f deg"),R.Radial,R.Tilt);
            if (Step<56.f && !Info.IsEmpty()) Why+=TEXT("   /   ")+Info;
            Print(X+10,Y+19,217,15,Why,Paper);
            if (Step>=56.f) Print(X+10,Y+35,217,15,Info,Mist);
            if (Step>=74.f && Pair && R.Connected())
            {
                const double PitchM=.01*R.Radial*P.Teeth.Count/(P.Teeth.Count+B.Teeth.Count);
                Print(X+10,Y+52,217,15,FString::Printf(TEXT("Limit %.2f Nm    Contact %.2f"),
                    PitchM*R.Contact.ForceN,R.Contact.Contact),Brass);
            }
        }
    }

    const bool Electrical=Pick && Pick->Terminal() && !C.Holding;
    if (Electrical || C.Lead.A)
    {
        for (int I=0;I<L.Count;++I)
        {
            const auto& Device=L.Parts[I];
            if (!Device.Terminal() || (!C.Lead.A && I!=C.Active)) continue;
            for (int J=0;J<2;++J)
            {
                const auto Q=Panel.Project(World(Device.Post(J)))/double(Scale);
                const float X=float(Q.X),Y=float(Q.Y);
                const bool Selected=C.Active==I && C.Pin==J;
                const bool Anchor=C.Lead.A==Device.Id && C.Lead.From==J;
                const bool Ready=!C.Lead.A || Anchor || C.WireChoices[I][J];
                const auto Tint=Anchor ? Brass : !Ready ? StatusColor(State::Block) :
                    Selected ? Paper : StatusColor(State::Good);
                if (Selected || Anchor) Box(X-9,Y-9,18,18,Tint);
                Box(X-7,Y-7,14,14,Ink);
                Stroke(X-4,Y,X+4,Y,Tint,2);
                if (!J) Stroke(X,Y-4,X,Y+4,Tint,2);
                if (!Ready) Stroke(X-6,Y-6,X+6,Y+6,Tint,1.6f);
            }
        }
    }
    Box(Left-3,Top+3,360,700,Shadow);
    Box(Left,Top,354,700,Ink);
    Box(Left,Top,354,2,Brass);
    // Small brass dial in the masthead, indexed to the actual crank.
    const float CX=Left+31,CY=Top+27;
    double Dial=0.;
    if (Drive.Root>=0 && Drive.Root<L.Count) Dial=L.Parts[Drive.Root].Spin;
    for (int I=0;I<12;++I)
    {
        const auto A=Dial+I*Tau/12.;
        const float U=float(std::cos(A)),V=-float(std::sin(A));
        Stroke(CX+9*U,CY+9*V,CX+13*U,CY+13*V,Brass,2);
        if (!I) Stroke(CX,CY,CX+10*U,CY+10*V,Paper,2);
    }
    Print(Left+56,Top+13,162,25,TEXT("Millwright"),Paper);
    Print(Left+221,Top+10,117,16,TEXT("0   Waterworks"),Jade);
    Print(Left+221,Top+28,117,15,TEXT("A   Hoist"),Jade);

    constexpr Kind Keys[]={Kind::Gear,Kind::Shaft,Kind::Bearing,Kind::Crank,Kind::Generator,
        Kind::Flywheel,Kind::Brake,Kind::Sprocket,Kind::Pulley};
    const TCHAR* Names[]={TEXT("Gear"),TEXT("Shaft"),TEXT("Bearing"),TEXT("Crank"),TEXT("Generator"),
        TEXT("Flywheel"),TEXT("Brake"),TEXT("Sprocket"),TEXT("Pulley")};
    for (int I=0;I<9;++I)
    {
        const float X=Left+17+108*float(I%3),Y=Top+44+20*float(I/3);
        const bool Selected=Pick && Pick->Type==Keys[I];
        Box(X,Y,18,18,Selected ? Brass : Slate);
        Print(X+5,Y+1,10,16,FString::FromInt(I+1),Selected ? Ink : Brass);
        Print(X+24,Y+1,80,16,Names[I],Selected ? Brass : Paper);
    }

    Row(105,TEXT(",  Lamp     .  Switch     /  Throw     MMB  Pluck wire"),Jade,15);
    Box(Left+9,Top+128,336,148,Slate);
    Box(Left+9,Top+128,2,148,Signal);
    if (Pick)
    {
        const auto& P=*Pick;
        const FString Title=P.Id ? FString::Printf(TEXT("#%u   %s"),P.Id,*Words(Name(P.Type))) :
            FString(TEXT("New   "))+Words(Name(P.Type));
        Print(Left+18,Top+135,236,21,Title,Paper);
        const bool Device=Electrical && P.PlateDevice();
        const bool Lit=Device && Drive.Generator>0. && Drive.Lamps[C.Active]>0. && Run.OutputW>0.;
        const TCHAR* Tag=!Device ? StatusLabel(C.Signal) :
            P.Type==Kind::Switch ? (P.Closed ? TEXT("CLOSED") : TEXT("OPEN")) :
            Lit ? TEXT("LIT") : TEXT("OFF");
        Print(Left+275,Top+137,61,18,Tag,Signal);
        if (P.Type==Kind::Gear)
            Row(162,FString::Printf(TEXT("%d teeth    Module %.1f    Pitch radius %.1f cm"),
                P.Teeth.Count,P.Teeth.Module,P.Radius),Brass);
        else if (P.Type==Kind::Sprocket)
            Row(162,FString::Printf(TEXT("%d teeth    Pitch 4 cm    Radius %.2f cm"),P.Teeth.Count,P.Radius),Brass);
        else if (P.Type==Kind::Switch)
            Row(162,SwitchMotion.Pending && SwitchMotion.Id==P.Id ?
                (P.Closed ? TEXT("Moving     Contact made") : TEXT("Moving     Circuit open")) :
                (P.Closed ? TEXT("Closed     /   Open switch") : TEXT("Open     /   Close switch")),Brass);
        else if (P.Type==Kind::Lamp) Row(162,TEXT("12 ohm lamp    Seat at X +33 cm"),Brass);
        else Row(162,FString::Printf(TEXT("Radius %.1f cm    Length %.1f cm"),P.Radius,P.Length),Brass);
        Row(181,FString::Printf(TEXT("X %+.1f      Y %+.1f      Z %+.1f cm"),P.Pos.X,P.Pos.Y,P.Pos.Z),Paper);
        Row(200,FString::Printf(TEXT("Spin %.1f      Tilt %.1f      Yaw %.1f deg"),
            P.Spin*360./Tau,P.Tilt*360./Tau,P.Yaw*360./Tau),Mist);
        const auto Mode=C.Holding ? TEXT("Preview") : TEXT("Selected");
        int Attached=0;
        if (Electrical) for (int I=0;I<L.Wires;++I) Attached+=int(L.Cables[I].A==P.Id || L.Cables[I].B==P.Id);
        Row(221,Electrical ? FString::Printf(TEXT("%d attached leads    %d mechanical contacts"),Attached,C.Hits) :
            Choices ? FString::Printf(TEXT("Tab   Snap %d / %d      %d contacts"),Chosen,Choices,C.Hits) :
            FString::Printf(TEXT("%s    %d contacts    Snap %s"),Mode,C.Hits,C.Magnet ? TEXT("on") : TEXT("off")),Jade);
    }
    else
    {
        Row(137,TEXT("Start with a shaft"),Paper,21);
        Row(167,TEXT("2   Pick a shaft and press Enter."),Brass);
        Row(188,TEXT("3   Add a bearing on the back plate."),Paper);
        Row(209,TEXT("4   Fit a crank on the same axis."),Paper);
        Row(230,TEXT("5   Use PgUp to slide the generator clear."),Mist);
    }
    Row(253,Words(C.Note),C.Blocked ? StatusColor(State::Block) : Brass);

    const double RPM=Run.Omega*60./Tau;
    const double Hand=Run.Turning && Drive.Valid ? FMath::Max(0.,12.-1.2*Run.Omega) : 0.;
    Print(Left+17,Top+285,60,15,TEXT("DRIVE"),Jade);
    Print(Left+82,Top+285,255,15,Run.Trip ? FString(TEXT("Overload trip")) :
          Drive.Valid && !Run.Turning ? FString(TEXT("Stopped   R to crank")) : Words(Drive.Why),
          Run.Trip ? StatusColor(State::Block) : Drive.Valid ? Paper : Brass);
    const TCHAR* Units[]={TEXT("Crank rpm"),TEXT("Hand Nm"),TEXT("Light W")};
    const double Values[]={RPM,Hand,Run.OutputW};
    for (int I=0;I<3;++I)
    {
        const float X=Left+17+111*float(I);
        Print(X,Top+308,96,14,Units[I],Mist);
        Print(X,Top+325,96,22,FString::Printf(TEXT("%.2f"),Values[I]),I==2 ? Brass : Paper);
    }
    if (!C.Holding && C.Focus() && Drive.Valid && Drive.Ratios[C.Active]!=0.)
        Row(352,FString::Printf(TEXT("Part / crank   %+.3f      %+.2f rpm"),
            Drive.Ratios[C.Active],Drive.Ratios[C.Active]*RPM),Mist,15);
    else Row(352,FString::Printf(TEXT("Hand work %.2f J    Light %.2f J"),Run.InputJ,Run.LightJ),Mist,15);

    const bool Drafting=C.Draft.Count>0;
    const Loop* Path=Drafting ? &C.Draft : nullptr;
    const Track* RouteData=Drafting ? &C.Preview : nullptr;
    if (!Drafting && !C.Holding && C.Focus())
        for (int R=0;R<L.Routes;++R)
            for (int K=0;K<L.Paths[R].Count;++K)
                if (L.Paths[R].Wheel[K]==C.Focus()) { Path=&L.Paths[R]; RouteData=&Drive.Tracks[R]; }
    Box(Left+9,Top+376,336,64,Slate);
    if (Electrical)
    {
        const auto& P=L.Parts[C.Active];
        const TCHAR* Mark=C.Pin ? TEXT("-") : TEXT("+");
        if (C.Lead.A)
        {
            const double Metres=L.LengthM(C.Lead);
            Row(379,FString::Printf(TEXT("Lead    #%u %s    to    #%u %s"),C.Lead.A,C.Lead.From ? TEXT("-") : TEXT("+"),
                C.Lead.B,Mark),C.CanLand ? Jade : Brass);
            Row(398,C.CanLand ? FString::Printf(TEXT("%.2f m    %.3f ohm    insulated"),Metres,Metres*Copper::LeadOhmPerM) :
                FString(TEXT("BLOCK     Choose a clear post")),C.CanLand ? Paper : StatusColor(State::Block));
            Row(417,TEXT("Tab   Device     [ / ]   Post     Enter   Attach"),Mist,15);
        }
        else
        {
            int Last=-1;
            for (int W=0;W<L.Wires;++W) if (L.Cables[W].Uses(P.Id,C.Pin)) Last=W;
            const FString LastWire=Last<0 ? FString(TEXT("Empty")) :
                FString::Printf(TEXT("Lead #%u    %.2f m"),L.Cables[Last].Id,L.LengthM(L.Cables[Last]));
            Row(379,FString::Printf(TEXT("Post %s      %s     %d wires"),Mark,*LastWire,L.Wires),Jade);
            Row(398,TEXT("[ / ]   Post      B   Route wire      N   Remove"),Mist,15);
            if (P.Type==Kind::Generator && !Drive.Plugged[C.Active])
                Row(417,TEXT("Unwired   Built-in test light"),Paper);
            else if (P.Type==Kind::Generator)
            {
                const double A=Drive.Amps[C.Active]*Run.Omega;
                const double V=Copper::EmfPerRadS*std::abs(Drive.Ratios[C.Active])*Run.Omega-A*Copper::ArmatureOhm;
                Row(417,FString::Printf(TEXT("DC    %.2f V    %.2f A    %.2f W"),V,A,V*A),Paper);
            }
            else if (P.Type==Kind::Lamp)
            {
                const double W=Drive.Generator>0. ? Run.OutputW*Drive.Lamps[C.Active]/Drive.Generator : 0.;
                Row(417,FString::Printf(TEXT("Lamp    %.2f V    %.2f A    %.2f W"),
                    std::sqrt(W*Copper::LampOhm),std::sqrt(W/Copper::LampOhm),W),Paper);
            }
            else Row(417,Drive.CircuitStatus ? Words(Drive.CircuitStatus) : FString(TEXT("Connect a driven generator")),Paper);
        }
    }
    else if (Path && RouteData)
    {
        const auto& T=*RouteData;
        FString Order=Drafting ? TEXT("Routing") : TEXT("Fitted");
        for (int I=0;I<Path->Count;++I) Order+=FString::Printf(TEXT("   #%u"),Path->Wheel[I]);
        Row(379,Order,Jade);
        if (T.Valid)
        {
            const FString Size=T.Links ? FString::Printf(TEXT("%d links"),T.Links) : TEXT("Belt");
            Row(398,FString::Printf(TEXT("%s    %.1f cm    Ratio %+.3f"),*Size,T.Length,T.Ratio[FMath::Clamp(T.Count-1,0,5)]),Paper);
            if (T.Engaged)
                Row(417,FString::Printf(TEXT("Limit %.1f Nm    Free length %.1f cm"),T.TorqueNm(),T.Rest),Mist);
            else Row(417,FString(TEXT("Fit preview    "))+Words(T.Why),Brass);
        }
        else
        {
            Row(398,Path->Count<2 ? FString(TEXT("Choose another rim and press B.")) : Words(T.Why),Brass);
            Row(417,TEXT("Align both wheels in the same X plane."),Mist,15);
        }
    }
    else
    {
        Row(379,TEXT("BELTS  /  CHAINS"),Jade,15);
        Row(398,TEXT("Select each wheel in order and press B."),Paper);
        Row(417,TEXT("N   Loosen    Shift + N   Tighten    Enter   Fit"),Mist,15);
    }

    Print(Left+17,Top+450,156,15,C.Detail ? TEXT("DRIVE DETAILS") : TEXT("CONTROLS"),Jade);
    Print(Left+215,Top+450,122,15,C.Detail ? TEXT("H   Show controls") : TEXT("H   Show details"),Brass);
    if (!C.Detail)
    {
        auto KeysRow=[&](float Y,const TCHAR* A,const TCHAR* B)
        {
            Print(Left+17,Top+Y,155,15,A,Paper);
            Print(Left+184,Top+Y,153,15,B,Paper);
        };
        KeysRow(472,TEXT("Arrows   Move"),TEXT("PgUp / Dn   Depth"));
        KeysRow(490,TEXT("X Y Z   Rotate"),TEXT("Shift   Reverse"));
        KeysRow(508,TEXT("+ / -   Size    M   Module"),TEXT("J   Half tooth"));
        KeysRow(526,TEXT("Tab   Cycle   V   Edit"),TEXT("D   Copy    Del   Remove"));
        KeysRow(544,Electrical ? TEXT("B   Route wire") : TEXT("B   Add wheel"),
            Electrical ? TEXT("N   Unplug") : Drafting ? TEXT("N   Add length") : TEXT("N   Remove loop"));
        KeysRow(562,TEXT("R   Turn    Space   Brake"),TEXT("Q / E   Orbit"));
        KeysRow(580,TEXT("U / I   Undo / Redo"),TEXT("K / L   Save / Recall"));
        auto Toggle=[&](int I,const TCHAR* Label,bool On)
        {
            const float X=Left+17+81*float(I%4),Y=Top+605+23*float(I/4);
            Box(X,Y,76,19,On ? Jade : Slate);
            Print(X+5,Y+2,66,15,Label,On ? Ink : Mist);
        };
        Toggle(0,TEXT("S  Snap"),C.Magnet);
        Toggle(1,TEXT("G  Grid"),C.Grid);
        Toggle(2,TEXT("O  15 deg"),C.Angular);
        Toggle(3,TEXT("P  Plate"),C.Surface);
        Toggle(4,TEXT("F  Fine"),C.Fine);
        Toggle(5,TEXT("T  Local"),C.Local);
        Toggle(6,TEXT("W  Mouse"),Follow);
        Print(Left+263,Top+630,74,15,C.Fine ? TEXT("0.1 cm") : TEXT("10 cm"),Brass);
    }
    else
    {
        Row(472,FString::Printf(TEXT("Input %.3f J     Light %.3f J"),Run.InputJ,Run.LightJ),Paper);
        Row(492,FString::Printf(TEXT("Kinetic %.3f J     Heat %.3f J"),Run.Kinetic(Drive),Run.HeatJ),Paper);
        Row(512,FString::Printf(TEXT("Balance %+.3g J     Inertia %.4g kg m²"),Run.Balance(Drive),Drive.J),Mist);
        if (Pick) Row(532,FString::Printf(TEXT("Part %.2f kg     Inertia %.4g kg m²"),
            Pick->Mass(),Pick->Moment()),Brass);
        if (Path && RouteData && RouteData->Valid)
        {
            const auto& T=*RouteData;
            Row(553,FString::Printf(TEXT("Slack %.2f cm     Strain %.2f%%     %.0f N max"),
                T.SlackCm,T.Strain*100.,T.ForceN),Jade);
            for (int I=0;I<T.Count;++I)
            {
                const float X=Left+17+float(I%2)*164.f,Y=Top+577+float(I/2)*22.f;
                Print(X,Y,155,16,FString::Printf(TEXT("#%u   %+.3f   %.1f deg"),
                    Path->Wheel[I],T.Ratio[I],T.Wrap[I]*360./Tau),Paper);
            }
        }
        else
        {
            Row(554,TEXT("FIT     Positive contact"),StatusColor(State::Good));
            Row(574,TEXT("LIMIT     Reduced load rating"),StatusColor(State::Limited));
            Row(594,TEXT("NEAR     Close, no drive"),StatusColor(State::Near));
            Row(614,TEXT("BLOCK     Resolve interference"),StatusColor(State::Block));
            Row(634,TEXT("Gear ratios show the other gear / selection."),Mist,14);
        }
    }
    Box(Left+9,Top+657,336,34,Rule);
    Print(Left+17,Top+665,133,17,Drafting || C.Holding || C.Lead.A ? TEXT("Enter   Fit") : TEXT("Click   Select"),Paper);
    Print(Left+151,Top+665,184,17,TEXT("Backspace / RMB   Cancel"),Brass);
}
}
#endif
