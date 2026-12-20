// Visual fixture only. Existing pool rows with opposite surface and
// bulk motion, no synthetic gravity or independent water query.
#include "../../Source/UnwrittenLands/Driftwood/PoolFilm.h"
#include <cassert>
#include <cstdio>

namespace F=Driftwood::Falls;
using Film=F::PoolStroke;
using F::P;

int main()
{
    const F::Key key{1,2,3,4,0};
    const F::Site site{key,5,6,8,12,{},{300.,0.,0.},{700.,0.,0.},{1400.,0.,0.},200.,200.};
    F::Feed flow{key,0.,.7,1.,{{0.,-150.,490.5},{0.,150.,490.5}},
                 {{300.,-150.,0.},{300.,150.,0.}},{300.,0.,0.},{300.,0.,-981.},true,true,true};
    struct Contact {bool Valid,IsCreek; P ParticleVelocity,Normal; double SurfaceZ;};
    const Contact pool{true,true,{50.,0.,0.},{0.,0.,1.},0.};
    F::Sheet sheet;
    int frames=0;
    for (int hz:{15,24,30,60,120})
    {
        Film streams[3];
        Film::Row drawn[3];
        for (int frame=0;frame<=3*hz;++frame)
        {
            const double time=double(frame)/hz;
            flow.Seconds=time;
            assert(F::build(site,key,time,flow,pool,sheet));
            for (int j=0;j<3;++j)
            {
                Film::Water wet;
                wet.Id=key;
                wet.Seconds=time;
                for (int i=0;i<F::Columns;++i)
                {
                    const auto& toe=sheet.Vertices[F::Down*F::Columns+i];
                    wet.Cells[i]={toe.PositionCm+P{40.*j,0.,0.},j ? .6:.18,
                                  P{i<4 ? -.45:.75,0.,0.},P{j ? .5:3.,0.,0.},true};
                }
                if (j==1)
                {
                    wet.Cells[1].LinkedWet=false;
                    wet.Cells[2].SurfaceMps.reset();
                    wet.Cells[3].MeanMps.reset();
                }
                assert(streams[j].paint(key,time,flow,sheet,wet,j ? &drawn[j-1]:nullptr,drawn[j]));
                // A second optical pass must neither integrate twice nor wipe the seam.
                if (j==1)
                {
                    assert(drawn[j].Cells[6].Valid);
                    wet.Cells[6].LinkedWet=false;
                }
                const auto offset=drawn[j].Cells[4].Film.OffsetM[0].X;
                assert(streams[j].paint(key,time,flow,sheet,wet,j ? &drawn[j-1]:nullptr,drawn[j]));
                const auto& cells=drawn[j].Cells;
                assert(cells[4].Film.OffsetM[0].X==offset);
                assert(cells[0].Valid && cells[4].Valid);
                for (int band=0;band<2;++band)
                {
                    const auto lo=cells[0].Film.OffsetM[band].X;
                    const auto hi=cells[4].Film.OffsetM[band].X;
                    assert(lo>=0. && hi<=0. && lo<=.361 && hi>=-.601);
                }
                if (!j) assert(cells[4].Film.Foam==sheet.Vertices[F::Down*F::Columns+4].Foam);
                else
                {
                    assert(!cells[1].Valid && !cells[2].Valid);
                    assert(!cells[6].Valid);
                    assert(cells[0].Film.Foam==0.);
                    const double age=time-.4*j/.75;
                    if (age<0.) assert(cells[4].Film.Foam==0.);
                    if (age>.20) assert(cells[4].Film.Foam>0. && cells[4].Film.Foam<1.);
                    assert(cells[4].Film.JumpCandidate==(j==1));
                    if (j==1) assert(!cells[3].Film.Froude && cells[3].Valid);
                }
                if (frame==1 && j==0)
                    assert(std::abs(cells[4].Film.OffsetM[0].X+.75/hz)<1.e-9);
            }
            ++frames;
        }
        // A crest at the toe should peak 80 cm / .75 m/s later.
        Film::Trail first,second;
        double best=0.,peak=-1.;
        for (int frame=0;frame<4*hz;++frame)
        {
            const double t=double(frame)/hz;
            const double light=std::exp(-48.*(t-1.)*(t-1.));
            const double one=first.receive(t,1./hz,.75,.4,light);
            const double two=second.receive(t,1./hz,.75,.4,one);
            if (two>best) { best=two;peak=t; }
        }
        assert(best>.28 && std::abs(peak-1.-.8/.75)<.09);
        Film::Water stale;
        stale.Id=key;
        stale.Seconds=flow.Seconds;
        flow.Seconds+=.01;
        assert(!streams[0].paint(key,flow.Seconds,flow,sheet,stale,nullptr,drawn[0]));
        assert(!drawn[0].Cells[0].Valid);
    }
    std::printf("Signed pool transport, seams, broken strips, unknown means and stale frames: %d frames.\n",frames);
}
