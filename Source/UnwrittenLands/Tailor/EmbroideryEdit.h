#pragma once
#include "SewnOutline.h"
#include <vector>

namespace Tailor::EmbroideryEdit
{
// Only paper dimensions and a stitch path belong to a design. No keys,
// condition, entitlement, material identity or inventory live here.
enum class EdgeFinish { Running, Twin, Zigzag };
enum class PatchSet { Single, Across, Along };

struct Mending
{
    static constexpr int Columns=7, Rows=9, Pins=Columns*Rows, Turn=12;
    int Grade=1,Count=0;
    std::array<int,40> Path{};
    // Index I belongs to the run arriving at Path[I]. A border is
    // sewn separately, even when it uses the same colour as the mark.
    std::array<bool,40> Braid{};
    bool Binding=false,StartBehind=false;
    int PitchMm=12; // longest pair, one exposed and one hidden bite
    bool RightSleeve=false;
    EdgeFinish Finish=EdgeFinish::Running;
    PatchSet Set=PatchSet::Single;
    int TowardCuffMm=0; // relative to the selected pattern's arm datum

    bool operator==(const Mending&) const = default;
    int Width() const { return Valid() ? 72+24*Grade : 0; }
    int Height() const { return Valid() ? 108+36*Grade : 0; }
    int RawWidth() const { const int W=Width(); return W>0 ? W+2*Turn : 0; }
    int RawLength() const { const int H=Height(); return H>0 ? H+2*Turn : 0; }
    bool Paired() const { return Valid() && Set!=PatchSet::Single; }
    bool HasInnerRun() const
    {
        if (!Valid()) return false;
        for (int I=3;I+1<Count;++I) if (Path[I]==Path[0]) return true;
        return false;
    }
    int BlankSpanMm() const { return RawWidth()*(Set==PatchSet::Across ? 2 : 1); }
    int BlankRunMm() const { return RawLength()*(Set==PatchSet::Along ? 2 : 1); }
    bool Valid() const
    {
        if (Set!=PatchSet::Single && Set!=PatchSet::Across && Set!=PatchSet::Along) return false;
        if (Finish!=EdgeFinish::Running && Finish!=EdgeFinish::Twin && Finish!=EdgeFinish::Zigzag) return false;
        if (TowardCuffMm< -20 || TowardCuffMm>20 || TowardCuffMm%10) return false;
        if (PitchMm!=6 && PitchMm!=12 && PitchMm!=18) return false;
        if (Grade<0 || Grade>2 || Count<0 || Count>int(Path.size())) return false;
        for (int I=0;I<Count;++I)
            if (Path[I]<0 || Path[I]>=Pins || (I && Path[I-1]==Path[I])) return false;
        return true;
    }
    bool Stitch(int Pin,bool Accent=false)
    {
        if (!Valid() || Pin<0 || Pin>=Pins || Count==int(Path.size()) ||
            (Count && Path[Count-1]==Pin)) return false;
        Braid[Count]=Count>0 && Accent;
        Path[Count++]=Pin;
        return true;
    }
    bool Undo()
    {
        if (!Valid() || !Count) return false;
        Path[--Count]=0;
        Braid[Count]=false;
        return true;
    }
    struct Hole { double X,Y; };
    Hole At(int Pin) const
    {
        // Invalid data has no hoop coordinate. Zero is outside the valid pin area.
        if (!Valid() || Pin<0 || Pin>=Pins) return {};
        return {12.+(Width()-24.)*(Pin%Columns)/(Columns-1),12.+(Height()-24.)*(Pin/Columns)/(Rows-1)};
    }
    struct Allowance
    {
        int ThreadMm{},BraidMm{},Runs{},Bites{};
        int Total() const { return ThreadMm+BraidMm; }
    };

