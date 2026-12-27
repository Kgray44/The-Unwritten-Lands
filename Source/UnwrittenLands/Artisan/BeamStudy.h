#pragma once
#include "BeamReceipt.h"

namespace Artisan
{
// Disposable view for one local user. The host provides only the permitted
// survey. No inventory, grant or reservation is created on page open.
struct BeamStudy
{
    TimberSurvey Survey{};
    BeamPattern Pattern{};
    BeamIntent Intent{};
    BeamYield Yield{};
    bool Selected=false;
    std::int32_t ClearOffcutMm=0;
    void Mark(CutMark M)
    {
        Intent.Mark=M;
        Yield=MeasureBeam(Survey,Pattern,M);
        ClearOffcutMm=std::int32_t(LayOutOffcut(Survey,Yield).Longest);
    }
    void Reset() { Mark(SuggestBeam(Survey,Pattern)); }
    void Turn() { Mark({Intent.Mark.Length,!Intent.Mark.FromTail}); }
    bool CanStep(int Direction) const
    {
        if (!Selected || (Direction!=1 && Direction!=-1)) return false;
        const auto Next=std::int64_t(Intent.Mark.Length)+Direction;
        return Next>=Pattern.Length && Next<=std::int64_t(Pattern.Length)+Pattern.ScribeAllowance &&
            Next<=Yield.Useful && Next<=5000 && Next>0;
    }
    void Step(int Direction)
    {
        if (CanStep(Direction)) Mark({Intent.Mark.Length+Direction,Intent.Mark.FromTail});
    }
    const char* Reason() const
    {
        switch (Yield.Fit)
        {
        case TimberFit::Inspect: return "Inspect the interior first";
        case TimberFit::Condition: return "Choose sounder timber";
        case TimberFit::Wet: return "Let the wood dry before cutting";
        case TimberFit::Section: return "Choose a matching cross section";
        case TimberFit::Length: return "Leave room for the cut and both ends";
        case TimberFit::Defect:
            return MeasureBeam(Survey,Pattern,{Intent.Mark.Length,!Intent.Mark.FromTail}).Fit==TimberFit::Ready ?
                "A defect crosses this cut. Try the other end" : "A defect crosses both cuts. Choose another billet";
        case TimberFit::Ready: return Intent.Mark.FromTail ? "Measure from the right end" : "Measure from the left end";
        default: return "Inspect a suitable billet";
        }
    }
};

inline BeamStudy OpenBeamStudy(const BeamAuthority& A,std::uint64_t Operation,std::uint64_t GraphRevision)
{
    if (!Operation || !GraphRevision || !A.Focus.Reachable || !A.Focus.Access.Authorized ||
        !A.Focus.Actor || !A.Focus.Fixture || !SurveyMatches(A.Survey)) return {};
    BeamStudy V{A.Survey,A.Pattern,MarkBeam(A,Operation,GraphRevision,{}),{},true};
    V.Reset();
    return V;
}

// Never turn an old page into a different cut when the host updates stock.
inline const char* BeamBlocker(const BeamStudy& V,const BeamAuthority& Live,std::uint64_t Revision)
{
    if (!V.Selected || !Live.Focus.Reachable || !Live.LocalSupport || !Live.Focus.Access.Authorized)
        return "Return to the workbench";
    if (Live.Survey!=V.Survey || Live.Pattern!=V.Pattern ||
        MarkBeam(Live,V.Intent.Operation,Revision,V.Intent.Mark)!=V.Intent)
        return "The stock or bay changed. Inspect again";
    if (!Live.HandsFree) return "Set down what you are holding";
    if (!Live.Focus.Access.ToolReady) return "Bring the saw within reach";
    if (!Live.Focus.Access.OutputReady) return "Make room for the beam and offcut";
    return V.Yield.Fit==TimberFit::Ready ? nullptr : V.Reason();
}
}
