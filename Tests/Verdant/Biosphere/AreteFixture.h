#pragma once
// Requires the Terra survey and BankMesh fixture in the including test.
// Private Terra study only. Explicit survey rights and an empty external
// collection in this fixture cannot grant admission to a live island.
using Trial=T::CorriesFloor<Vec>;
auto Stage(V::World& w)
{
    assert(!w.TrialFloor && V::Aretes::Matches(w.Field,8,w.Producer,w.Digest));
    TerrainCheck::River fit(w);
    T::CorriesJob<Vec> job;
    job.Input={{{9,8,7,6},w.Field.Seed,w.Digest,w.Producer,T::AreteRevision,1,1,1,0,888,8,.9918332990},3,4,0};
    job.Selected=job.Input.Base;
    job.Selected.Layout=0x0b17c1a0u;
    job.Rights={{true,true,true},true,true,true};
    job.Boxes.emplace();
    job.Tiles=T::Stock::TorTiles(w);
    assert(job.Tiles.size()==64 && job.Capture(w,fit.Course,fit.Budget));
    fit.Stock(w);
    const Mesh mesh(w,fit);
    assert(job.Stage(w,fit.Course,mesh.Faces,mesh.P));
    assert(job.Ready->Stats().Cells==5817 && job.Ready->Stats().Shape==0xf63f6d30u);
    w.TrialFloor=job.Ready;
    return job.Ready;
}
