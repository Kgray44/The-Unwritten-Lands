#include "../Source/UnwrittenLands/CoastRoots.h"
#include <cassert>
#include <cstdio>

namespace
{
struct Point
{
    double X,Y,Z;
    Point operator+(Point B) const { return {X+B.X,Y+B.Y,Z+B.Z}; }
    Point operator*(double S) const { return {S*X,S*Y,S*Z}; }
};
}

int main()
{
    using Coast::MarramSeat;
    const Point Base{0.,0.,-6.},X{1.,0.,0.},Y{0.,1.,0.};
    const auto Ridge=[](double U,double V){return -.4*std::abs(U+V);};
    // The centre is seated, but the far end projects beyond the other face.
    const double Rise=MarramSeat(Base,X,Y,400.,Ridge);
    assert(std::abs(Rise-(104.*.4-5.5))<1.e-9);
    assert(MarramSeat(Base+Point{0.,0.,-Rise},X,Y,400.,Ridge)<1.e-9);
    const auto Plane=[](double U,double V){return .25*U-.5*V;};
    assert(MarramSeat(Base,Point{1.,0.,.25},Point{0.,1.,-.5},25.,Plane)==0.);
    // A narrow diagonal depression cuts the footprint between its corners.
    const auto Valley=[](double U,double V){return std::abs(U+V)-15.;};
    assert(std::abs(MarramSeat(Base,X,Y,400.,Valley)-9.5)<1.e-9);
    // An interior low node of the refined creek lattice. Rotate and squeeze
    // the footprint as for a tuft that has already been fitted to a stone.
    const auto Pit=[](double U,double V)
    {
        U+=25.;
        return std::max({std::abs(U),std::abs(V),std::abs(U+V)})-20.;
    };
    const Point Narrow{0.,.14,0.},Long{-.73,0.,0.};
    assert(std::abs(MarramSeat(Base,Narrow,Long,25.,Pit)-14.5)<1.e-9);
    assert(MarramSeat(Base,Narrow,Long*.1,25.,Pit)==0.);
    std::puts("PASS rigid root support on grade, crest, diagonal and creek lattice");
}
