"""Source-only proof of diagnostic gate and actual production paint hooks."""
from pathlib import Path
root=Path(__file__).resolve().parents[2]/"Source"/"UnwrittenLands"/"UI"
read=lambda p:(root/p).read_text(encoding="utf8")
route=read("WayfinderCompassReview.cpp")
manual=read("CompassManual.cpp")
evidence=read("CompassMotionEvidence.h")
assert route.index('FPaths::IsUnderDirectory')<route.index('const bool MotionRoute')
assert 'FParse::Param(Args,TEXT("CompassMotionReview"))' in route
assert 'MotionRoute&&ReviewIndex==1&&Compass::MotionReview::Session().Service()' in route
assert 'MotionRoute&&Compass::MotionReview::Session().Before()' in route
assert 'if(MotionRoute)Compass::MotionReview::Session().BeginOpening();' in route
assert 'if(!Go(TEXT("Settings")))' in route
assert 'if(MotionRoute)Compass::MotionReview::Session().Early();' in route
assert 'Shot(TEXT("CompassSimple"))' in route
assert 'ReviewAt=Now+.85;' in route
assert 'if(auto& Review=Compass::MotionReview::Session();Review.IsObserving())' in manual
assert 'Review.PaperPaint(this,Elapsed,PaintedRoll,Suppressed,V.X' in manual
assert 'Group==TEXT("Compass")' in manual and 'EmblemPaint(Progress)' in manual
assert '#if WITH_EDITOR && UE_BUILD_DEVELOPMENT' in evidence
assert 'FScreenshotRequest::RequestScreenshot(Path,true,false)' in evidence
assert 'OnScreenshotRequestProcessed().AddLambda' in evidence
assert 'OnScreenshotRequestProcessed().Remove(Processed)' in evidence
assert 'RequestPaperSerial=Paper.Serial' in evidence
assert 'Paper.Serial>RequestPaperSerial' in evidence and 'Ink.Serial>RequestInkSerial' in evidence
assert 'Elapsed>=.24' in evidence and 'real_window_missed' in evidence
assert 'FScreenshotRequest::Reset' not in evidence and 'WriteFile' not in evidence
assert 'FPlatformTime::Seconds()' in evidence
assert '.28' in manual and '.18' in manual
print("PASS actual native motion receipt source gates; private optional route only; native rendering NOT RUN")
