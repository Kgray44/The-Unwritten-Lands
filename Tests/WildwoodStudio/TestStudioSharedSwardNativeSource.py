from pathlib import Path
root=Path(__file__).resolve().parents[2]
src=root/'Source/UnwrittenLands/WildwoodStudio'
owner=(src/'StudioSharedSwardNative.cpp').read_text()
world=(src/'StudioWorld.cpp').read_text()
guard=(src/'StudioHanamiPreview02Native.cpp').read_text()
author=(root/'Tools/AuthorStudioBermudaSharedSward.py').read_text()
assert 'shared_sward_fixture_only' in guard and '!HasRichVisual||!bFixtureProfile' in guard
assert all('SharedSward.'+key in world for key in ('Remember','Forget','Begin','Advance','End'))
assert 'FRHIGPUTextureReadback' in owner and 'Read->Copy.IsReady()' in owner
assert 'G::VerifyRow' in owner and 'LineTraceComponent' in owner and 'G::Commit' in owner
assert 'UHierarchicalInstancedStaticMeshComponent' in owner and 'SetNumCustomDataFloats(2)' in owner
assert 'BuildFromMeshDescriptions' not in owner and 'SetCollisionEnabled(ECollisionEnabled::NoCollision)' in owner
assert 'PF_A32B32G32R32F' in owner and 'Group->SetCustomDataValue' in owner
assert 'native_vertex_sample=NOT_RUN optical=0' in owner
assert 'MP_OPACITY_MASK' in author and 'original alpha exact' not in author and 'actual source alpha exact' in author
assert 'actual VS readback to opacity' in author and 'original unchanged' not in author
assert 'FString' in (src/'StudioSharedSwardSources.h').read_text() or 'MaterialSHA1=TEXT("")' in (src/'StudioSharedSwardSources.h').read_text()
print('PASS source-only explicit private scope, native RHI/instance/row and author graph gates; no native proof')
