#pragma once
#if WITH_EDITOR
#include "ForgeStation.h"

namespace Ingenuity::Forge
{
// The route uses the same key dispatch, ghost and graph as the manual jig.
// The only synthetic inputs are key presses and a 60 Hz review clock.
inline void FStation::Review(APlayerController& PC)
{
    ++Frame;
    auto Tap=[&](const FKey& KeyName,int Times=1)
    {
        for (int I=0;I<Times;++I)
        {
            if (!PC.InputKey(FInputKeyEventArgs::CreateSimulated(KeyName,IE_Pressed,1.f))) Failed=true;
            PC.InputKey(FInputKeyEventArgs::CreateSimulated(KeyName,IE_Released,0.f));
        }
    };
    auto Place=[&](const FKey& KeyName){Tap(KeyName); Tap(EKeys::Enter);};
    auto Shot=[](const FString& File)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
    };
    auto Capture=[&](const TCHAR* NameText,bool OK,int Output=1)
    {
        const auto& T=C.Draft.Count ? C.Preview : C.Network.Tracks[0];
        const auto& D=C.Contacts[0].Contact;
        const auto& M=C.Power;
        const double Error=M.Balance(C.Network);
        OK=OK && std::abs(Error)<1.e-7 && M.HeatJ>=-1.e-7;
        Failed|=!OK;
        double Metres=0.;
        for (int I=0;I<C.Built.Wires;++I) Metres+=C.Built.LengthM(C.Built.Cables[I]);
        UE_LOG(LogTemp,Display,TEXT("INGENUITY FORGE %s ok=%d parts=%d snap=%d state=%s hits=%d overlap_cm=%.6f force_N=%.6f omega=%.8f ratio=%.6f light_W=%.9f source_J=%.9f heat_J=%.9f light_J=%.9f kinetic_J=%.9f balance_J=%.11f loops=%d links=%d path_cm=%.6f slack_cm=%.6f wires=%d length_m=%.8f current_A=%.9f switch_on=%d"),
            NameText,int(OK),C.Built.Count,int(C.Magnet),StatusLabel(C.Signal),C.Hits,D.Overlap,D.ForceN,
            M.Omega,C.Network.Ratios[Output],M.OutputW,M.InputJ,M.HeatJ,M.LightJ,M.Kinetic(C.Network),Error,
            C.Built.Routes,T.Links,T.Length,T.SlackCm,C.Built.Wires,Metres,
            C.Network.Amps[Output]*M.Omega,int(C.Built.Count>8 && C.Built.Parts[8].Closed));
        Shot(FString::Printf(TEXT("Forge-%s.png"),NameText));
    };
    if (Restart)
    {
        if (Frame==65)
        {
            Tap(EKeys::H); Tap(EKeys::L);
            const bool Ready=C.Built.Count==8 && C.Power.Turning && C.Network.Ratios[1]==-.5 &&
                Stored.size()==RecordDetail::Header+8*RecordDetail::PartSize+RecordDetail::Trailer;
            Capture(TEXT("Restart"),Ready);
            if (Ready)
            {
                auto Bad=Stored;
                Bad[24]^=1;
                int Denied=!Load(Bad,OwnerId,SiteId,C.Built,C.Power,C.Network);
                Bad=Stored; ++Bad[4];
                const size_t N=Bad.size()-4;
                const auto Sum=RecordDetail::Checksum({Bad.data(),N});
                for (int I=0;I<4;++I) Bad[N+I]=uint8(Sum>>(I*8));
                Denied+=!Load(Bad,OwnerId,SiteId,C.Built,C.Power,C.Network);
                std::vector<uint8> After;
                const bool Intact=Save(C.Built,C.Power,OwnerId,SiteId,After) && After==Stored &&
                    C.Network.Valid && C.Network.Ratios[1]==-.5;
                UE_LOG(LogTemp,Display,TEXT("INGENUITY FORGE invalid refused=%d intact=%d"),Denied,int(Intact));
                Failed|=Denied!=2 || !Intact;
            }
        }
        if (Frame==185) Capture(TEXT("Continued"),C.Built.Count==8 && C.Power.Turning && C.Power.OutputW>0.);
        if (Frame==210)
        {
            UE_LOG(LogTemp,Display,TEXT("INGENUITY FORGE route %s"),Failed ? TEXT("FAIL") : TEXT("PASS"));
            FPlatformMisc::RequestExitWithStatus(false,Failed ? 1 : 0);
        }
        return;
    }
    if (Frame==40) {Tap(EKeys::H); Place(EKeys::One);}
    if (Frame==65) Capture(TEXT("Pinion"),C.Built.Count==1 && !C.Magnet);
    if (Frame==74) {Tap(EKeys::One); Tap(EKeys::Equals,2);}
    if (Frame>=80 && Frame<=110 && Frame%6==2) Tap(EKeys::Right);
    if (Frame==119) Capture(TEXT("Phase"),C.Blocked && C.Hits==1);
    if (Frame==128) Tap(EKeys::S);
    if (Frame==147) Capture(TEXT("Aligned"),C.Magnet && C.Candidates==1 && C.Signal==State::Good);
    if (Frame==156) {Tap(EKeys::Enter); Tap(EKeys::U); Tap(EKeys::S);}
    if (Frame==172) {Tap(EKeys::One); Tap(EKeys::Equals,2); Tap(EKeys::Right,6); Tap(EKeys::J); Tap(EKeys::Q,3);}
    if (Frame==193) Capture(TEXT("Mesh"),!C.Magnet && C.Signal==State::Good && C.Contacts[0].Contact.Overlap==8.);
    if (Frame>=200 && Frame<=218 && (Frame-200)%6==0) Tap(EKeys::PageUp);
    if (Frame==235) Capture(TEXT("Partial"),!C.Magnet && C.Signal==State::Limited && C.Contacts[0].Contact.Overlap==4.);
    if (Frame==250) {Tap(EKeys::Left); Tap(EKeys::Enter);}
    if (Frame==265) Capture(TEXT("Blocked"),C.Blocked && C.Holding && C.Built.Count==1);
    if (Frame==282) Tap(EKeys::Right,2);
    if (Frame==303) Capture(TEXT("Clear"),!C.Blocked && !C.Contacts[0].Connected());
    if (Frame==320) {Tap(EKeys::Left); Tap(EKeys::Enter);}
    if (Frame==376) Tap(EKeys::E,3);
    if (Frame==340) Place(EKeys::Three);
    if (Frame==355) Tap(EKeys::Two);
    if (Frame==367) Capture(TEXT("Contacts"),C.Hits>=2 && !C.Blocked);
    if (Frame==380) Tap(EKeys::Enter);
    if (Frame==400) Place(EKeys::Five);
    if (Frame==424) {Tap(EKeys::Tab); Place(EKeys::Four); Tap(EKeys::R);}
    if (Frame==443) Capture(TEXT("Unsupported"),!C.Power.Turning && C.Built.Count==6);
    if (Frame==458) Place(EKeys::Three);
    if (Frame==480) Place(EKeys::Two);
    if (Frame==502) Tap(EKeys::R);
    if (Frame==598) Tap(EKeys::Q,2);
    if (Frame==679) Capture(TEXT("Turning"),C.Power.Turning && C.Network.Ratios[1]==-.5 && C.Power.OutputW>0.);
    if (Frame==700) Tap(EKeys::K);
    if (Frame==728) {Tap(EKeys::Tab,2); Tap(EKeys::V);}
    if (Frame>=734 && Frame<=776 && (Frame-734)%6==0) Tap(EKeys::PageUp);
    if (Frame==788) {Tap(EKeys::Enter); Tap(EKeys::R);}
    if (Frame==849) Capture(TEXT("Disconnected"),C.Power.Turning && C.Built.Parts[1].Pos.X==12. &&
        C.Network.Ratios[1]==0. && C.Power.OutputW==0.);
    if (Frame==863) {Tap(EKeys::E,2); Tap(EKeys::L);}
    if (Frame==863) Capture(TEXT("Restored"),C.Power.Turning && C.Built.Parts[1].Pos.X==4. && C.Power.OutputW>0.);
    if (Frame==983) Capture(TEXT("Resumed"),C.Power.Turning && C.Network.Ratios[1]==-.5 && C.Power.OutputW>0.);
    // Add a second stage behind the first. Both armatures share one crank.
    if (Frame==1000) {Tap(EKeys::SpaceBar); Tap(EKeys::Tab,2); Tap(EKeys::One); Tap(EKeys::PageUp,15);}
    if (Frame==1018) Tap(EKeys::Enter);
    if (Frame==1040) {Tap(EKeys::One); Tap(EKeys::Equals,2); Tap(EKeys::Right,6); Tap(EKeys::PageUp,15); Tap(EKeys::J);}
    if (Frame==1060) Tap(EKeys::Enter);
    if (Frame==1074) Place(EKeys::Three);
    if (Frame==1088) Place(EKeys::Two);
    if (Frame==1102) Place(EKeys::Five);
    if (Frame==1116) {Tap(EKeys::E,2); Tap(EKeys::R);}
    if (Frame==1261) Capture(TEXT("Compound"),C.Built.Count==13 && C.Network.Ratios[9]==.25 && C.Power.OutputW>0.,9);
    if (Frame==1280) Tap(EKeys::Q,2);

