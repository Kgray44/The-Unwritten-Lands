// Independent numerical sensitivity experiment. No engine code or scene.
// A centre ray reaches a cylinder and its axis-aligned bounding box at
// the same parameter. Ask how far *outside* the cylinder we can be while
// evaluating the expanded equation as a non-positive number.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>

int main()
{
    int trials=0,axial=0,oblique=0;
    double smallest=1.e6;
    for (int i=35;i<=170;++i)
    for (int j=83;j<=117;++j)
    {
        const double scale=.01*i;
        const double r=double(float(16.*scale));
        const double z=double(float(118.5*scale*(.78+.44*(j-83)/34.)));
        const double x=std::nextafter(r,std::numeric_limits<double>::infinity());
        const double along2=z*z;
        for (int arm=0;arm<3;++arm)
        {
            const double k=arm==0 ? 0. : arm==1 ? .75*.01*j : .75/(.01*j);
            const double y=r*k;
            const double direct=x*x+y*y;
            const double expanded=(direct+along2)-along2;
            assert(direct>r*r);
            if (!arm)
            {
                ++trials;
                if (expanded<=r*r) ++axial;
            }
            else
            {
                if (expanded<=r*r) ++oblique;
                smallest=std::min(smallest,std::hypot(r,y)-r);
            }
        }
    }
    std::printf("Single ulp beyond box, conflicting signs: axial %d/%d, oblique %d/%d, minimum oblique gap %.3f cm\n",
                axial,trials,oblique,trials*2,smallest);
    assert(axial>0 && !oblique && smallest>.9);
}
