// Native chart drawing. All coordinates originate in the bound sheet.
// The paper, compass, ruler and focus ring are static, including in reduced motion.
static FLinearColor Pigment(uint8 R,uint8 G,uint8 B)
{
    return FLinearColor::FromSRGBColor(FColor(R,G,B));
}

template<class Fill,class Line,class Projection,class VisibleAt>
void GroundInk(const Journey::FMapLive& Now,FVector2f Size,Fill Box,Line Stroke,Projection Plot,VisibleAt Visible) const
{
    const bool Contrast=Session->Preferences->Options.HighContrast;
    const auto Ink=Contrast ? FLinearColor::Black : Pigment(33,68,60);
    const auto River=Contrast ? Pigment(0,49,137) : Pigment(26,94,121);
    const auto Sepia=Contrast ? Pigment(70,70,70) : Pigment(148,133,98);
    Box(0,{0,0},Size,Contrast ? FLinearColor::White : Pigment(242,235,212));
    if (!Contrast)
    {
        // Sparse fibres are screen decorations, independent of world or seed.
        for (int I=0; I<80; ++I)
        {
            const FVector2f P(Size.X*((I*241)%997)/997.f,Size.Y*((I*97)%211)/211.f);
            Stroke(0,{P,P+FVector2f(7.f+I%7,.8f)},Sepia.CopyWithNewOpacity(.14f),.7f);
        }
    }
    int Drawn=0;
    for (const auto& Contour:Lines)
    {
        if (Zoom<1.f || Drawn>=4096) break;
        const auto A=Plot(FVector(Contour.A.X,Contour.A.Y,0.));
        if (!Visible(A,12.f*Zoom)) continue;
        const auto B=Plot(FVector(Contour.B.X,Contour.B.Y,0.));
        Stroke(1,{A,B},Sepia,Contrast ? 1.6f : 1.f);
        ++Drawn;
    }
    for (const auto& Pair:Sheet.Cells)
    {
        const auto P=Plot(Pair.Value.Sample);
        if (!Visible(P,10)) continue;
        if (Water(Pair.Value))
        {
            // A short stroke at a wet sample, never a predicted channel.
            const float R=FMath::Clamp(Zoom*.75f,2.f,8.f);
            Stroke(2,{P+FVector2f(-R,1),P,P+FVector2f(R,-1)},River,Contrast ? 4.f : 3.f);
        }
        else Box(1,P-FVector2f(1,1),{2,2},Ink);
    }
    for (const auto& Leg:Sheet.Legs)
    {
        const auto A=Plot(Leg.From),B=Plot(Leg.To);
        if (Visible(A,(A-B).Size())) Stroke(2,{A,B},Ink,Contrast ? 2.8f : 1.7f);
    }
    if (Page.Index>=0 || NameBox) return;
    if (ShowReport && Now.CreekExcerpt && Now.CreekExpiry==Current.CreekExpiry &&
        Now.CreekExcerpt==Current.CreekExcerpt)
    {
        // Coarse only. Never feed a report to Hit, Pick, Sight or the journal.
        const auto Area=Meridian::Report({Now.CreekExcerpt->X,Now.CreekExcerpt->Y},
            Now.State!=Journey::EMapState::Unavailable,Now.CreekExpiry>0.,ShowReport);
        if (Area)
        {
            const auto Middle=Plot(FVector(Area->North,Area->East,0.));
            const auto Dye=Contrast ? Pigment(81,0,102) : Pigment(108,72,109);
            const float R=32.f*Zoom;
            for (float Offset=-2*R;Offset<2*R;Offset+=14.f)
            {
                const auto A=Middle+FVector2f(FMath::Max(-R,Offset-R),FMath::Min(R,Offset+R));
                const auto B=Middle+FVector2f(FMath::Min(R,Offset+R),FMath::Max(-R,Offset-R));
                Stroke(3,{A,B},Dye.CopyWithNewOpacity(.55f),1.4f);
            }
        }
    }
    const auto C=Size*.5f;
    Stroke(3,{C-FVector2f(5,0),C+FVector2f(5,0)},Ink,1.2f);
    Stroke(3,{C-FVector2f(0,5),C+FVector2f(0,5)},Ink,1.2f);
    if (Pencil.Start)
    {
        const auto A=Plot(FVector(Pencil.Start->North,Pencil.Start->East,0));
        const auto B=Pencil.End ? Plot(FVector(Pencil.End->North,Pencil.End->East,0)) : C;
        // A square at the tail and a hollow diamond at the far end keep
        // direction legible even on monochrome paper.
        if (Visible(A,5.f)) Box(3,A-FVector2f(3,3),{6,6},Ink);
        if (Pencil.End && Visible(B,8.f)) Stroke(3,{B+FVector2f(0,-6),B+FVector2f(6,0),B+FVector2f(0,6),
            B+FVector2f(-6,0),B+FVector2f(0,-6)},Ink,2.f);
        const int Count=FMath::Clamp(FMath::CeilToInt((B-A).Size()/12.f),1,512);
        for (int I=0;I<Count;++I)
        {
            const FVector2f P=A+(B-A)*(float(I)/Count);
            if (Visible(P,12.f)) Stroke(3,{P,P+(B-A)*(.5f/Count)},Sepia,2.f);
        }
    }
}

