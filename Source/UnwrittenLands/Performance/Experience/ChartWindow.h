#pragma once

// One game-thread instance per reviewed HUD. No allocations or UE callbacks.
namespace Unwritten::Experience
{
struct FChartWindow
{
    bool Enabled = false;
    int Checked = 0, Submitted = 0, Faults = 0;
    unsigned long long First = 0, Last = 0;
    double WallSeconds = 0.;

    void Stamp(unsigned long long Frame)
    {
        if (Draws < 2) ++Draws;
        DrawFrame = Frame;
    }

    // Called once after drawing. Sample 0 changes the requested condition.
    // The retained 180 elapsed intervals need 181 consecutive endpoints.
    double Step(unsigned long long Frame, int Index, bool Chart, double Now)
    {
        if (!Index)
        {
            Checked = Submitted = Faults = 0;
            WallSeconds = 0.;
            First = Last = 0;
        }
        else if (Frame != PreviousFrame + 1 || Index != PreviousIndex + 1)
        {
            ++Faults;
        }
        double Delta = 0.;
        if (Index >= 44)
        {
            if (Index == 44) First = Frame;
            Last = Frame;
            ++Checked;
            if (Draws != int(Chart) || (Draws && DrawFrame != Frame)) ++Faults;
            if (Draws == 1 && DrawFrame == Frame) ++Submitted;
            if (Index > 44)
            {
                Delta = Now - PreviousTime;
                if (!(Delta > 0. && Delta <= 60.))
                {
                    ++Faults;
                    Delta = 0.;
                }
                WallSeconds += Delta;
            }
        }
        Draws = 0;
        PreviousTime = Now;
        PreviousIndex = Index;
        PreviousFrame = Frame;
        return Delta*1000.;
    }

    unsigned long long Micros() const
    {
        return static_cast<unsigned long long>(WallSeconds*1000000.+.5);
    }

private:
    int Draws = 0, PreviousIndex = -1;
    unsigned long long DrawFrame = 0, PreviousFrame = 0;
    double PreviousTime = 0.;
};
}
