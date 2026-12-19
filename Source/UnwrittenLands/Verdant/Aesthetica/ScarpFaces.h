#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <initializer_list>

namespace Verdant::Aesthetica::Scarps
{
// Presentation only. Retain the original transform at its accepted slot.
// A batch can partition once on submission, never during placement.
enum class Face : std::uint8_t { Stock, Spall, SlipBed, Splinters };

namespace Detail
{
struct Point { double X,Y; };
struct Region
{
    // Clipping a convex quadrilateral by three half-planes leaves <=7 vertices.
    std::array<Point,8> P{};
    int Count=0;
    void Clip(double A,double B,double C)
    {
        if (!Count) return;
        Region Next;
        Point From=P[Count-1];
        double D=A*From.X+B*From.Y+C;
        for (int K=0;K<Count;++K)
        {
            const auto To=P[K];
            const double E=A*To.X+B*To.Y+C;
            if ((D>0. && E<0.) || (D<0. && E>0.))
            {
                const double T=D/(D-E);
                Next.P[Next.Count++]={From.X+T*(To.X-From.X),From.Y+T*(To.Y-From.Y)};
            }
            if (E>=0.) Next.P[Next.Count++]=To;
            From=To;
            D=E;
        }
        *this=Next;
    }
};
}

// Random even anchors, with a different rock at the intervening odd cell.
// Adjacent cells start with different variants. Clearance can later require
// a paired seam or stock. No culling or acceptance order enters the hash.
inline Face Shape(std::uint32_t Seed,int I,int J)
{
    auto Axis=[](std::uint32_t Salt,int K)
    {
        auto Pick=[Salt](std::uint32_t X)
        {
            X=Salt^(X*0x9e3779b9u);
            X=(X^(X>>16))*0x7feb352du;
            X=(X^(X>>15))*0x846ca68bu;
            return (X^(X>>16))%3u;
        };
        const auto X=std::uint32_t(K);
        if (!(X&1u)) return Pick(X);
        const auto Left=Pick(X-1u),Right=Pick(X+1u);
        if (Left!=Right) return 3u-Left-Right;
        return (Left+1u+(Pick(X)&1u))%3u;
    };
    return Face(1u+(Axis(Seed^0x76613478u,I)+Axis(Seed^0x76613479u,J))%3u);
}

// Call only AFTER stock acceptance. U,V,Z and Ground are final island-local
// metres. Core must confirm the entire support has the canonical 4 m split.
// Suppress presentation on missing data, channel refinements and overlays.
template<class Parting,class Floor>
inline Face Select(std::uint32_t Seed,int I,int J,double U,double V,double Z,
                   const Parting& B,bool CanonicalDryBed,const Floor& Ground)
{
    const double A=B.RiseX,D=B.RiseY;
    const double Grade=std::sqrt(A*A+D*D);
    if (!CanonicalDryBed || !(std::abs(U)<508. && std::abs(V)<508. && Z>2. && Z<512. &&
        Grade>.71 && Grade<5.5 && B.Width>=.72 && B.Width<=1.36 &&
        B.Height>=.71 && B.Height<=1.29)) return Face::Stock;

    // Bound every transformed shard in both LODs, including the sunk back.
    // Local X is along contour, Y upslope. The vertical component of the
    // support normal is Inv. Include the horizontal shift from the normal.
    const double Inv=1./std::sqrt(1.+Grade*Grade);
    const double Along=1.121*B.Width;
    const double Low=(-.771*B.Height-.068*Grade)*Inv;
    const double Across=(.771*B.Height+.148*Grade)*Inv;
    const double RX=(std::abs(D)*Along+std::abs(A)*Across)/Grade;
    const double RY=(std::abs(A)*Along+std::abs(D)*Across)/Grade;
    const int X0=int(std::floor((U-RX)*.25)),X1=int(std::floor((U+RX)*.25));
    const int Y0=int(std::floor((V-RY)*.25)),Y1=int(std::floor((V+RY)*.25));
    for (int Y=Y0;Y<=Y1;++Y) for (int X=X0;X<=X1;++X)
    {
        const double Xp=X*4.,Yp=Y*4.;
        auto Corner=[&](double Xc,double Yc)
        {
            return Detail::Point{U-Xp+(D*Xc+A*Yc)/Grade,V-Yp+(-A*Xc+D*Yc)/Grade};
        };
        const double H00=Ground(Xp,Yp),H10=Ground(Xp+4.,Yp);
        const double H01=Ground(Xp,Yp+4.),H11=Ground(Xp+4.,Yp+4.);
        for (double H:{H00,H10,H01,H11}) if (!(H>-80. && H<512.)) return Face::Stock;
        for (int Side=0;Side<2;++Side)
        {
            auto Bounds=[&](double Extent,double Bottom,double Top)
            {
                Detail::Region Poly;
                Poly.P={Corner(-Extent,Bottom),Corner(Extent,Bottom),
                        Corner(Extent,Top),Corner(-Extent,Top)};
                Poly.Count=4;
                const double Sign=Side ? -1. : 1.;
                Poly.Clip(Sign,0.,Side ? 4. : 0.);
                Poly.Clip(0.,Sign,Side ? 4. : 0.);
                Poly.Clip(-Sign,-Sign,4.*Sign);
                return Poly;
            };
            const auto Region=Bounds(Along,Low,Across);
            if (!Region.Count) continue;
            const double Dx=.25*(Side ? H11-H01 : H10-H00);
            const double Dy=.25*(Side ? H11-H10 : H01-H00);
            const double H=Side ? H11-4.*(Dx+Dy) : H00;
            const double Scale=1./std::sqrt(1.+Dx*Dx+Dy*Dy);
            // Signed gaps are affine inside one terrain triangle. Bound
            // bottom, shared rim and highest chipped crown at every corner.
            const auto Gap=[&](Detail::Point Pt)
            {
                return (Z+A*(Xp+Pt.X-U)+D*(Yp+Pt.Y-V)-H-Dx*Pt.X-Dy*Pt.Y)*Scale;
            };
            const double Kz=Scale/Inv;
            bool CheckCrown=false;
            for (int K=0;K<Region.Count;++K)
            {
                const double G=Gap(Region.P[K]);
                if (!(G-.111*Kz<-.0605 && G+.0222*Kz<.1017)) return Face::Stock;
                CheckCrown=CheckCrown || G+.0222*Kz<=.0005 || G+.068*Kz>=.1017;
            }
            if (CheckCrown)
            {
                // A corner only occupied by the buried skirt need not clear
                // the floor at the crown. Restrict to its own smaller prism.
                const auto Cap=Bounds(1.024*B.Width,(-.692*B.Height-.068*Grade)*Inv,
                                      (.677*B.Height-.022*Grade)*Inv);
                for (int K=0;K<Cap.Count;++K)
                {
                    const double G=Gap(Cap.P[K]);
                    if (!(G+.0222*Kz>.0005 && G+.068*Kz<.1017)) return Face::Stock;
                }
            }
        }
    }
    return Shape(Seed,I,J);
}

// Temporary metadata beside the intact accepted list, never behind a cull.
// Reserve once with the placement job. No per-frame selection or allocation.
template<int Limit=1200>
class Display
{
    struct V3
    {
        double X,Y,Z;
        double Dot(V3 Other) const { return X*Other.X+Y*Other.Y+Z*Other.Z; }
        double Project(V3 Other) const { return std::abs(Dot(Other)); }
    };
    struct Site
    {
        V3 Position;
        double A,D,W,H;
        int Next;
        Face Choice;
        int Partner=-1;
    };
    struct Box
    {
        V3 Along,Across,Up;
        double X,Y;
        explicit Box(const Site& S)
        {
            const double G=std::sqrt(S.A*S.A+S.D*S.D),Inv=1./std::sqrt(1.+G*G);
            Along={S.D/G,-S.A/G,0.};
            Across={S.A*Inv/G,S.D*Inv/G,G*Inv};
            Up={-S.A*Inv,-S.D*Inv,Inv};
            X=1.183*S.W;
            Y=.878*S.H;
        }
        double Radius(V3 Axis) const
        {
            // Includes the stock LOD union and every alternative after sink.
            return X*Axis.Project(Along)+Y*Axis.Project(Across)+.217*Axis.Project(Up);
        }
    };
    static bool Separate(const Site& P,const Site& Q)
    {
        const V3 Delta{P.Position.X-Q.Position.X,P.Position.Y-Q.Position.Y,P.Position.Z-Q.Position.Z};
        // All authored vertices within 1.761 m of the unsunk pivot at max scale.
        if (Delta.Dot(Delta)>3.53*3.53) return true;
        const Box L(P),R(Q);
        for (V3 Axis:{L.Along,L.Across,L.Up,R.Along,R.Across,R.Up})
            if (Axis.Project(Delta)>L.Radius(Axis)+R.Radius(Axis)+.002) return true;
        return false;
    }
    // For an isolated pair, try opposing edges of a single oblique joint.
    // In local metres t=y-.65*x is >=-.405 on Splinters, <=.670 on SlipBed.
    // Project both solids onto P's transformed t axis. Bound Q's differing
    // slope, width, height and normal offset rather than assuming parallelism.
    static bool Joint(const Site& P,const Site& Q)
    {
        const Box L(P),R(Q);
        const V3 Axis{L.Across.X/P.H-.65*L.Along.X/P.W,
                      L.Across.Y/P.H-.65*L.Along.Y/P.W,L.Across.Z/P.H};
        const double V=Axis.Dot(R.Across)*Q.H;
        if (V<=0.) return false;
        const double U=Axis.Dot(R.Along)*Q.W;
        const double Extent=1.121*std::abs(U+.65*V)+.670*V+.148*Axis.Project(R.Up);
        return Axis.Dot(P.Position)-Axis.Dot(Q.Position)>.405+Extent+.005;
    }
    Face Resolve(int K) const
    {
        const auto& P=Items[K];
        if (P.Partner==-1) return P.Choice;
        if (P.Partner<0 || P.Choice==Face::Stock) return Face::Stock;
        const auto& Q=Items[P.Partner];
        if (Q.Partner!=K || Q.Choice==Face::Stock) return Face::Stock;
        const bool Above=Joint(P,Q),Below=Joint(Q,P);
        if (Above==Below) return Face::Stock;
        return Above ? Face::Splinters : Face::SlipBed;
    }
    std::array<Site,Limit> Items{};
    std::array<int,256> Columns{}; // 4 m strips, one-based links
    int Count=0;
    bool Valid=true;
public:
    template<class Parting>
    void Record(int Slot,double U,double V,double Z,const Parting& B,Face Choice)
    {
        const double G2=B.RiseX*B.RiseX+B.RiseY*B.RiseY;
        if (!Valid || Slot!=Count || Count>=Limit || Choice>Face::Splinters ||
            !(std::abs(U)<512. && std::abs(V)<512. && Z>2. && Z<512. &&
              G2>.5 && G2<31. && B.Width>=.72 && B.Width<=1.36 &&
              B.Height>=.71 && B.Height<=1.29))
        {
            Valid=false;
            return;
        }
        const int C=int(std::floor(U*.25))+128;
        Site P{{U,V,Z},B.RiseX,B.RiseY,B.Width,B.Height,Columns[C],Choice};
        // Compare against all earlier neighbours including stock. Use the
        // same envelope after fallback so traversal order cannot affect it.
        for (int K=std::max(0,C-1);K<=std::min(255,C+1);++K)
        for (int N=Columns[K];N;N=Items[N-1].Next)
        {
            auto& Q=Items[N-1];
            if (!Separate(P,Q))
            {
                P.Partner=P.Partner==-1 ? N-1 : -2;
                Q.Partner=Q.Partner==-1 ? Slot : -2;
            }
        }
        Items[Count++]=P;
        Columns[C]=Count;
    }

    // Only after the pilot survey. Write to scratch display lists and keep
    // the original submission if any asset, binding or upload is unavailable.
    template<class Emit>
    [[nodiscard]] bool Partition(int Accepted,bool AllMeshesReady,const Emit& Output) const
    {
        if (!Valid || !AllMeshesReady || Accepted!=Count || !Count) return false;
        for (int K=0;K<Count;++K) if (!Output(K,Resolve(K))) return false;
        return true;
    }
};
}
