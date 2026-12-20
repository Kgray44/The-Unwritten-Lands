#include "../../Source/UnwrittenLands/Radiance/LeadHistory.h"
#include "../../Source/UnwrittenLands/Radiance/SubmittedShape.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <memory>
#include <vector>

#define CHECK_LEAD(X) do { if (!(X)) { std::fprintf(stderr, "LeadHistory %d: %s\n", __LINE__, #X); std::exit(1); } } while (false)

namespace
{
struct V
{
    double X, Y, Z;
    V(double A=0, double B=0, double C=0): X(A), Y(B), Z(C) {}
    V operator-(V P) const { return {X-P.X, Y-P.Y, Z-P.Z}; }
    double Size() const { return std::sqrt(X*X + Y*Y + Z*Z); }
};
struct Pose
{
    bool Turn = false;
    bool Valid = true;
    double Translation = 0;
    bool IsValid() const { return Valid; }
    V TransformVector(V P) const { return Turn ? V(-3*P.Y, 2*P.X, 4*P.Z) : P; }
    V TransformPosition(V P) const
    {
        V Q = TransformVector(P);
        Q.X += Translation;
        return Q;
    }
};
struct Array : std::vector<V>
{
    using ElementType = V;
    int Num() const { return static_cast<int>(size()); }
    void SetNum(int N) { resize(N); }
};
using History = Radiance::TLeadHistory<V, Pose, Array>;
struct Trial
{
    History H;
    Array Points;
    Radiance::FLeadSample S{10, 20, 17, 5, false};
    Pose Transform;
    int Uploads = 0;

    Trial() { Points.SetNum(104); }

    void Shape(V Shift)
    {
        for (int I=0; I<104; ++I)
            Points[I] = {I+Shift.X, I*I+Shift.Y, 3*I+Shift.Z};
    }

