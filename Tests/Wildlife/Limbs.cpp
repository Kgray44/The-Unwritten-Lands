#include "../../Source/UnwrittenLands/Wildlife/WildLimbs.h"
#include <cassert>
#include <cstdio>
#include <limits>

int main()
{
    using namespace Wilds;
    int solved=0;
    for (const auto type:{Rabbit,Squirrel,Raccoon,Deer,Horse})
    {
        const auto frame=Skeleton(type);
        const auto length=Catalogue[type].Length;
        Body body{Member(1335,type)};
        Surroundings inputs;
        std::array<Support,4> supports;
        for (int i=0;i<4;++i)
        {
            const double rise=.5*length*((i<2?.13:-.13)*frame.StanceLength+(i%2?.08:-.08)*frame.Track);
            supports[i]={true,true,3.+rise,0.};
        }
        for (int k=0;k<80;++k)
        {
            inputs.Noise=k<20?1.:0.;
            inputs.Range=1.;
            assert(Advance(body,type,inputs,.05,supports,{true,true,3.,0.}));
            std::array<Articulation,4> stance;
            if (!Stance(body,type,{},stance))
            {
                std::printf("Unreachable stance for %s step %d\n",Catalogue[type].Name,k);
                return 1;
            }
            for (int i=0;i<4;++i)
            {
                const auto& pose=stance[i];
                const auto limb=Bones(type,i>=2);
                assert(std::abs((pose.Middle-pose.Root).Length()-limb.Upper)<1.e-10);
                assert(std::abs((pose.Ankle-pose.Middle).Length()-limb.Lower)<1.e-10);
                assert(std::abs((pose.Ankle-pose.Toe).Length()-limb.Distal)<1.e-10);
                assert(pose.Toe.Z==body.Feet[i] && pose.Toe.Z>=supports[i].Ground);
                const auto down=pose.Ankle-pose.Root, bend=pose.Middle-pose.Root;
                assert((down.X*bend.Z-down.Z*bend.X>0.)==(i>=2));
                ++solved;
            }
            auto old=stance[0].Toe.Z;
            body.Feet[0]+=.001;
            assert(!Stance(body,type,{0.,0.,0.,15.},stance));
            assert(stance[0].Toe.Z==old);
            assert(!Stance(body,type,{std::numeric_limits<double>::quiet_NaN()},stance));
            body.Feet[0]=old;
        }
    }
    std::printf("PASS %d planted limbs, five species, signed elbow and stifle, slopes, no stretch and atomic refusal\n",solved);
}
