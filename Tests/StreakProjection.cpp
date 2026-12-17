// Compare the live response with two fixed limits and the independent
// reference calculation used before the matched forest trial.
#include "../Source/UnwrittenLands/CoastRain.h"
#include <cassert>
#include <cstdio>

struct Response
{
    double Scale,Opacity;
};

// Both dimensions use one scale so the streak preserves slant and aspect.
// width is the maximum half width in cm at this camera-space depth.
// The soft knee starts at the specified fraction of screen width.
Response Streak(double halfQuad,double width,double onsetFraction)
{
    const double start=width*onsetFraction;
    if (halfQuad<=start) return {1.,1.};
    const double excess=halfQuad-start;
    const double room=width-start;
    const double size=start+excess*room/(room+excess);
    const double scale=size/halfQuad;
    return {scale,.65+.35*scale};
}

int main()
{
    for (int trial : {0,1,2})
    for (double angle : {22.5,30.,45.,55.})
    {
        // The third curve lets the lens magnify drops by part of the zoom.
        const double zoom=trial==2 ? std::max(1.,std::sqrt(1./std::tan(angle*std::acos(-1.)/180.))) : 1.;
        const double k=Coast::ShoulderScale(angle)*zoom;
        const double live=Coast::StreakBudget(Coast::ShoulderScale(angle));
        const double onset=(trial==0 ? .0019 : .0026)/.0032;
        double widest=0.,longest=0.,old=0.;
        double original=0.,candidate=0.;
        int affected=0,count=0;
        for (int i=0;i<=100;++i)
        {
            const double size=.44+.68*i/100.;
            const double speed=500.+410.*i/100.;
            double last=0.;
            for (int distance=65;distance<=1280;++distance)
            {
                auto q=Streak(size,distance*k,onset);
                if (trial==2)
                {
                    const auto rendered=Coast::ProjectStreak(size,distance*live);
                    assert(std::abs(q.Scale-rendered.Scale)<1.e-12);
                    assert(std::abs(q.Opacity-rendered.Opacity)<1.e-12);
                }
                assert(q.Scale>=last && q.Scale<=1.);
                assert(q.Opacity>=.65 && q.Opacity<=1. && q.Opacity>=q.Scale);
                assert(q.Scale*size<=distance*k+1.e-12);
                if (size<=distance*k*onset) assert(q.Scale==1. && q.Opacity==1.);
                last=q.Scale;
                // Small axial cone through the forward-biased rain volume.
                // Number of drops scales as depth squared, cancelling the
                // inverse square projection of each quad. Ignore overlap,
                // oblique wind and occlusion. This is a sensitivity check.
                const double r=(distance-200.)/1080.;
                const double fade=Coast::Ramp(65.,235.,distance)*(1.-Coast::Ramp(.54,1.,r*r));
                const double area=size*speed*fade*(.38+.55*Coast::Ramp(250.,850.,distance));
                original+=area;
                candidate+=area*q.Scale*q.Scale*q.Opacity;
                // Include drops that have completed the existing near fade.
                if (distance<235) continue;
                const double px=1628./(distance*std::tan(angle*std::acos(-1.)/180.));
                widest=std::max(widest,px*size*q.Scale);
                longest=std::max(longest,px*speed*.011*q.Scale);
                old=std::max(old,px*speed*.011);
                affected+=q.Scale<1.;
                ++count;
            }
        }
        assert(candidate>0. && candidate<=original);
        if (trial==2)
        {
            // Protect density in the projection model, including at
            // inspection zoom, while reducing the largest foreground mark.
            assert(candidate>=.90*original && longest<old);
            if (angle<=45.) assert(longest<.71*old);
            if (angle>=45.) assert(candidate>=.96*original);
        }
        printf("knee %.2f%% FOV %.0f axial area %.1f%%, fully faded-in grid %d/%d affected, max %.2f px wide, %.2f -> %.2f px long (vertical only)\n",
               .32*zoom*onset,2.*angle,100.*candidate/original,affected,count,widest,old,longest);
    }
}
