from pathlib import Path
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands'
w=(R/'WildwoodStudio/StudioWorld.cpp').read_text()
s=w[w.index('void ChallengeRegisteredLowerWood'):w.index('void AIsland::AdvanceStudio')]
for k in ('FApp::IsUnattended()', 'HanamiPreview02CanopyPassage()', 'HanamiPreview02GroupedScope()', 'Run.KnownWoodChallengeComplete', 'Run.NextKnownWoodChallenge=Now+1.', 'Skin->GetInstanceTransform(I.SkinId,Pose,true)', 'Mesh->GetOutermost()->GetName()!=Source', 'I.InitialHeelWorld)>.20', '!Test.Hit||Test.StartsInside', 'diagnostic_ray_not_camera=1', 'actual_camera_clamp=0'):
 assert k in s,k
assert 'ChallengeRegisteredLowerWood(*this,Run,Focus,Now);' in w
assert 'if(!Hit||StartsInside)return false;' in w
assert 'SafeCm=FMath::Max(0.,SafeCm*First-1.);' in w
assert 'SetViewTarget' not in s and 'SetActorLocation' not in s
print('PASS registered lower wood challenge independent of optics; live collision unchanged')
