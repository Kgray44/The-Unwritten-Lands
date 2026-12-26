from pathlib import Path
root=Path(__file__).resolve().parents[2]
owner=(root/'Source/UnwrittenLands/WildwoodStudio/StudioSharedSwardNative.cpp').read_text()
begin=owner.split('bool FStudioSharedSward::Begin(',1)[1].split('void FStudioSharedSward::Remember(',1)[0]
assert 'if(!Authority||!Rich||!ActualBroad||!Unattended||!Owner.GetWorld())' in begin
assert 'if(!Composite&&!FPaths::GetCleanFilename(Dir).Contains(TEXT("-SharedSward-")))' in begin
assert 'BermudaMediumSwardApproved::SealCount!=10' in begin
for gate in ('profile_receipt_sha1','material_sha1','original_medium_seal','private_medium_source_data','material_native_properties','atlas_parameter','source_mesh_native_properties','source_mesh_decode','source_mesh_exact_ordinal_triangle_owner'):
    assert 'Reject(TEXT("'+gate+'"))' in begin
assert 'if(WasCompiling)' in begin and 'FStaticMeshCompilingManager::Get().FinishCompilation(Pending)' in begin
assert begin.index('FinishCompilation(Pending)') < begin.index('if(Mesh->GetPathName()!=Path||Compiling||!CPU||!Render')
assert 'if(!Decode(*Mesh,Next->Data.Part[V],Next->Source[V]))' in begin
assert 'if(!G::ExactSource(Next->Source[V],V))' in begin
assert 'WPO<41.f' in begin and 'FMath::IsNearlyEqual(Clip,.333f,.00001f)' in begin
print('PASS fail-closed source admission diagnostics; exact prior mesh completion before actual decode; no native claim')
