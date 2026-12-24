"""Source-only regression: real offscreen pointer lifecycle and ink fields."""
import re
import unittest
from pathlib import Path

UI=Path(__file__).resolve().parents[2]/"Source"/"UnwrittenLands"/"UI"


class ReviewRepair(unittest.TestCase):
    def test_real_pointer_lifecycle(self):
        helper=(UI/"CompassReviewPointer.h").read_text()
        order=("GetBubblePath","RoutePointerMoveEvent(Path,Move,false)","if(!Target->IsHovered())",
               "RoutePointerDownEvent(Path,Press)","Target->HasMouseCapture()",
               "RoutePointerUpEvent(Path,Release)","return Down&&Up&&WasHovered&&Captured;")
        positions=[helper.index(x) for x in order]
        self.assertEqual(positions,sorted(positions))
        self.assertIn("FWidgetPath Path",helper)
        self.assertNotIn("ExecuteOnClick",helper)
        self.assertNotIn("SetCursorPos",helper)
        setup=(UI/"WayfinderCompassReview.cpp").read_text()
        creation=(UI/"WayfinderCompassCreationReview.cpp").read_text()
        for route in (setup,creation):
            self.assertIn("CompassReviewInput::Click(Slate,P.ToSharedRef(),Text)",route)
            self.assertIn("Slate.SetKeyboardFocus(Menu.ToSharedRef(),EFocusCause::SetDirectly)",route)
            self.assertIn("if(!Menu->HasKeyboardFocus())return false",route)
            self.assertIn("ReviewIndex=-1",route)
            self.assertIn("if(ReviewIndex<0)",route)
        self.assertIn('if(!Menu||!Session->FrontDoor)return Wait(TEXT("actual title not ready"))',setup)
        self.assertNotIn("Session->FrontDoor=true",setup)
        self.assertIn("CompassRouteFailure.png",setup)
        self.assertIn("CompassCreationFailure.png",creation)
        self.assertIn("if(!Admitted)",creation)
        self.assertIn("creation owner page did not open",creation)

    def test_selected_field_actions_precede_long_expert_notes(self):
        manual=(UI/"CompassManual.cpp").read_text(encoding="utf-8")
        notes=manual.split("void SCompassManual::BuildNotes()",1)[1].split("void SCompassManual::SelectCategory",1)[0]
        self.assertIn("if(NewNote&&NotesScroll)NotesScroll->SetScrollOffset(0.f)",notes)
        for control in ('TEXT("Pin")','TEXT("Protect")','TEXT("Reset field")','TEXT("Hold to compare the actual scene")'):
            self.assertLess(notes.index(control),notes.index('Paragraph(TEXT("Increase")'))
            self.assertEqual(notes.count(control),1)
        self.assertIn("D->QuickAccess&&!!Services->TogglePin",notes)
        self.assertIn("D->LockEligible&&!!Services->ToggleProtect",notes)
        self.assertIn("D->Previewable&&R.Pending.IsSet()&&!!Services->Compare",notes)
        self.assertIn("button not in visible hit path",(UI/"CompassReviewPointer.h").read_text())
        probe=(UI/"WayfinderCompassReview.cpp").read_text()
        self.assertIn('!Click(TEXT("Pin"))',probe)
        self.assertIn('Services->Read(Bloom).Pinned',probe)


    def test_ink_fields_preserve_editing(self):
        style=(UI/"CompassEditableInk.h").read_text()
        for action in ("SetBackgroundImageNormal","SetBackgroundImageHovered","SetBackgroundImageFocused","SetBackgroundImageReadOnly",
                       "SetForegroundColor","SetFocusedForegroundColor","SetReadOnlyForegroundColor","SetTextStyle","static const FEditableTextBoxStyle"):
            self.assertIn(action,style)
        self.assertIn("High?FLinearColor::White",style);self.assertIn("High?FLinearColor::Black",style)
        for name in ("CompassManual.cpp","CompassManualPages.cpp"):
            source=(UI/name).read_text(encoding="utf-8")
            constructs=re.findall(r"S(?:Assign)?New\((?:SearchBox,)?S(?:MultiLine)?EditableTextBox\)",source)
            styles=re.findall(r"S(?:Assign)?New\((?:SearchBox,)?S(?:MultiLine)?EditableTextBox\)\.Style\(&CompassEditableInk::Style",source)
            self.assertGreater(len(constructs),0);self.assertEqual(len(constructs),len(styles))
        manual=(UI/"CompassManual.cpp").read_text(encoding="utf-8")
        self.assertIn("SearchBox.ToSharedRef()",manual)
        self.assertIn("Search.IsEmpty()&&SearchBox&&!SearchBox->HasKeyboardFocus()&&!SearchBox->HasFocusedDescendants()",manual)
        self.assertIn("EVisibility::HitTestInvisible:EVisibility::Collapsed",manual)
        self.assertIn("OnTextChanged(this,&SCompassManual::OnSearchChanged)",manual)
        def luminance(rgb):
            sr=[v/255 for v in rgb]
            return sum(c*w for c,w in zip((v/12.92 if v<=.04045 else ((v+.055)/1.055)**2.4 for v in sr),(.2126,.7152,.0722)))
        for bg in ((250,239,208),(255,245,217),(235,217,180)):
            self.assertGreater((luminance(bg)+.05)/(luminance((42,37,28))+.05),7)
            self.assertGreater((luminance(bg)+.05)/(luminance((92,73,49))+.05),4.5)


if __name__=="__main__":unittest.main()