    for (int I=0;I<2;++I)
    {
        const bool Chain=I==0;
        const int At=Frame-1300-I*460;
        const auto& Rim=Chain ? EKeys::Eight : EKeys::Nine;
        if (At==0) {Tap(EKeys::SpaceBar); Tap(EKeys::Delete,C.Built.Count);}
        if (At==14) Place(EKeys::Three);
        if (At==28) Place(EKeys::Two);
        if (At==42) Place(EKeys::Four);
        if (At==56) Place(Rim);
        if (At==70) {Tap(Rim); Tap(EKeys::Equals,2); Tap(EKeys::Right,8);}
        if (At==90) Tap(EKeys::Enter);
        if (At==104) Place(EKeys::Three);
        if (At==118) Place(EKeys::Two);
        if (At==132) Place(EKeys::Five);
        if (At==144) {Tap(EKeys::Tab,4); Tap(EKeys::B);}
        if (At==160) {Tap(EKeys::Tab); Tap(EKeys::B);}
        if (At==173) Capture(Chain ? TEXT("Links") : TEXT("Wrap"),C.Draft.Count==2 && C.Preview.Engaged,4);
        if (At==184) Tap(EKeys::N,Chain ? 2 : 1);
        if (Chain && At==197) Capture(TEXT("Slack"),C.Preview.Valid && !C.Preview.Engaged && C.Preview.SlackCm>6.,4);
        if (Chain && At==208) {Tap(EKeys::BackSpace); Tap(EKeys::B); Tap(EKeys::Tab,7); Tap(EKeys::B);}
        if (At==224) {Tap(EKeys::Enter); Tap(EKeys::R);}
        if (At==355) Capture(Chain ? TEXT("Chain") : TEXT("Belt"),C.Power.Turning &&
            C.Network.Ratios[4]==.5 && C.Power.OutputW>0. && C.Built.Routes==1,4);
        if (At==380) {Tap(EKeys::SpaceBar); Tap(EKeys::N); Tap(EKeys::R);}
        if (At==437) Capture(Chain ? TEXT("Unlinked") : TEXT("Unbelted"),C.Power.Turning &&
            C.Network.Ratios[4]==0. && C.Power.OutputW==0. && C.Built.Routes==0,4);
    }
    // Reuse the belt that the player just removed. Fit the switch above
    // its alternator and the lamp to its right. Land each lead by hand.
    if (Frame==2202) {Tap(EKeys::SpaceBar); Tap(EKeys::U);}
    if (Frame==2210) {Tap(EKeys::Period); Tap(EKeys::Up,7); Tap(EKeys::Enter);}
    if (Frame==2222) {Tap(EKeys::Comma); Tap(EKeys::Right,8); Tap(EKeys::Enter);}
    if (Frame==2234) {Tap(EKeys::Tab,8); Tap(EKeys::LeftBracket); Tap(EKeys::B); Tap(EKeys::Tab);}
    if (Frame==2243) Capture(TEXT("Copper"),C.Built.Wires==0 && C.CanLand && C.Lead.A && C.Active==8,7);
    if (Frame==2250) {Tap(EKeys::Enter); Tap(EKeys::RightBracket); Tap(EKeys::B); Tap(EKeys::Tab); Tap(EKeys::LeftBracket);}
    if (Frame==2262) {Tap(EKeys::Enter); Tap(EKeys::RightBracket); Tap(EKeys::B); Tap(EKeys::Tab);}
    if (Frame==2274) {Tap(EKeys::Enter); Tap(EKeys::Tab); Tap(EKeys::R); Tap(EKeys::Q);}
    if (Frame==2335) Capture(TEXT("Open"),C.Built.Wires==3 && C.Active==8 && C.Power.Turning &&
        C.Network.Plugged[7] && C.Power.OutputW==0.,7);
    if (Frame==2340) Tap(EKeys::Slash);
    if (Frame==2345)
    {
        const bool InFlight=SwitchMotion.Pending && SwitchMotion.Blade.At>.05 &&
            SwitchMotion.Blade.At<.97 && C.Built.Count==10 && !C.Built.Parts[8].Closed &&
            C.Power.OutputW==0. && Bodies[8].Housing;
        Failed|=!InFlight;
        UE_LOG(LogTemp,Display,TEXT("INGENUITY MOTION blade=%.6f contact_open=%d"),SwitchMotion.Blade.At,int(InFlight));
    }
    if (Frame==2354)
    {
        auto& Cord=Cords[0].Span;
        if (!IsValid(Cord.Mesh) || !Cord.Mesh->IsVisible()) Failed=true;
        else
        {
            Cord.Kick({-160.,0.,120.});
            Probe=Cord.Body.Nodes[6];
        }
    }
    if (Frame==2359)
    {
        const auto& Cord=Cords[0];
        const auto& Points=Cord.Span.Body.Nodes;
        const double Travel=(Points[6]-Probe).Size();
        const bool Anchored=FVector(Points[0].X,Points[0].Y,Points[0].Z).Equals(Cord.A) &&
            FVector(Points[12].X,Points[12].Y,Points[12].Z).Equals(Cord.B);
        Failed|=!Anchored || Travel<.1 || !C.Built.Parts[8].Closed || C.Power.OutputW<=0.;
        UE_LOG(LogTemp,Display,TEXT("INGENUITY MOTION pluck_cm=%.6f pinned=%d watts=%.6f"),
            Travel,int(Anchored),C.Power.OutputW);
    }
    if (Frame==2400) Tap(EKeys::Tab);
    if (Frame==2421) Capture(TEXT("Lit"),C.Active==9 && C.Built.Parts[8].Closed && C.Power.Turning &&
        C.Network.Lamps[9]>0. && C.Network.Lamps[7]==0. && C.Power.OutputW>0.,7);
    if (Frame==2430) {Tap(EKeys::RightBracket); Tap(EKeys::N); Tap(EKeys::R);}
    if (Frame==2455) Capture(TEXT("LooseEnd"),C.Built.Wires==2 && C.Power.Turning &&
        C.Network.Plugged[7] && C.Power.OutputW==0.,7);
    if (Frame==2462) {Tap(EKeys::SpaceBar); Tap(EKeys::E); Tap(EKeys::Zero);}
    if (Frame==2470) Place(EKeys::One);
    if (Frame==2480) {Tap(EKeys::Three); Tap(EKeys::Right,6); Tap(EKeys::Enter);}
    if (Frame==2490) {Tap(EKeys::Five); Tap(EKeys::Right,4); Tap(EKeys::Enter);}
    if (Frame==2500) {Tap(EKeys::Four); Tap(EKeys::Right,4); Tap(EKeys::Enter);}
    if (Frame==2510) {Tap(EKeys::Three); Tap(EKeys::Down,6); Tap(EKeys::R); Tap(EKeys::Equals,4); Tap(EKeys::Enter);}
    if (Frame==2520) {Tap(EKeys::Four); Tap(EKeys::Down,6); Tap(EKeys::R,2); Tap(EKeys::Enter);}
    if (Frame==2530) {Tap(EKeys::Three); Tap(EKeys::Right,4); Tap(EKeys::Enter);}
    if (Frame==2540) {Tap(EKeys::Two); Tap(EKeys::Right,6); Tap(EKeys::Enter);}
    auto InspectWater=[&](const TCHAR* NameText,bool Connected,int Gate)
    {
        const auto& Rig=Water.Rig;
        const auto& Meter=Rig.Last;
        const auto A=Rig.Vessel(Fittings::Kind::TankA).VolumeUL,B=Rig.Vessel(Fittings::Kind::TankB).VolumeUL;
        const int Opening=Rig.Built.Parts[2].Opening;
        const bool OK=WaterMode && !Rig.Held && Rig.Built.Count==8 && Rig.Path.Valid==Connected &&
            Meter.Valid==Connected && Opening==Gate && (Meter.SignedUL>0)==(Gate>0 && Connected) &&
            A+B==240000000 && std::abs(Rig.Balance())<1.e-7;
        Failed|=!OK;
        UE_LOG(LogTemp,Display,TEXT("INGENUITY PIPE %s ok=%d parts=%d sealed=%d opening=%d a_L=%.6f b_L=%.6f q_Ls=%.8f head_m=%.8f drop_Pa=%.6f heat_J=%.9f lift_J=%.9f balance_J=%.11f"),
            NameText,int(OK),Rig.Built.Count,int(Rig.Path.Valid),Opening,double(A)*1.e-6,double(B)*1.e-6,
            Meter.FlowM3s*1000.,Meter.HeadM,Meter.DropPa,Rig.HeatJ,Rig.LiftJ,Rig.Balance());
        Shot(FString::Printf(TEXT("Pipe-%s.png"),NameText));
    };
    if (Frame==2553) InspectWater(TEXT("Closed"),true,0);
    if (Frame==2560) {Tap(EKeys::Tab,3); Tap(EKeys::Equals);}
    if (Frame==2593) InspectWater(TEXT("Quarter"),true,1);
    if (Frame==2600) Tap(EKeys::Equals,3);
    if (Frame==2675) InspectWater(TEXT("Wide"),true,4);
    if (Frame==2680) {Tap(EKeys::V); Tap(EKeys::Up,4); Tap(EKeys::Enter);}
    if (Frame==2715) InspectWater(TEXT("Cut"),false,4);
    if (Frame==2720) {Tap(EKeys::V); Tap(EKeys::Down,4); Tap(EKeys::Enter); Tap(EKeys::H);}
    if (Frame==2763) InspectWater(TEXT("Rejoined"),true,4);
    if (Frame>=40 && Frame<=2780 && Frame%2==0 &&
        FParse::Param(FCommandLine::Get(),TEXT("IngenuityMotion")))
        Shot(FString::Printf(TEXT("ForgeSeq-%04d.png"),Frame));
    if (Frame==2800)
    {
        UE_LOG(LogTemp,Display,TEXT("INGENUITY FORGE route %s"),Failed ? TEXT("FAIL") : TEXT("PASS"));
        FPlatformMisc::RequestExitWithStatus(false,Failed ? 1 : 0);
    }
}
}
#endif