    // Alternate exposed and hidden bites along every stroke. Count both
    // sides and allow two 40 mm tails at each restart, excluding knots.
    // Round each spool up once. No yarn jumps invisibly between colours.
    template<class Segment>
    Allowance TraceStrokes(Segment Draw) const
    {
        if (!Valid()) return {};
        double Length[2]{};
        int Runs=0,Bites=0;
        auto Line=[&](Hole A,Hole B,bool Border,bool Accent,bool Restart,int To)
        {
            const double Span=std::hypot(B.X-A.X,B.Y-A.Y);
            Length[Accent]+=Span;
            if (Restart) { Length[Accent]+=80.; ++Runs; }
            const int Pairs=int(std::ceil(Span/PitchMm));
            Bites+=Pairs;
            for (int I=0;I<2*Pairs;++I)
            {
                auto Point=[&](double T){return Hole{A.X+(B.X-A.X)*T,A.Y+(B.Y-A.Y)*T};};
                // Tie an exposed bite to the nearer control point, by
                // path index. A crossing may revisit a hole in another yarn.
                const int Anchor=Border ? -1 : (I<Pairs ? To-1 : To);
                Draw(Point(double(I)/(2*Pairs)),Point(double(I+1)/(2*Pairs)),
                    Border,(I%2==0)!=StartBehind,Accent,Anchor,To);
            }
        };
        // Both rows land inside the 12 mm turn. On the chevron,
        // a half-tooth advances at least 8 mm before dipping 4 mm
        // inward. Neighbouring sides cannot cross at the corners.
        auto Perimeter=[&](double Inset,bool Accent,bool Zigzag)
        {
            const double X=Width()-Inset,Y=Height()-Inset;
            const Hole Edge[]={{Inset,Inset},{X,Inset},{X,Y},{Inset,Y},{Inset,Inset}};
            for (int I=1;I<5;++I)
            {
                const auto A=Edge[I-1],B=Edge[I];
                if (!Zigzag) { Line(A,B,true,Accent,I==1,-1); continue; }
                const double DX=B.X-A.X,DY=B.Y-A.Y,Span=std::hypot(DX,DY);
                const int Steps=2*int(Span/16.);
                auto Last=A;
                for (int J=1;J<=Steps;++J)
                {
                    const double T=double(J)/Steps,Offset=(J%2 ? 4. : 0.)/Span;
                    const Hole Next{A.X+T*DX-Offset*DY,A.Y+T*DY+Offset*DX};
                    Line(Last,Next,true,Accent,I==1 && J==1,-1);
                    Last=Next;
                }
            }
        };
        Perimeter(5.,Binding,Finish==EdgeFinish::Zigzag);
        if (Finish==EdgeFinish::Twin) Perimeter(9.,!Binding,false);
        for (int I=1;I<Count;++I)
            Line(At(Path[I-1]),At(Path[I]),false,Braid[I],I==1 || Braid[I]!=Braid[I-1],I);
        return {int(std::ceil(Length[0])),int(std::ceil(Length[1])),Runs,Bites};
    }
    template<class Segment>
    Allowance TracePins(Segment Draw) const
    {
        return TraceStrokes([&](Hole A,Hole B,bool Edge,bool Face,bool Accent,int Anchor,int)
        { Draw(A,B,Edge,Face,Accent,Anchor); });
    }
    template<class Segment>
    Allowance Trace(Segment Draw) const
    {
        return TracePins([&](Hole A,Hole B,bool Edge,bool Top,bool Accent,int)
        { Draw(A,B,Edge,Top,Accent); });
    }
    // The pair is two separately finished pieces. Allow tails on
    // each sleeve. The geometric trace above always draws just one.
    Allowance Spools() const
    {
        auto Bill=Trace([](Hole,Hole,bool,bool,bool){});
        if (Paired()) Bill={2*Bill.ThreadMm,2*Bill.BraidMm,2*Bill.Runs,2*Bill.Bites};
        return Bill;
    }
    int ThreadMm() const { return Spools().Total(); }
    template<class Segment>
    int Sew(Segment Draw) const
    {
        return Trace([&](Hole A,Hole B,bool Edge,bool Face,bool){ Draw(A,B,Edge,Face); }).Total();
    }

};

enum class Action { Begin, ChooseStroke, Hold, PreviousStroke, NextStroke, UseThread, UseBraid, Done, Compare, Undo };
class ColourEditor
{
    struct Page { Mending Line; };
    Mending Source;
    Page Current;
    std::vector<Page> Earlier;
    bool ShowingSource=false;
    // Stroke I arrives at Path[I]. Two strokes may cross, retrace a
    // line or end at the same hole in completely different yarns.
    struct Selection
    {
        int At=0,From=0;
        bool operator==(const Selection&) const = default;
        bool Includes(int I) const
        {
            const int End=From ? From : At;
            return At>0 && I>=std::min(At,End) && I<=std::max(At,End);
        }
        bool Valid(const Mending& Work) const
        {
            return Work.Valid() && At>0 && At<Work.Count && From>=0 && From<Work.Count;
        }

