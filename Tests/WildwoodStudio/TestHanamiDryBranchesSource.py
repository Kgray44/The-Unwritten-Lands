from pathlib import Path
root=Path(__file__).resolve().parents[2]
src=root/'Source/UnwrittenLands/WildwoodStudio'
if not src.exists():src=Path(__file__).parent
a=(src/'ForestArt.h').read_text(encoding='utf8')
n=(src/'ForestArtNative.cpp').read_text(encoding='utf8')
w=(src/'StudioWorld.cpp').read_text(encoding='utf8')
t=(src/'StudioHanamiPreview02Native.cpp').read_text(encoding='utf8')
assert 'TEXT("StudioHanamiPreview02DryBranches")' in t.split('const TArray<FString> FixtureOnly=',1)[1].split(';',1)[0]
assert 'dry_branches_disposable_rich_fixture_only' in t and 'DryBranches&&(!DisposableFailFast||!RichMapComposite||!SameDLL' in t
p=a.split('if(mapped&&denseGround&&ecology&&metrics&&metrics->HanamiDryBranches',1)[1]
assert '&&!metrics->GroundArtTrial&&!farOnly' in p
assert a.index('AppendLushGuild(plan,seed,sample,clear,*metrics,crowns,midstory);')<a.index('metrics->HanamiDryBranches&&!metrics->GroundArtTrial')
assert 'BranchVariantIndex=Unit(Branchk^4ull)<.33?1u:2u' in p and 'BranchEmbed>.065' in p and 'BranchCap=4' in p
assert 'Contact::None' in p and '>.022' in p
assert 'BranchOrdinary>=TileBudget' in p and 'PhysicalConflict(BranchPick.Item,BranchPrior)' in p
assert 'Measured.GroundArtTrial=GroundArtRequested();Measured.HanamiDryBranches=DryBranchesScope()' in n
assert 'GroundArtSourceRequested(Role K){return GroundArtRequested()||(K==Role::GroundBranch&&DryBranchesScope());}' in n
assert 'GroundArtTrial::ReceiptSHA1' in n and 'GroundArtTrial::SealCount<26' in n
assert 'if(P.Kind==Role::GroundBranch&&DryBranchesScope())' in n and 'actual_rays=4' in n and 'BranchErrorCm>2.2' in n
assert 'Batch->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Batch->CanEverAffectNavigation()||Batch->GetGenerateOverlapEvents()||Batch->bEvaluateWorldPositionOffset' in n
assert 'Run.Crowns.HanamiDryBranches&&P.Kind==Role::GroundBranch' in w and 'MediumShrubRouteClear({P.X,P.Y},P.HeelRadiusM' in w
assert 'STUDIO_HANAMI_DRY_BRANCH_TILE' in w and 'STUDIO_GROUND_ACCENT_POSITION' in n
print('PASS source-only additive low dry branch scope, canonical stock retained, native source receipts/actual corner and center support unchanged; larger branch A held')
