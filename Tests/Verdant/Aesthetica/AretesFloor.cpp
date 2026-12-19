// Companion to LitterField.cpp for VERDANT_ARETES_SURVEY. Compile both
// with WITH_EDITOR=1 and UE_BUILD_DEVELOPMENT=1. Borrow Terra's real
// triangle and river fixtures without running their independent suite.
#if defined(VERDANT_ARETES_SURVEY)
#if !(WITH_EDITOR && UE_BUILD_DEVELOPMENT)
#error The offline Aretes replay requires the development floor interface
#endif
#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable:4716)
#endif
#define main TerraTestEntry
#include <Terrain.cpp>
#undef main
#if defined(_MSC_VER)
#pragma warning(pop)
#endif
#include <Verdant/Terra/CorriesFloor.h>

void FitAretes(V::World& w)
{
    assert(!w.TrialFloor && V::Aretes::Matches(w.Field,8,w.Producer,w.Digest));
    T::CorriesJob<Vec> job;
    job.Input={{{9,8,7,6},w.Field.Seed,w.Digest,w.Producer,T::AreteRevision,
        1,1,1,0,888,8,.9918332990},3,4,0};
    job.Rights={{true,true,true},true,true,true};
    job.Selected=job.Input.Base;
    job.Selected.Layout=0x0b17c1a0u;
    job.Tiles=S::TorTiles(w);
    assert(job.Tiles.size()==64);
    job.Boxes.emplace();
    TerrainCheck::River fit(w);
    assert(job.Capture(w,fit.Course,fit.Budget));
    fit.Stock(w);
    const Mesh mesh(w,fit);
    assert(job.Stage(w,fit.Course,mesh.Faces,mesh.P));
    w.TrialFloor=job.Ready;
}
#endif