        // Measure in paper millimetres, only against visible bites.
        // A repeated tap at a crossing cycles through coincident strokes.
        int Pick(const Mending& Work,Mending::Hole P,double Radius) const
        {
            if (!Work.Valid() || Work.Count<2 || !std::isfinite(P.X) || !std::isfinite(P.Y) ||
                !(Radius>0. && Radius<=Work.Width())) return 0;
            std::array<double,40> Distance;
            Distance.fill(Radius*Radius+1.);
            Work.TraceStrokes([&](Mending::Hole A,Mending::Hole B,bool Edge,bool Face,bool,int,int I)
            {
                if (Edge || !Face || I<1) return;
                const double X=B.X-A.X,Y=B.Y-A.Y;
                const double U=P.X-A.X,V=P.Y-A.Y;
                const double T=std::clamp((X*U+Y*V)/(X*X+Y*Y),0.,1.);
                const double Dx=U-T*X,Dy=V-T*Y;
                Distance[I]=std::min(Distance[I],Dx*Dx+Dy*Dy);
            });
            const double Best=*std::min_element(Distance.begin(),Distance.end());
            if (Best>Radius*Radius) return 0;
            // Start with the nearest stroke. Allow a small amount of
            // pointer drift at the crossing on a second tap.
            const double Near=std::min(Radius,std::sqrt(Best)+Radius*.22);
            const bool Again=Valid(Work) && Distance[At]<=Near*Near;
            const double Limit=Again ? Near*Near : std::min(Radius*Radius,Best+1.e-6);
            const int Start=Again ? At-1 : Work.Count-1;
            for (int I=Start;I>=1;--I) if (Distance[I]<=Limit) return I;
            for (int I=Work.Count-1;I>Start;--I) if (Distance[I]<=Limit) return I;
            return 0;
        }
    } Span;

    bool InColour() const { return Span.Valid(Current.Line) && !ShowingSource; }
    std::optional<Mending> Recolour(bool Braid) const
    {
        if (!InColour() || !Current.Line.Valid()) return {};
        auto Next=Current.Line;
        for (int I=1;I<Next.Count;++I)
            if (Span.Includes(I)) Next.Braid[I]=Braid;
        if (Next==Current.Line) return {};
        return Next;
    }
public:
    explicit ColourEditor(const Mending& Work):Source(Work),Current{Work} {}
    const Mending& Shown() const {return ShowingSource ? Source : Current.Line;}
    const Mending& Draft() const {return Current.Line;}
    int Selected() const {return InColour()?Span.At:0;}
    int Anchor() const {return InColour()?Span.From:0;}
    std::size_t UndoCount() const {return Earlier.size();}
    int Pick(Mending::Hole p,double radius) const
    {return ShowingSource?0:Span.Pick(Current.Line,p,radius);}
    bool Change(Action what,int target=0)
    {
        if (!Source.Valid() || !Current.Line.Valid()) return false;
        if (what==Action::ChooseStroke)
        {
            if (ShowingSource || target<1 || target>=Current.Line.Count || target==Span.At) return false;
            Span.At=target;
            return true;
        }
        if (what==Action::Begin)
        {
            if (InColour() || ShowingSource || Current.Line.Count<2) return false;
            Span={1,0};
            return true;
        }
        if (InColour())
        {
            if (what==Action::Done) { Span={}; return true; }
            if (what==Action::Hold) { Span.From=Span.From ? 0 : Span.At; return true; }
            if (what==Action::PreviousStroke || what==Action::NextStroke)
            {
                const int next=Span.At+(what==Action::NextStroke?1:-1);
                if (next<1 || next>=Current.Line.Count) return false;
                Span.At=next;
                return true;
            }
            if (what!=Action::UseThread && what!=Action::UseBraid && what!=Action::Undo) return false;
        }
        if (what==Action::Compare)
        {
            if (Current.Line==Source) return false;
            ShowingSource=!ShowingSource;
            return true;
        }
        if (ShowingSource) return false;
        if (what==Action::Undo)
        {
            if (Earlier.empty()) return false;
            Current=Earlier.back();
            Earlier.pop_back();
            return true;
        }
        if (what!=Action::UseThread && what!=Action::UseBraid) return false;
        const auto next=Recolour(what==Action::UseBraid);
        if (!next || !next->Valid()) return false;
        if (Earlier.size()>=16) Earlier.erase(Earlier.begin());
        Earlier.push_back(Current);
        Current.Line=*next;
        return true;
    }
};
}