template<class Fill,class Line,class Type>
void CompassInk(FVector2f Size,const FFieldInk& Ink,Fill Box,Line Stroke,Type Label) const
{
    const auto& Pref=*Session->Preferences.Get();
    const auto Bar=Meridian::Scale(Zoom);
    const float End=Size.X-172.f,Start=End-float(Bar.Pixels);
    Stroke(6,{{Start,48},{Start,55},{End,55},{End,48}},Ink.Ivory,2);
    Stroke(6,{{(Start+End)*.5f,51},{(Start+End)*.5f,55}},Ink.Brass,2);
    Label(Distance(Pref,Bar.Metres,1),End-112,13,13,Ink.Ivory);
    const FVector2f C(Size.X-55,48);
    Label(TEXT("N"),C.X-7,1,12,Ink.Brass);
    for (int I=0;I<12;++I)
    {
        const float A=UE_PI*I/6.f;
        const FVector2f Dir(FMath::Sin(A),-FMath::Cos(A));
        Stroke(6,{C+Dir*(I%3 ? 21.f : 16.f),C+Dir*25.f},Ink.Ivory,1.5f);
    }
    const auto* Cam=Session->PC->PlayerCameraManager.Get();
    if (Cam)
    {
        const auto Look=Cam->GetCameraRotation().Vector();
        const Journey::FSurveyLine Heading(Look.X,Look.Y,Look.Z);
        if (Heading.HasBearing)
        {
            const float A=float(FMath::DegreesToRadians(Heading.Heading));
            const FVector2f D(FMath::Sin(A),-FMath::Cos(A)),Side(-D.Y,D.X);
            Stroke(6,{C-D*15.f,C+D*19.f},Ink.Ivory,2);
            Stroke(6,{C+Side*5.f,C+D*19.f,C-Side*5.f},Ink.Brass,2.7f);
            Label(FString::Printf(TEXT("%03d°"),Heading.Degrees()),End+8,30,12,Ink.Ivory);
        }
    }
    if (Page.Index>=0) return;
    Box(5,{0,Size.Y-122},{Size.X,122},Ink.Deep);
    const bool Narrow=Size.X<900*Ink.Scale;
    const FString Help=Tool>=0 ? FString(Current.CreekExcerpt ?
        TEXT("D-pad   Choose     A   Use     Y   Shared area     B   Cancel") :
        TEXT("D-pad   Choose     A   Use     B   Cancel")) :
        Current.CreekExcerpt ? FString(ShowReport ?
            TEXT("Hatching · shared creek area     J or View then Y   Hide") :
            TEXT("Shared creek report available     J or View then Y   Show")) :
        Narrow ? FString(TEXT("View / Space   Tools    A   Places    B   Back")) :
        FString(TEXT("View / Space   Tools      D-pad   Pan      LB / RB   Zoom      Tab / A   Places      Y   Locate      B   Back"));
    const bool ShowHelp=Tool>=0 || Feedback.IsEmpty();
    const FString Message=ShowHelp ? Help : Feedback;
    Label(Message,18,Size.Y-119,13,ShowHelp ? Ink.Mist : Ink.Brass);
    const TCHAR* Names[]={TEXT("R · Mark"),TEXT("N · Name"),TEXT("P · First print"),TEXT("H · Sight"),
        Pencil.End ? TEXT("G · Erase") : TEXT("G · Sketch"),Recording ? TEXT("T · End walk") : TEXT("T · Track"),
        TEXT("Enter / X · Read"),TEXT("F10 · Walk")};
    const float W=Size.X*.25f;
    for (int I=0;I<8;++I)
    {
        const float X=W*(I%4),Y=Size.Y-84+42*(I/4);
        if (Tool==I)
        {
            Box(6,{X+3,Y+1},{W-6,39},Ink.Brass);
            Stroke(7,{{X+8,Y+14},{X+14,Y+20},{X+8,Y+26}},Ink.Deep,2);
        }
        else Stroke(6,{{X+7,Y},{X+W-7,Y}},Ink.Mist.CopyWithNewOpacity(.42f),1);
        Label(Names[I],X+19,Y+6,13,Tool==I ? Ink.Deep : Ink.Ivory);
    }
}

bool ClickInk(FVector2D P,FVector2D Size)
{
    if (NameBox) return true;
    if (Page.Index>=0 || P.Y<Size.Y-122.) return false;
    if (P.Y>=Size.Y-84. && P.X>=0. && P.X<Size.X && Size.X>0.)
        InkAction(EInk(int(P.X*4./Size.X)+(P.Y>=Size.Y-42. ? 4 : 0)));
    return true;
}
