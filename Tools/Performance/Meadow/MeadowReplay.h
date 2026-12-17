#pragma once
#include "../../../Source/UnwrittenLands/Performance/Meadow/TileBudget.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <set>
#include <vector>

namespace Unwritten::Meadow::Replay
{
using FKey = std::pair<int,int>;
struct FPose { double X, Y, DX, DY; };
struct FCosts { double Scan, Add, Remove; };
struct FTick
{
    FWork Work;
    int Waiting=0, Leaving=0;
    double Time=0.;
};

class FMeadow
{
public:
    std::set<FKey> Live;
    // Optional test-only record of all admitted adds, including warm-up.
    std::vector<FKey>* Admissions = nullptr;
    bool Settled = false;
    FPose Previous{};

    static double Priority(FPose Eye, FKey K, double Range, bool& Hold, bool& Want)
    {
        const double X=(K.first+.5)*1200.-Eye.X, Y=(K.second+.5)*1200.-Eye.Y;
        const double Distance=std::sqrt(X*X+Y*Y), Ahead=X*Eye.DX+Y*Eye.DY;
        Hold = Distance<=Range+1900. && (Distance<3700. || Ahead>-.58*Distance);
        Want = Distance<=Range+900. && (Distance<=2750. || Ahead>=-.15*Distance);
        assert(!Want || Hold);
        return Distance-.46*Ahead;
    }

    FTick Update(FPose Eye, double Range, FCosts Costs, bool Paced)
    {
        auto Square=[](double V){return V*V;};
        if (Settled && Square(Eye.X-Previous.X)+Square(Eye.Y-Previous.Y)<10000. &&
            Square(Eye.DX-Previous.DX)+Square(Eye.DY-Previous.DY)<.008) return {};
        Previous=Eye;
        std::vector<FKey> Leaving;
        std::vector<std::pair<double,FKey>> Pending;
        bool Hold,Want;
        for (auto K : Live)
        {
            Priority(Eye,K,Range,Hold,Want);
            if (!Hold) Leaving.push_back(K);
        }
        const int Extent=int(std::ceil((Range+900.)/1200.));
        const int CX=int(std::floor(Eye.X/1200.)), CY=int(std::floor(Eye.Y/1200.));
        for (int Y=CY-Extent;Y<=CY+Extent;++Y)
        for (int X=CX-Extent;X<=CX+Extent;++X)
        {
            FKey K{X,Y};
            if (Live.contains(K)) continue;
            const double Score=Priority(Eye,K,Range,Hold,Want);
            if (Want) Pending.emplace_back(Score,K);
        }
        // Keep ties reproducible in both replays. UE's hash and sort order may differ.
        std::sort(Pending.begin(),Pending.end());
        double Clock=Costs.Scan;
        const auto Add=[&](int I) {
            assert(!Paced || Clock<TimeUs);
            assert(Live.insert(Pending.at(I).second).second);
            if (Admissions) Admissions->push_back(Pending.at(I).second);
            assert(Live.size()<=MaxResident);
            Clock+=Costs.Add;
        };
        const auto Remove=[&](int I) {
            assert(!Paced || Clock<TimeUs);
            assert(Live.erase(Leaving.at(I))==1);
            Clock+=Costs.Remove;
        };
        const int In=int(Pending.size()), Out=int(Leaving.size());
        FWork W;
        if (Paced)
        {
            W=Advance(int(Live.size()),In,Out,[&]{return Clock;},Add,Remove);
            assert(W.Added<=4 && W.Retired<=4);
            assert(Clock<=std::max(Costs.Scan,TimeUs+std::max(Costs.Add,Costs.Remove)));
        }
        else
        {
            // All removal costs are paid before the original post-add time check.
            for (int I=0;I<Out;++I) {Remove(I); W.RetiredIn(Costs.Remove);}
            for (int I=0;I<In;++I)
            {
                Add(I);
                W.AddedIn(Costs.Add);
                if (W.Added>=4 || Clock>1500.) break;
            }
        }
        Settled=W.Added==In && W.Retired==Out;
        return {W,In-W.Added,Out-W.Retired,Clock};
    }

    void Settle(FPose Eye,double Range,bool Paced)
    {
        for (int I=0;I<180;++I)
        {
            Update(Eye,Range,{60.,300.,85.},Paced);
            if (Settled) return;
        }
        assert(false);
    }
};
}
