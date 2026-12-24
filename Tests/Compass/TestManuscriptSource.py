"""Source contract: actual licensed staged font path and passive native manuscript.
This does not prove glyph rendering, focus visibility, or acceptance in Unreal.
"""
from pathlib import Path
import subprocess
root=Path(__file__).resolve().parents[2]
ui=root/"Source"/"UnwrittenLands"/"UI"
font=(ui/"WayfinderManuscriptFont.h").read_text(encoding="utf-8")
manual=(ui/"CompassManual.cpp").read_text(encoding="utf-8")
pages=(ui/"CompassManualPages.cpp").read_text(encoding="utf-8")
style=(ui/"WayfinderStyle.cpp").read_text(encoding="utf-8")
def git(*args):return subprocess.check_output(["git","-C",str(root),*args],text=True)
for name in ("IMFellEnglish.ttf","Caveat.ttf"):
    assert name in font
    assert git("ls-files","Content/WayfinderFonts/"+name).strip()
    assert git("ls-files","Content/WayfinderFonts/"+name.replace(".ttf","-OFL.txt")).strip()
config=git("show","HEAD:Config/DefaultGame.ini")
assert '+DirectoriesToAlwaysStageAsNonUFS=(Path="WayfinderFonts")' in config
assert 'ProjectContentDir()/TEXT("WayfinderFonts")' in font
assert 'FileExists(*Path)' in font
assert 'Contrast||Role==EFace::Utility' in font and 'AdmittedFace' in font
assert 'WayfinderManuscriptFont.h' in style and 'return Make(Tracking>50?EFace::Script:EFace::Book' in style
assert 'Compass::Folio::ReadingRole(Size,true)' in manual and 'Compass::Folio::ScaledPoints' in manual
assert 'Compass::Folio::ReadingRole(Size,true)' in pages and 'Contrast()' in pages
assert 'Label(TEXT("The Field Manual"),32,Ink,true)' in manual
assert manual.count('HighContrast,EFace::Script')==2
assert 'Font(Type(13,false,TextScale)).SelectAllTextWhenFocused' in manual
assert 'Folio::BindingGutter(Gutter*.5f)' in manual
assert manual.count('SNew(SCompassLeafGutter,PaperShade,Muted,Paper,HighContrast).Visibility(EVisibility::HitTestInvisible)')==2
assert 'Brush->Observe(Button.ToSharedRef())' in manual and 'Button->HasKeyboardFocus()' in manual
assert 'TWeakPtr<SButton> Owner' in manual
assert 'FLinearColor::Black:Tone(244,227,188)' in manual
assert 'OnClicked_Lambda([Call=MoveTemp(Callback)]{if(Call)Call();return FReply::Handled();})' in manual
assert 'AnimateOpening=!PaperOpened&&!ReduceMotion' in manual
def lum(rgb):
    s=[v/255 for v in rgb]
    return sum(w*(v/12.92 if v<=.04045 else ((v+.055)/1.055)**2.4) for v,w in zip(s,(.2126,.7152,.0722)))
def contrast(a,b):
    lo,hi=sorted((lum(a),lum(b)))
    return (hi+.05)/(lo+.05)
for fg in ((42,37,28),(92,73,49),(24,63,53)):
    for bg in ((244,227,188),(225,199,153)):
        assert contrast(fg,bg)>=4.5,(fg,bg,contrast(fg,bg))
print("PASS manuscript source gates, staged OFL asset references, nominal palette contrast, stable native control ownership; Unreal visual/input NOT RUN")
