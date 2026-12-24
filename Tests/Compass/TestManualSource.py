"""Structural route/ownership assertions. Not a substitute for Unreal compile/play."""
from pathlib import Path
root=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/UI"
def read(name):return (root/name).read_text(encoding="utf-8")
manual=read("CompassManual.cpp")
menu=read("WayfinderMenu.cpp")
route=read("CompassManualRoute.cpp")
bridge=read("CompassManualServices.cpp")
pages=read("CompassManualPages.cpp")
assert '#include "String/LexFromString.h"' in manual and 'Misc/LexFromString.h' not in manual
assert 'OpenCompassManual(FString InitialCategory)' in route
assert menu.count('OpenCompassManual();')==4
# Native art comparison destinations must enter the same Settings owner.
for marker in ('LanternHollow::Visiting(Session->PC->GetWorld())','Site->LanternComparison'):
    block=menu.split(marker,1)[1].split('break;',1)[0]
    assert 'OpenCompassManual();' in block and 'Return to Windward' in block
assert menu.count('CompassOpen) return FReply::Unhandled()')>=4
assert 'if(CompassOwnerPage&&Next==EFieldPage::Home){ResumeCompassManual();return;}' in menu
assert 'if(!Saved){Menu->ResumeCompassManual();return;}' in menu
assert 'Self->Show(EFieldPage::Settings);' in route
assert 'Page==EFieldPage::Developer&&InitialCategory==TEXT("Developer")' in route
assert 'OpenCompassManual(TEXT("Flight"))' in read("WayfinderActions.cpp")
assert 'OpenCompassManual(TEXT("Developer"))' in read("WayfinderDeveloper.cpp")
assert 'Compass::Storage::Save(Slots,&Registry,Profile,MetadataGeneration)' in bridge
assert 'Native.MakeAdapters()' in bridge
assert 'Session->Preferences->Save(' not in bridge and 'GConfig->Set' not in bridge
assert 'Presets::Compare(' in bridge and 'Presets::Stage(' in bridge
assert 'Editing->ApplySelected(' in bridge and 'Services->PendingGroups' in manual
assert 'Capture.Start(Goal,true)' in pages and 'Capture.Stop()' in pages
assert 'SETTINGS PAGE TIMINGS / NOT A GAMEPLAY BENCHMARK' in pages
assert 'THEORETICAL STUDY' in pages
assert 'Services->Inspect' in bridge and 'Compass::Inspection::Inspect' in bridge
assert 'Compass::Laboratory::Wing' in pages
assert 'Services->Compare=' in bridge and 'Native.BeginCompare(Id,*Value.Pending)' in bridge and 'Native.EndCompare()' in bridge
assert 'SetRenderOpacity(0.f)' in manual and 'SetRenderOpacity(1.f)' in manual
assert 'Presets::SaveJournal(' in bridge and 'ReadLibrarySlot' in bridge and 'Presets::RecoverJournal' in bridge
assert 'Services->ConfirmImport' in bridge and 'ReviewedImport!=Text' in bridge
assert 'Services->RenameDuplicatePreset' in bridge and 'Services->SavePreset' in bridge
assert 'LocalProfiles::Save(ProfileSlots' in bridge and 'Services->SaveProfileSnapshot' in bridge
assert 'Apply reviewed fields to current player' in pages and 'This does not switch identity' in pages
assert 'Services->ApplyProfileFields' in bridge and 'ReviewedProfileChanges' in bridge
assert 'Review portable export' in pages and 'Import a personal data copy' in pages
assert 'Services->CompareProfiles' in bridge and 'StageProfileFields' in bridge
assert 'Services->SaveCategoryPins' in bridge and 'Services->StageRestore' in bridge
assert 'Session->Visit(' not in route
# Paint-only folio effects cannot alter the real button/slider ownership or
# input position. Reduced motion is read from actual owner presentation.
assert 'Compass::Folio::Trace(Lines,Progress)' in manual
assert 'Compass::Folio::Opening(V.X,Elapsed,false)' in manual
assert 'AnimateOpening=!PaperOpened&&!ReduceMotion' in manual
assert 'OnHovered_Lambda([Brush]' in manual and 'OnPressed_Lambda([Brush]' in manual
assert 'SNew(SSlider).Style(&InstrumentSliderStyle())' in manual
assert 'Gauge->Invalidate(EInvalidateWidgetReason::Paint)' in manual
assert 'SliderDragValue=Quantized' in manual and 'SetValue(Id,V.GetValue())' in manual
assert 'MEASUREMENT PLATE / CANONICAL RANGE' in manual
assert 'RefreshPresentation()' in manual and 'R.Effective.IsSet()' in manual
assert 'HasFocusedDescendants()' in manual and 'HasFocusedTextEditor()' in manual
assert 'AccessibleText_Lambda' in manual and 'EAccessibleBehavior::Custom' in manual
assert 'native Slate navigates focused real controls' in manual
assert 'Services->MovePin' in manual and 'Editing->OrderPins' in bridge
print("Compass manual structural checks passed; native build/render/input not run.")