    // The last vertex can deform separately from the rest of the span.
    bool Send(V Want={}, bool Success=true, V Extra={})
    {
        return H.Submit(S, Points, Transform, [&](const Array& XY, const Array& Z)
        {
            ++Uploads;
            CHECK_LEAD(XY.Num()==104 && Z.Num()==104);
            for (int I=0; I<104; ++I)
            {
                const V D = I==103 ? Extra : V();
                CHECK_LEAD(XY[I].X == Want.X+D.X && XY[I].Y == Want.Y+D.Y);
                CHECK_LEAD(Z[I].X == Want.Z+D.Z && Z[I].Y == 0);
            }
            return Success;
        });
    }
};

void CoordinateSpaceAndFlush()
{
    Trial R;
    R.Shape({1,2,3});
    R.Transform = {true,true,123456};
    CHECK_LEAD(R.Send() && !R.H.NeedsFlush());
    R.S.Frame++;
    R.Transform = {false,true,-300};
    R.Shape({4,7,5});
    R.Points[103].X += 4;
    CHECK_LEAD(R.Send({15,-6,-8},true,{0,-8,0}) && R.H.NeedsFlush());
    // Same-frame replacement is relative to frame 10, not an intermediate upload.
    R.Shape({2,4,2});
    CHECK_LEAD(R.Send({6,-2,4}));
    R.S.Frame++;
    R.Transform = {true,true,98765};
    CHECK_LEAD(!R.Send({},false) && R.H.NeedsFlush());
    CHECK_LEAD(R.Send() && !R.H.NeedsFlush());
    CHECK_LEAD(R.Uploads==5);
    // Rigid translation/rotation alone must never be duplicated in the UVs.
    R.S.Frame++;
    R.Transform = {false,true,-400};
    CHECK_LEAD(R.Send() && !R.H.NeedsFlush());
}

void SubmissionFailure()
{
    Trial R;
    R.Shape({2,3,4});
    CHECK_LEAD(R.Send());
    R.Shape({3,4,5});
    CHECK_LEAD(R.Send()); // no earlier displayed frame exists
    ++R.S.Frame;
    R.Shape({9,9,9});
    CHECK_LEAD(!R.Send({-6,-5,-4},false));
    R.Shape({5,6,7});
    CHECK_LEAD(R.Send({-2,-2,-2}));
    R.Shape({9,9,9});
    CHECK_LEAD(!R.Send({-6,-5,-4},false));
    ++R.S.Frame;
    R.Shape({7,8,9});
    CHECK_LEAD(R.Send({-2,-2,-2}));
    R.H.Reset();
    CHECK_LEAD(R.H.NeedsFlush());
    ++R.S.Frame;
    CHECK_LEAD(R.Send() && !R.H.NeedsFlush());
}

void Discontinuities()
{
    for (int Case=0; Case<7; ++Case)
    {
        Trial R;
        R.Shape({1,2,3});
        CHECK_LEAD(R.Send());
        ++R.S.Frame;
        switch (Case)
        {
            case 0: ++R.S.Binding; break;
            case 1: ++R.S.Id; break;
            case 2: ++R.S.Mesh; break;
            case 3: ++R.S.Frame; break;
            case 4: R.S.bReset=true; break;
            case 5: R.H.Reset(); break;
            case 6: R.S.Frame=5; break;
        }
        R.Shape({9,7,4});
        CHECK_LEAD(R.Send());
        R.S.bReset=false;
        R.Shape({10,9,3});
        CHECK_LEAD(R.Send() && !R.H.NeedsFlush());
        ++R.S.Frame;
        R.Shape({8,7,1});
        CHECK_LEAD(R.Send({2,2,2}));
        R.S.bReset=true;
        CHECK_LEAD(R.Send() && !R.H.NeedsFlush());
        R.S.bReset=false;
        R.Shape({4,4,4});
        CHECK_LEAD(R.Send());
    }
}

void InvalidInputs()
{
    for (int Case=0; Case<8; ++Case)
    {
        Trial R;
        CHECK_LEAD(R.Send());
        ++R.S.Frame;
        switch (Case)
        {
            case 0: R.S.Binding=0; break;
            case 1: R.S.Id=0; break;
            case 2: R.S.Mesh=0; break;
            case 3: R.Points.SetNum(103); break;
            case 4: R.Points.SetNum(105); break;
            case 5: R.Transform.Valid=false; break;
            case 6: R.Points[3].Z=std::numeric_limits<double>::quiet_NaN(); break;
            case 7: R.Points[50].X=65505; break;
        }
        CHECK_LEAD(!R.Send() && R.Uploads==1);
        R.S = {11,20,17,5,false};
        R.Transform = {};
        R.Points.SetNum(104);
        R.Shape({100,100,100});
        CHECK_LEAD(R.Send() && !R.H.NeedsFlush());
    }
}

void CapeSubmission()
{
    using Cape = Radiance::TCapeHistory<V, Pose, Array>;
    static_assert(Cape::VertexCount == 2139 && History::VertexCount == 104);
    auto H = std::make_unique<Cape>();
    Array P;
    P.SetNum(Cape::VertexCount);
    Radiance::FCapeSample S{0, 1, 4, 4, true};
    Pose World{true,true,4000};
    int Calls = 0;
    auto Check = [&](bool Moving, bool Success=true)
    {
        return H->Submit(S,P,World,[&](const Array& XY, const Array& Z)
        {
            ++Calls;
            CHECK_LEAD(XY.Num()==Cape::VertexCount && Z.Num()==Cape::VertexCount);
            for (int I=0; I<Cape::VertexCount; ++I)
            {
                // Sheet corner, yoke and clasp all use the last display.
                const double K = Moving && (I==440 || I==1243 || I==2138) ? I : 0.;
                CHECK_LEAD(XY[I].X==3*K && XY[I].Y==2*K && Z[I].X==-4*K && Z[I].Y==0.);
            }
            return Success;
        });
    };
    CHECK_LEAD(Check(false));
    ++S.Frame;
    S.bReset = false;
    World = {false,true,-9000};
    CHECK_LEAD(Check(false)); // zero-step display, rigid pose only
    for (int I : {440,1243,2138}) P[I] = V(-I,I,I);
    CHECK_LEAD(!Check(true,false)); // failed replace, keep the previous basis
    CHECK_LEAD(Check(true) && H->NeedsFlush());
    ++S.Frame;
    CHECK_LEAD(Check(false) && !H->NeedsFlush());
    S.Frame += 2; // owner-hidden gap
    P[440].X = -7;
    CHECK_LEAD(Check(false));
    P.SetNum(2138);
    CHECK_LEAD(!Check(false) && Calls==6);
    P.SetNum(2139);
    ++S.Frame;
    CHECK_LEAD(Check(false));
}

void SubmissionEvidence()
{
    // Opposing errors cancel in the centre but both vertices are wrong.
    Radiance::TSubmittedShape<V, 8> Old{}, Now{};
    const Pose Previous{true, true, 100000};
    Old.Local[1] = {1,0,0};
    Old.Local[7] = {-1,0,0};
    Now.Offset[1] = {0,-2,0};
    Now.Offset[7] = {0,2,0};
    auto Check = Now.Compare(&Old, &Previous);
    CHECK_LEAD(Check.bFinite && Check.Expected==2 && Check.Submitted==2 && Check.Error==4);
    CHECK_LEAD(Check.Worst==1);
    Now.Offset[1] = {0,2,0};
    Now.Offset[7] = {0,-2,0};
    Check = Now.Compare(&Old, &Previous);
    CHECK_LEAD(Check.Error==0 && Check.Submitted==2);
    Check = Now.Compare(nullptr, &Previous);
    CHECK_LEAD(Check.Expected==-1 && Check.Error==-1 && Check.Worst==-1 && Check.Submitted==2);
    Now.Offset[4].X = std::numeric_limits<double>::quiet_NaN();
    CHECK_LEAD(!Now.Compare(&Old, &Previous).bFinite);

    // A separate triangular patch can use the same comparison.
    Radiance::TSubmittedShape<V, 3> A{}, B{};
    B.Local[2] = {0,0,1};
    B.Offset[2] = {0,0,-4};
    CHECK_LEAD(B.Compare(&A, &Previous).Error==0);
}
}

int main()
{
    CoordinateSpaceAndFlush();
    SubmissionFailure();
    Discontinuities();
    InvalidInputs();
    CapeSubmission();
    SubmissionEvidence();
    std::puts("LeadHistory PASS");
}
